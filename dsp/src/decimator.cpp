#include "junomos/decimator.h"

#include "junomos/math.h"

#include <algorithm>

namespace junomos
{

namespace
{
    /** Modified Bessel function of the first kind, order zero, by its series. */
    double besselI0 (double x) noexcept
    {
        double sum = 1.0;
        double term = 1.0;

        for (int k = 1; k < 40; ++k)
        {
            term *= (x / (2.0 * k)) * (x / (2.0 * k));
            sum += term;
        }

        return sum;
    }
}

void Decimator::prepare (int newFactor)
{
    factor = newFactor;
    length = factor == 1 ? 1 : tapsPerPhase * factor + 1;
    taps.assign (static_cast<size_t> (length), 1.0);
    history.assign (static_cast<size_t> (2 * length), 0.0);
    position = 0;

    if (factor == 1)
        return;

    // Cutoff a little under the host's Nyquist frequency, so that whatever
    // folds back lands above 20 kHz.
    const double cutoff = 0.479 / factor;
    const double beta = 0.1102 * (90.0 - 8.7);
    const double centre = 0.5 * (length - 1);
    double sum = 0.0;

    for (int n = 0; n < length; ++n)
    {
        const double offset = n - centre;
        const double sinc = offset == 0.0 ? 2.0 * cutoff : std::sin (2.0 * pi * cutoff * offset) / (pi * offset);
        const double ratio = offset / centre;
        const double window = besselI0 (beta * std::sqrt (std::max (0.0, 1.0 - ratio * ratio))) / besselI0 (beta);
        taps[static_cast<size_t> (n)] = sinc * window;
        sum += sinc * window;
    }

    for (auto& tap : taps)
        tap /= sum;
}

void Decimator::reset() noexcept
{
    std::fill (history.begin(), history.end(), 0.0);
    position = 0;
}

double Decimator::process (const double* input) noexcept
{
    if (factor == 1)
        return input[0];

    // The history is written twice, one length apart, so the newest `length`
    // samples are always one unbroken run.
    for (int i = 0; i < factor; ++i)
    {
        history[static_cast<size_t> (position)] = input[i];
        history[static_cast<size_t> (position + length)] = input[i];
        position = position + 1 == length ? 0 : position + 1;
    }

    const double* newest = history.data() + position;
    double sum = 0.0;

    for (int n = 0; n < length; ++n)
        sum += newest[n] * taps[static_cast<size_t> (n)];

    return sum;
}

} // namespace junomos
