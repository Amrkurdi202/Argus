#pragma once

#include "types.hpp"
#include <unordered_map>

namespace syspulse {

/// Collects NIC link speeds, live Rx/Tx MB/s deltas, error counters, and
/// per-process TCP/UDP socket counts via IP Helper API (iphlpapi.dll).
class NetworkCollector {
public:
    struct PerProcessNetCounts {
        uint32_t tcpCount = 0;
        uint32_t udpCount = 0;
    };

    NetworkSnapshot Capture(double elapsedSeconds, std::unordered_map<uint32_t, PerProcessNetCounts>& outPerProcess);

private:
    struct PrevNicBytes {
        uint64_t inOctets = 0;
        uint64_t outOctets = 0;
    };
    std::unordered_map<uint64_t, PrevNicBytes> m_prevNicBytes;
};

} // namespace syspulse
