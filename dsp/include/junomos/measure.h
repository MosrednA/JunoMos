#pragma once

#include <algorithm>
#include <cstddef>
#include <vector>

namespace junomos
{

/** What a scope and a frequency counter read from a signal. Offline only:
    the tests and the calibration tool use it. */
struct Reading
{
    double hz = 0.0;
    double peakToPeak = 0.0;
};

/** Frequency from the rising zero crossings (placed between samples by a
    straight line) and the swing, over the whole signal. */
inline Reading measure (const std::vector<double>& signal, double sampleRate)
{
    Reading reading;

    if (signal.size() < 2)
        return reading;

    const auto [low, high] = std::minmax_element (signal.begin(), signal.end());
    reading.peakToPeak = *high - *low;
    const double centre = 0.5 * (*high + *low);

    double first = -1.0;
    double last = -1.0;
    int crossings = 0;

    for (std::size_t n = 1; n < signal.size(); ++n)
    {
        const double before = signal[n - 1] - centre;
        const double after = signal[n] - centre;

        if (before < 0.0 && after >= 0.0)
        {
            const double moment = static_cast<double> (n - 1) + before / (before - after);

            if (crossings == 0)
                first = moment;

            last = moment;
            ++crossings;
        }
    }

    if (crossings >= 2)
        reading.hz = (crossings - 1) * sampleRate / (last - first);

    return reading;
}

} // namespace junomos
