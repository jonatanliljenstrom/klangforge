#pragma once
#include <algorithm>
#include <cmath>

namespace klang
{
inline double delayMs (int division, double bpm, double manual)
{
    constexpr double beats[] { 0, 0.25, 0.5, 0.75, 1.0 };
    if (division < 1 || division > 4 || !std::isfinite (bpm) || bpm <= 0)
        return manual;
    return std::clamp (60000.0 * beats[division] / bpm, 1.0, 2000.0);
}

template<class Process>
void forBlocks (int samples, int capacity, Process process)
{
    if (capacity <= 0) return;
    for (int offset = 0; offset < samples;)
    {
        const int count = std::min (capacity, samples - offset);
        process (offset, count);
        offset += count;
    }
}
}
