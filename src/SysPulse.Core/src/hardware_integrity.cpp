#include "syspulse/hardware_integrity.hpp"

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <Windows.h>
#include <winioctl.h>
#include <ntddscsi.h>
#include <winevt.h>
#include <d3d11.h>
#include <wrl/client.h>

#include <algorithm>
#include <chrono>
#include <cstring>
#include <format>
#include <map>
#include <vector>

namespace syspulse {

namespace {

void QuerySataSmartForDrive(uint32_t driveIdx, const std::wstring& model, std::vector<SystemSnapshot::SataSmartHealth>& out) {
    const std::wstring path = std::format(L"\\\\.\\PhysicalDrive{}", driveIdx);
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        h = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) return;
    }

    STORAGE_PREDICT_FAILURE pf{};
    DWORD ret = 0;
    if (DeviceIoControl(h, IOCTL_STORAGE_PREDICT_FAILURE, nullptr, 0, &pf, sizeof(pf), &ret, nullptr)) {
        SystemSnapshot::SataSmartHealth sh{};
        sh.driveIndex = driveIdx;
        sh.model = model;
        sh.predictFailure = (pf.PredictFailure != 0);

        // Parse up to 30 standard 12-byte SMART attributes starting at VendorSpecific[2]
        const uint8_t* raw = pf.VendorSpecific;
        for (int i = 0; i < 30; ++i) {
            const uint8_t* attr = raw + 2 + i * 12;
            const uint8_t id = attr[0];
            if (id == 0) continue;
            sh.hasSmartAttributes = true;
            const uint8_t curVal = attr[3];
            uint64_t raw48 = 0;
            std::memcpy(&raw48, attr + 5, 6);

            // Kingston A400 (SA400) / Phison S11 firmware packs vendor flags in bits 16..47
            const bool isKingstonPhison = (model.find(L"SA400") != std::wstring::npos ||
                                           model.find(L"KINGSTON") != std::wstring::npos);
            const uint64_t valMask = isKingstonPhison ? 0xFFFFULL : 0xFFFFFFFFULL;

            switch (id) {
                case 0x05: sh.reallocatedSectors = raw48 & valMask; break;
                case 0xC5: sh.pendingSectors = raw48 & valMask; break;
                case 0xC6: sh.uncorrectableSectors = raw48 & valMask; break;
                case 0xC7: sh.crcCableErrors = raw48 & valMask; break;
                case 0xC2: {
                    const int32_t t = static_cast<int32_t>(raw48 & 0xFF);
                    if (t > 0 && t < 110) sh.temperatureC = t;
                    break;
                }
                case 0xE7:
                case 0xAD:
                    if (curVal <= 100) sh.wearLifeLeftPct = curVal;
                    break;
                default: break;
            }
        }
        out.push_back(std::move(sh));
    }
    CloseHandle(h);
}

void QueryHardwareFaultEvents7Days(std::vector<SystemSnapshot::HardwareFaultEvent>& out) {
    // Last 7 days (604800000 ms) of critical hardware fault providers
    constexpr wchar_t kXPath[] =
        L"*[System[(Provider[@Name='Microsoft-Windows-WHEA-Logger'] and (EventID=18 or EventID=19 or EventID=20 or EventID=46 or EventID=47)) "
        L"or (Provider[@Name='disk'] and (EventID=7 or EventID=51 or EventID=129 or EventID=153)) "
        L"or (Provider[@Name='Ntfs'] and EventID=55) "
        L"or (Provider[@Name='Display'] and EventID=4101) "
        L"or ((Provider[@Name='nvlddmkm'] or Provider[@Name='amdkmdag']) and (EventID=13 or EventID=14 or EventID=153))] "
        L"and System[TimeCreated[timediff(@SystemTime) <= 604800000]]]";

    EVT_HANDLE hQuery = EvtQuery(nullptr, L"System", kXPath, EvtQueryChannelPath | EvtQueryReverseDirection);
    if (!hQuery) return;

    std::map<std::wstring, SystemSnapshot::HardwareFaultEvent> grouped;
    EVT_HANDLE events[32] = {};
    DWORD returned = 0;
    int scanned = 0;
    while (scanned < 128 && EvtNext(hQuery, 32, events, 1500, 0, &returned)) {
        for (DWORD i = 0; i < returned; ++i) {
            DWORD bufUsed = 0, propCount = 0;
            EvtRender(nullptr, events[i], EvtRenderEventXml, 0, nullptr, &bufUsed, &propCount);
            if (bufUsed > 0 && bufUsed < 32768) {
                std::wstring xml(bufUsed / sizeof(wchar_t), L'\0');
                if (EvtRender(nullptr, events[i], EvtRenderEventXml, bufUsed, xml.data(), &bufUsed, &propCount)) {
                    std::wstring prov = L"Hardware";
                    if (auto p = xml.find(L"<Provider Name='"); p != std::wstring::npos) {
                        auto e = xml.find(L'\'', p + 16);
                        if (e != std::wstring::npos) prov = xml.substr(p + 16, e - (p + 16));
                    }
                    uint32_t eid = 0;
                    if (auto p = xml.find(L"<EventID"); p != std::wstring::npos) {
                        if (auto gt = xml.find(L'>', p); gt != std::wstring::npos) {
                            eid = static_cast<uint32_t>(std::wcstoul(xml.c_str() + gt + 1, nullptr, 10));
                        }
                    }

                    std::wstring comp = L"Hardware";
                    std::wstring desc;
                    bool crit = false;
                    if (prov.find(L"WHEA") != std::wstring::npos) {
                        comp = (eid == 19 || eid == 47) ? L"CPU / RAM ECC" : L"CPU Hardware";
                        desc = std::format(L"WHEA Machine Check Error (EventID {}) — aging CPU cache/register or RAM ECC fault", eid);
                        crit = (eid == 18 || eid == 46);
                    } else if (prov == L"disk" || prov == L"Ntfs") {
                        comp = L"Disk / SSD";
                        desc = (eid == 7) ? L"Disk Bad Block (EventID 7) — failing drive sector detected"
                             : (eid == 55) ? L"NTFS Corruption (EventID 55) — run online chkdsk /scan"
                             : std::format(L"Disk I/O Timeout/Reset (EventID {}) — failing SSD/HDD or bad cable", eid);
                        crit = (eid == 7 || eid == 55);
                    } else {
                        comp = L"GPU VRAM / Driver";
                        desc = std::format(L"GPU Driver Reset / TDR ({} EventID {}) — possible VRAM fault or instability", prov, eid);
                        crit = true;
                    }

                    const std::wstring key = comp + L"|" + std::to_wstring(eid);
                    auto& item = grouped[key];
                    if (item.count7Days == 0) {
                        item.component = comp;
                        item.summary = desc;
                        item.critical = crit;
                    }
                    item.count7Days++;
                }
            }
            EvtClose(events[i]);
            scanned++;
        }
    }
    EvtClose(hQuery);

    for (auto& [k, v] : grouped) out.push_back(std::move(v));
}

void QueryNvmlVramErrors(uint64_t& outRetiredPages, uint64_t& outEccErrors) {
    outRetiredPages = 0;
    outEccErrors = 0;
    HMODULE mod = GetModuleHandleW(L"nvml.dll");
    if (!mod) return;

    using NvmlRet = int;
    using NvmlDev = void*;
    using FnGetHandle = NvmlRet(*)(unsigned int, NvmlDev*);
    using FnRetired = NvmlRet(*)(NvmlDev, unsigned int, unsigned int*, unsigned long long*);
    using FnEcc = NvmlRet(*)(NvmlDev, unsigned int, unsigned int, unsigned long long*);

    auto fnHandle = reinterpret_cast<FnGetHandle>(GetProcAddress(mod, "nvmlDeviceGetHandleByIndex_v2"));
    auto fnRetired = reinterpret_cast<FnRetired>(GetProcAddress(mod, "nvmlDeviceGetRetiredPages_v2"));
    auto fnEcc = reinterpret_cast<FnEcc>(GetProcAddress(mod, "nvmlDeviceGetTotalEccErrors"));
    if (!fnHandle) return;

    NvmlDev dev = nullptr;
    if (fnHandle(0, &dev) != 0 || !dev) return;

    if (fnRetired) {
        unsigned int count = 0;
        // Cause 0 = Multiple Single Bit ECC, 1 = Double Bit ECC
        if (fnRetired(dev, 0, &count, nullptr) == 0) outRetiredPages += count;
        count = 0;
        if (fnRetired(dev, 1, &count, nullptr) == 0) outRetiredPages += count;
    }
    if (fnEcc) {
        unsigned long long ecc = 0;
        // MemoryErrorType=0 (Corrected), CounterType=1 (Aggregate)
        if (fnEcc(dev, 0, 1, &ecc) == 0) outEccErrors += ecc;
        ecc = 0;
        if (fnEcc(dev, 1, 1, &ecc) == 0) outEccErrors += ecc;
    }
}

uint64_t RunDeterministicCoreKernel() noexcept {
    // 2M iterations of integer GPR + floating-point FPU deterministic mixing
    uint64_t a = 0x9E3779B97F4A7C15ULL;
    uint64_t b = 0xBF58476D1CE4E5B9ULL;
    double fp = 1.6180339887498948;
    for (uint32_t i = 0; i < 2'000'000; ++i) {
        a ^= (a << 13);
        a ^= (a >> 7);
        a ^= (a << 17);
        b = (b * 0x94D049BB133111EBULL) ^ a;
        fp = (fp * 1.0000001) + static_cast<double>(i & 7) * 0.000001;
        if (fp > 1000.0) fp -= 500.0;
    }
    uint64_t fpBits = 0;
    std::memcpy(&fpBits, &fp, sizeof(fpBits));
    return a ^ b ^ fpBits;
}

} // namespace

SystemSnapshot::HardwareIntegritySnapshot HardwareIntegrityCollector::Capture(
    const StorageSnapshot& storage,
    uint64_t badMemoryPages) {
    SystemSnapshot::HardwareIntegritySnapshot snap{};
    snap.badMemoryPages = badMemoryPages;

    for (const auto& d : storage.drives) {
        if (d.busType != L"NVMe") {
            QuerySataSmartForDrive(d.driveIndex, d.model, snap.sataSmart);
        }
    }

    QueryHardwareFaultEvents7Days(snap.faultEvents);
    QueryNvmlVramErrors(snap.gpuRetiredVramPages, snap.gpuEccErrors);
    return snap;
}

SystemSnapshot::IntegrityTestResult HardwareIntegrityCollector::RunRamSpotCheck() {
    using namespace std::chrono;
    const auto t0 = steady_clock::now();

    SystemSnapshot::IntegrityTestResult res{};
    res.ran = true;
    res.testName = L"RAM 512 MB Pattern Spot-Check";

    constexpr size_t kBytes = 512ULL * 1024 * 1024;
    constexpr size_t kWords = kBytes / sizeof(uint64_t);

    auto* mem = static_cast<uint64_t*>(VirtualAlloc(nullptr, kBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE));
    if (!mem) {
        res.passed = false;
        res.details = L"Could not allocate 512 MB of free RAM for spot-check.";
        return res;
    }

    uint64_t errors = 0;
    // Pass 1 & 2: Checkerboard patterns (0x55AA... & 0xAA55...)
    for (uint64_t pat : { 0x55AA55AA55AA55AAULL, 0xAA55AA55AA55AA55ULL }) {
        for (size_t i = 0; i < kWords; ++i) mem[i] = pat;
        for (size_t i = 0; i < kWords; ++i) {
            if (mem[i] != pat) errors++;
        }
    }
    // Pass 3: Address-dependent PRNG pattern
    for (size_t i = 0; i < kWords; ++i) {
        mem[i] = (static_cast<uint64_t>(i) * 0x9E3779B97F4A7C15ULL) ^ 0xBF58476D1CE4E5B9ULL;
    }
    for (size_t i = 0; i < kWords; ++i) {
        const uint64_t expected = (static_cast<uint64_t>(i) * 0x9E3779B97F4A7C15ULL) ^ 0xBF58476D1CE4E5B9ULL;
        if (mem[i] != expected) errors++;
    }

    VirtualFree(mem, 0, MEM_RELEASE);
    res.durationMs = static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now() - t0).count());
    res.errorsFound = errors;
    res.passed = (errors == 0);
    res.details = res.passed
        ? std::format(L"PASS — 0 bit errors across 512 MB (3 passes in {} ms).", res.durationMs)
        : std::format(L"FAIL — {} corrupted memory word(s) detected! Run full Windows Memory Diagnostic.", errors);
    return res;
}

SystemSnapshot::IntegrityTestResult HardwareIntegrityCollector::RunVramSpotCheck() {
    using namespace std::chrono;
    const auto t0 = steady_clock::now();

    SystemSnapshot::IntegrityTestResult res{};
    res.ran = true;
    res.testName = L"GPU 256 MB VRAM Pattern Spot-Check";

    Microsoft::WRL::ComPtr<ID3D11Device> dev;
    Microsoft::WRL::ComPtr<ID3D11DeviceContext> ctx;
    D3D_FEATURE_LEVEL fl{};
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                 nullptr, 0, D3D11_SDK_VERSION, &dev, &fl, &ctx))) {
        res.passed = false;
        res.details = L"Could not initialize Direct3D 11 hardware device.";
        return res;
    }

    constexpr uint32_t kBytes = 256U * 1024 * 1024;
    constexpr size_t kWords = kBytes / sizeof(uint32_t);

    D3D11_BUFFER_DESC vramDesc{};
    vramDesc.ByteWidth = kBytes;
    vramDesc.Usage = D3D11_USAGE_DEFAULT;
    vramDesc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_BUFFER_DESC stageDesc{};
    stageDesc.ByteWidth = kBytes;
    stageDesc.Usage = D3D11_USAGE_STAGING;
    stageDesc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;

    Microsoft::WRL::ComPtr<ID3D11Buffer> vramBuf, stageBuf;
    if (FAILED(dev->CreateBuffer(&vramDesc, nullptr, &vramBuf)) ||
        FAILED(dev->CreateBuffer(&stageDesc, nullptr, &stageBuf))) {
        res.passed = false;
        res.details = L"Failed to allocate 256 MB VRAM test buffer (insufficient free VRAM).";
        return res;
    }

    std::vector<uint32_t> hostBuf(kWords);
    uint64_t errors = 0;

    for (int pass = 0; pass < 2; ++pass) {
        const uint32_t seed = (pass == 0) ? 0x55AA55AAU : 0xAA55AA55U;
        for (size_t i = 0; i < kWords; ++i) {
            hostBuf[i] = seed ^ static_cast<uint32_t>(i * 2654435761U);
        }
        ctx->UpdateSubresource(vramBuf.Get(), 0, nullptr, hostBuf.data(), 0, 0);
        ctx->CopyResource(stageBuf.Get(), vramBuf.Get());

        D3D11_MAPPED_SUBRESOURCE mapped{};
        if (SUCCEEDED(ctx->Map(stageBuf.Get(), 0, D3D11_MAP_READ, 0, &mapped))) {
            const auto* gpuWords = static_cast<const uint32_t*>(mapped.pData);
            for (size_t i = 0; i < kWords; ++i) {
                if (gpuWords[i] != hostBuf[i]) errors++;
            }
            ctx->Unmap(stageBuf.Get(), 0);
        } else {
            res.passed = false;
            res.details = L"Failed to map GPU staging buffer for readback.";
            return res;
        }
    }

    res.durationMs = static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now() - t0).count());
    res.errorsFound = errors;
    res.passed = (errors == 0);
    res.details = res.passed
        ? std::format(L"PASS — 0 VRAM errors across 256 MB (2 D3D11 readback passes in {} ms).", res.durationMs)
        : std::format(L"FAIL — {} corrupted VRAM word(s) detected! GPU memory may be failing.", errors);
    return res;
}

SystemSnapshot::IntegrityTestResult HardwareIntegrityCollector::RunCpuCoreIntegrityCheck(uint32_t logicalCores) {
    using namespace std::chrono;
    const auto t0 = steady_clock::now();

    SystemSnapshot::IntegrityTestResult res{};
    res.ran = true;
    res.testName = L"CPU Per-Core Register & FPU Check";

    const uint32_t nCores = std::clamp(logicalCores, 1u, 64u);
    const DWORD_PTR origMask = SetThreadAffinityMask(GetCurrentThread(), 1ULL);
    const uint64_t golden = RunDeterministicCoreKernel();

    uint64_t failedCores = 0;
    std::wstring badCoreList;
    for (uint32_t c = 0; c < nCores; ++c) {
        if (SetThreadAffinityMask(GetCurrentThread(), 1ULL << c) == 0) continue;
        const uint64_t digest = RunDeterministicCoreKernel();
        if (digest != golden) {
            failedCores++;
            if (!badCoreList.empty()) badCoreList += L", ";
            badCoreList += std::to_wstring(c);
        }
    }
    if (origMask != 0) SetThreadAffinityMask(GetCurrentThread(), origMask);

    res.durationMs = static_cast<uint64_t>(duration_cast<milliseconds>(steady_clock::now() - t0).count());
    res.errorsFound = failedCores;
    res.passed = (failedCores == 0);
    res.details = res.passed
        ? std::format(L"PASS — All {} logical cores matched golden GPR/FPU checksum ({} ms).", nCores, res.durationMs)
        : std::format(L"FAIL — Checksum mismatch on logical core(s): {}! Possible unstable CPU/VRM.", badCoreList);
    return res;
}

} // namespace syspulse
