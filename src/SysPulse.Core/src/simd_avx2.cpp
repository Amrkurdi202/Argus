#include "syspulse/cpu_topology.hpp"

#include <immintrin.h>
#include <algorithm>
#include <limits>

namespace syspulse::detail {

// Compiled in its own translation unit with /arch:AVX2; ONLY called after
// runtime CPUID + OSXSAVE + XGETBV verification in cpu_topology.cpp.
SeriesStats ComputeSeriesStatsAvx2(std::span<const double> samples) noexcept {
    const size_t n = samples.size();

    __m256d vMin = _mm256_set1_pd(std::numeric_limits<double>::infinity());
    __m256d vMax = _mm256_set1_pd(-std::numeric_limits<double>::infinity());
    __m256d vSumY = _mm256_setzero_pd();
    __m256d vSumXY = _mm256_setzero_pd();
    __m256d vIdx = _mm256_set_pd(3.0, 2.0, 1.0, 0.0);
    const __m256d vFour = _mm256_set1_pd(4.0);

    size_t i = 0;
    for (; i + 4 <= n; i += 4) {
        const __m256d vY = _mm256_loadu_pd(samples.data() + i);
        vMin = _mm256_min_pd(vMin, vY);
        vMax = _mm256_max_pd(vMax, vY);
        vSumY = _mm256_add_pd(vSumY, vY);
        vSumXY = _mm256_add_pd(vSumXY, _mm256_mul_pd(vIdx, vY));
        vIdx = _mm256_add_pd(vIdx, vFour);
    }

    alignas(32) double minArr[4], maxArr[4], sumYArr[4], sumXYArr[4];
    _mm256_store_pd(minArr, vMin);
    _mm256_store_pd(maxArr, vMax);
    _mm256_store_pd(sumYArr, vSumY);
    _mm256_store_pd(sumXYArr, vSumXY);

    double minV = std::min({minArr[0], minArr[1], minArr[2], minArr[3]});
    double maxV = std::max({maxArr[0], maxArr[1], maxArr[2], maxArr[3]});
    double sumY = sumYArr[0] + sumYArr[1] + sumYArr[2] + sumYArr[3];
    double sumXY = sumXYArr[0] + sumXYArr[1] + sumXYArr[2] + sumXYArr[3];

    for (; i < n; ++i) {
        const double y = samples[i];
        if (y < minV) minV = y;
        if (y > maxV) maxV = y;
        sumY += y;
        sumXY += static_cast<double>(i) * y;
    }

    SeriesStats st{};
    st.minVal = minV;
    st.maxVal = maxV;
    st.meanVal = sumY / static_cast<double>(n);

    const double nd = static_cast<double>(n);
    const double sumX = (nd - 1.0) * nd * 0.5;
    const double sumX2 = (nd - 1.0) * nd * (2.0 * nd - 1.0) / 6.0;
    const double denom = nd * sumX2 - sumX * sumX;
    if (denom > 1e-12) {
        st.slopePerStep = (nd * sumXY - sumX * sumY) / denom;
    }
    return st;
}

} // namespace syspulse::detail
