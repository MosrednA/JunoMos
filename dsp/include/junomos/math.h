#pragma once

#include <cmath>
#include <cstdint>

namespace junomos
{

inline constexpr double pi = 3.14159265358979323846;

/** tanh as its [7/6] Pade approximant (continued fraction of Lambert, 1768),
    held at +-1 from where the fraction passes 1 (near 4.97), without a step
    there: a solver that brackets a root needs the curve in one piece.

    A differential transistor pair is exactly a tanh, so the filter wants the
    real curve and not a softer sigmoid. Error is below 2e-6 for |x| < 3 and
    below 1.2e-4 everywhere (checked in math_tests.cpp). */
inline constexpr double tanhFast (double x) noexcept
{
    // Past its crossing the fraction only grows, and far out it overflows.
    if (x >= 5.0)
        return 1.0;

    if (x <= -5.0)
        return -1.0;

    const double x2 = x * x;
    const double numerator = x * (135135.0 + x2 * (17325.0 + x2 * (378.0 + x2)));
    const double denominator = 135135.0 + x2 * (62370.0 + x2 * (3150.0 + x2 * 28.0));
    const double fraction = numerator / denominator;
    return fraction > 1.0 ? 1.0 : (fraction < -1.0 ? -1.0 : fraction);
}

/** Small deterministic generator (xorshift32, Marsaglia 2003) for noise and
    for the fixed differences between voices. */
class Random
{
public:
    explicit Random (std::uint32_t seed = 0x9E3779B9u) noexcept : state (seed == 0 ? 1u : seed) {}

    std::uint32_t next() noexcept
    {
        state ^= state << 13;
        state ^= state >> 17;
        state ^= state << 5;
        return state;
    }

    /** Uniform in [-1, 1). */
    double bipolar() noexcept
    {
        return static_cast<double> (next()) * (2.0 / 4294967296.0) - 1.0;
    }

    /** Close to a normal distribution with unit variance: the sum of three
        uniform values, scaled. Transistor noise is Gaussian. */
    double gaussian() noexcept
    {
        return bipolar() + bipolar() + bipolar();
    }

private:
    std::uint32_t state;
};

/** Residual that turns a naive step of height 2 into a band-limited one
    (polyBLEP, Valimaki and Huovilainen, "Antialiasing Oscillators in
    Subtractive Synthesis", IEEE Signal Processing Magazine 2007).

    `phase` is the distance past the edge in cycles, `increment` the phase step
    per sample. Add the result for a rising step, subtract it for a falling one. */
inline double polyBlep (double phase, double increment) noexcept
{
    if (phase < increment)
    {
        const double t = phase / increment;
        return t + t - t * t - 1.0;
    }

    if (phase > 1.0 - increment)
    {
        const double t = (phase - 1.0) / increment;
        return t * t + t + t + 1.0;
    }

    return 0.0;
}

/** A slider's law as it was read from an instrument: what the slider gives at
    0, 2.5, 5, 7.5 and 10. Between those places the law is not known, so they
    are joined in the plainest way. */
struct SliderLaw
{
    double at[5];

    /** Joined by straight lines. */
    constexpr double straight (double slider) const noexcept
    {
        const Place place = find (slider);
        return at[place.index] + (at[place.index + 1] - at[place.index]) * place.along;
    }

    /** Joined so that equal steps of the slider multiply by equal factors:
        for times and rates, which must all be above 0. */
    double geometric (double slider) const noexcept
    {
        const Place place = find (slider);
        return at[place.index] * std::pow (at[place.index + 1] / at[place.index], place.along);
    }

private:
    struct Place
    {
        int index;
        double along;
    };

    static constexpr Place find (double slider) noexcept
    {
        const double quarters = (slider < 0.0 ? 0.0 : (slider > 10.0 ? 10.0 : slider)) / 2.5;
        const int index = quarters >= 4.0 ? 3 : static_cast<int> (quarters);
        return { index, quarters - index };
    }
};

} // namespace junomos
