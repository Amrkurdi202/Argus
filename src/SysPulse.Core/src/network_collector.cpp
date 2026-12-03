#include "syspulse/network_collector.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>
#include <iphlpapi.h>

#include <algorithm>
#include <vector>

namespace syspulse {

NetworkSnapshot NetworkCollector::Capture(
    double elapsedSeconds,
    std::unordered_map<uint32_t, PerProcessNetCounts>& outPerProcess) {
    outPerProcess.clear();
    NetworkSnapshot snap{};

    // 1. Active Physical NICs via GetIfTable2
    PMIB_IF_TABLE2 ifTable = nullptr;
    if (GetIfTable2(&ifTable) == NO_ERROR && ifTable) {
        for (ULONG i = 0; i < ifTable->NumEntries; ++i) {
            const MIB_IF_ROW2& row = ifTable->Table[i];
            if (row.OperStatus != IfOperStatusUp) continue;
            if (row.Type == IF_TYPE_SOFTWARE_LOOPBACK || row.Type == IF_TYPE_TUNNEL) continue;
            if (row.InterfaceAndOperStatusFlags.FilterInterface) continue;
            if (row.ReceiveLinkSpeed == 0) continue; // Skip virtual WAN miniports with 0 link speed

            NicInfo nic{};
            nic.name = row.Description[0] ? std::wstring(row.Description) : std::wstring(row.Alias);
            nic.linkSpeedMbps = row.ReceiveLinkSpeed / 1'000'000ULL;
            nic.inErrors = row.InErrors + row.InDiscards;
            nic.outErrors = row.OutErrors + row.OutDiscards;
            // Catch degraded Ethernet cable negotiation (100 Mbps on wired Ethernet)
            nic.degradedLinkWarning = (row.Type == IF_TYPE_ETHERNET_CSMACD && nic.linkSpeedMbps > 0 && nic.linkSpeedMbps <= 100);

            const uint64_t luidKey = row.InterfaceLuid.Value;
            auto it = m_prevNicBytes.find(luidKey);
            if (it != m_prevNicBytes.end() && elapsedSeconds > 0.05) {
                const uint64_t dIn = (row.InOctets >= it->second.inOctets) ? (row.InOctets - it->second.inOctets) : 0;
                const uint64_t dOut = (row.OutOctets >= it->second.outOctets) ? (row.OutOctets - it->second.outOctets) : 0;
                nic.rxMBps = static_cast<double>(dIn) / (1024.0 * 1024.0 * elapsedSeconds);
                nic.txMBps = static_cast<double>(dOut) / (1024.0 * 1024.0 * elapsedSeconds);
                snap.totalRxMBps += nic.rxMBps;
                snap.totalTxMBps += nic.txMBps;
            }
            m_prevNicBytes[luidKey] = { row.InOctets, row.OutOctets };
            snap.nics.push_back(std::move(nic));
        }
        FreeMibTable(ifTable);
    }

    // 2. Per-Process TCPv4 & TCPv6 Connections
    auto scanTcp = [&](ULONG af) {
        DWORD size = 0;
        GetExtendedTcpTable(nullptr, &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0);
        if (size == 0) return;
        std::vector<uint8_t> buf(size);
        if (GetExtendedTcpTable(buf.data(), &size, FALSE, af, TCP_TABLE_OWNER_PID_ALL, 0) != NO_ERROR) return;

        if (af == AF_INET) {
            const auto* tbl = reinterpret_cast<const MIB_TCPTABLE_OWNER_PID*>(buf.data());
            snap.totalTcpConnections += tbl->dwNumEntries;
            for (DWORD i = 0; i < tbl->dwNumEntries; ++i) {
                outPerProcess[tbl->table[i].dwOwningPid].tcpCount++;
            }
        } else {
            const auto* tbl = reinterpret_cast<const MIB_TCP6TABLE_OWNER_PID*>(buf.data());
            snap.totalTcpConnections += tbl->dwNumEntries;
            for (DWORD i = 0; i < tbl->dwNumEntries; ++i) {
                outPerProcess[tbl->table[i].dwOwningPid].tcpCount++;
            }
        }
    };
    scanTcp(AF_INET);
    scanTcp(AF_INET6);

    // 3. Per-Process UDPv4 & UDPv6 Endpoints
    auto scanUdp = [&](ULONG af) {
        DWORD size = 0;
        GetExtendedUdpTable(nullptr, &size, FALSE, af, UDP_TABLE_OWNER_PID, 0);
        if (size == 0) return;
        std::vector<uint8_t> buf(size);
        if (GetExtendedUdpTable(buf.data(), &size, FALSE, af, UDP_TABLE_OWNER_PID, 0) != NO_ERROR) return;

        if (af == AF_INET) {
            const auto* tbl = reinterpret_cast<const MIB_UDPTABLE_OWNER_PID*>(buf.data());
            snap.totalUdpEndpoints += tbl->dwNumEntries;
            for (DWORD i = 0; i < tbl->dwNumEntries; ++i) {
                outPerProcess[tbl->table[i].dwOwningPid].udpCount++;
            }
        } else {
            const auto* tbl = reinterpret_cast<const MIB_UDP6TABLE_OWNER_PID*>(buf.data());
            snap.totalUdpEndpoints += tbl->dwNumEntries;
            for (DWORD i = 0; i < tbl->dwNumEntries; ++i) {
                outPerProcess[tbl->table[i].dwOwningPid].udpCount++;
            }
        }
    };
    scanUdp(AF_INET);
    scanUdp(AF_INET6);

    return snap;
}

} // namespace syspulse
