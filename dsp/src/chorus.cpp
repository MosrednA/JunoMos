#include "junomos/chorus.h"

#include <algorithm>
#include <cmath>

namespace junomos
{

namespace
{
    /** Far below anything audible. */
    constexpr double tiny = 1.0e-15;
}

void Chorus::LowPass::set (double hz, double q, double sampleRate) noexcept
{
    const double g = std::tan (pi * std::min (hz / sampleRate, 0.45));
    const double k = 1.0 / q;
    a1 = 1.0 / (1.0 + g * (g + k));
    a2 = g * a1;
    a3 = g * a2;
}

double Chorus::LowPass::process (double input) noexcept
{
    const double v3 = input - s2;
    const double v1 = a1 * s1 + a2 * v3;
    const double v2 = s2 + a2 * s1 + a3 * v3;
    s1 = 2.0 * v1 - s1;
    s2 = 2.0 * v2 - s2;

    // After the sound has stopped: arrive at zero rather than fade for ever
    // through numbers a processor is slow with.
    if (std::abs (s1) < tiny && std::abs (s2) < tiny)
        s1 = s2 = 0.0;

    return v2;
}

/** Third-order Lagrange interpolation between four samples. */
double Chorus::read (double delaySamples) const noexcept
{
    const int whole = static_cast<int> (delaySamples);
    const double d = delaySamples - whole;
    const int base = writeIndex - whole;

    const double y0 = history[static_cast<size_t> ((base + 1) & mask)];
    const double y1 = history[static_cast<size_t> (base & mask)];
    const double y2 = history[static_cast<size_t> ((base - 1) & mask)];
    const double y3 = history[static_cast<size_t> ((base - 2) & mask)];

    return y0 * (-d * (d - 1.0) * (d - 2.0) / 6.0)
           + y1 * ((d + 1.0) * (d - 1.0) * (d - 2.0) / 2.0)
           + y2 * (-(d + 1.0) * d * (d - 2.0) / 2.0)
           + y3 * ((d + 1.0) * d * (d - 1.0) / 6.0);
}

void Chorus::prepare (double sampleRate)
{
    using namespace chorus_circuit;

    rate = sampleRate;

    const double longest = (std::max (centreSeconds[0] + depthSeconds[0], centreSeconds[1] + depthSeconds[1])) * sampleRate + 8.0;
    int size = 1;

    while (size < static_cast<int> (longest))
        size *= 2;

    history.assign (static_cast<size_t> (size), 0.0);
    mask = size - 1;

    for (auto& line : lines)
    {
        line.first.set (firstCornerHz, firstQ, sampleRate);
        line.second.set (secondCornerHz, secondQ, sampleRate);
    }

    preFirst.set (firstCornerHz, firstQ, sampleRate);
    preSecond.set (secondCornerHz, secondQ, sampleRate);

    smoothing = 1.0 - std::exp (-1.0 / (smoothingSeconds * sampleRate));
    bridged = 1.0 - std::exp (-1.0 / (bridgedSeconds * sampleRate));
    switching = 1.0 - std::exp (-1.0 / (switchSeconds * sampleRate));
    inputCoefficient = 1.0 - std::exp (-2.0 * pi * inputCornerHz / sampleRate);
    couplingCoefficient = 1.0 - std::exp (-2.0 * pi * couplingCornerHz / sampleRate);
    lineCoefficient = 1.0 - std::exp (-2.0 * pi * lineCornerHz / sampleRate);

    reset();
    setButtons (false, false);
}

void Chorus::reset() noexcept
{
    silence();
    phase = 0.0;
    sweep = 0.0;
    wet = 0.0;
    depth = depthTarget;
    hissSources = { Random (0xB0B1u), Random (0xB0B2u) };
}

void Chorus::silence() noexcept
{
    std::fill (history.begin(), history.end(), 0.0);
    writeIndex = 0;
    inputState = 0.0;
    couplingState = 0.0;

    for (auto& line : lines)
    {
        line.loss = 0.0;
        line.first.s1 = line.first.s2 = 0.0;
        line.second.s1 = line.second.s2 = 0.0;
    }

    preFirst.s1 = preFirst.s2 = 0.0;
    preSecond.s1 = preSecond.s2 = 0.0;
}

void Chorus::setButtons (bool one, bool two) noexcept
{
    using namespace chorus_circuit;

    on = one || two;
    both = one && two;

    // With the chorus off the oscillator is left running at its first rate.
    const double period = both ? periodBoth : (two ? periodII : periodI);
    phaseStep = 1.0 / (period * rate);
}

void Chorus::setDepth (double share) noexcept
{
    depthTarget = std::clamp (share, 0.0, 1.0);
}

void Chorus::setNoise (double share) noexcept
{
    // Twice the share is the factor in level: the estimate at 0.5, four
    // times it at 1, rising with the square so the knob's low half stays fine.
    const double amount = 2.0 * std::clamp (share, 0.0, 1.0);
    hiss = chorus_circuit::hissAtFive * amount * amount;
}

void Chorus::process (double input, double& left, double& right) noexcept
{
    using namespace chorus_circuit;

    phase += phaseStep;

    if (phase >= 1.0)
        phase -= 1.0;

    const double triangle = phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase;
    sweep += (both ? smoothing : bridged) * (triangle - sweep);

    const double wetTarget = on ? wetLevel : 0.0;
    wet += switching * (wetTarget - wet);

    if (std::abs (wetTarget - wet) < tiny)
        wet = wetTarget;

    // DEPTH moves as fast as the lines are switched, so turning it does not
    // make the delay jump.
    depth += switching * (depthTarget - depth);

    if (std::abs (depthTarget - depth) < tiny)
        depth = depthTarget;

    const double filtered = preSecond.process (preFirst.process (input));
    couplingState += couplingCoefficient * (filtered - couplingState);
    inputState += inputCoefficient * (filtered - couplingState - inputState);

    if (std::abs (inputState) < tiny)
        inputState = 0.0;

    if (std::abs (couplingState) < tiny)
        couplingState = 0.0;

    // What the line holds, clipped evenly at top and bottom.
    history[static_cast<size_t> (writeIndex)] = clipLevel * tanhFast (inputState / clipLevel);

    // The second line gets the oscillator upside down in I and in II, so
    // one delay grows while the other shrinks. With both buttons in the two
    // move together: the recordings of an instrument show it (left and
    // right delay correlate at +0.999, where I and II give -1), which is
    // why that mode is heard as mono. How the board does it could not be
    // read from the scan.
    const double first = read ((centreSeconds[0] + depthSeconds[0] * depth * sweep) * rate);
    const double second = read ((centreSeconds[1] + (both ? 1.0 : -1.0) * depthSeconds[1] * depth * sweep) * rate);
    const std::array<double, 2> delayed { first, second };
    std::array<double, 2> out {};

    for (size_t i = 0; i < lines.size(); ++i)
    {
        auto& line = lines[i];
        line.loss += lineCoefficient * (delayed[i] - line.loss);

        if (std::abs (line.loss) < tiny)
            line.loss = 0.0;

        // The hiss is as bright as the filters after the line let it be: on
        // the recordings it does not lose its top as the signal does.
        const double noise = hiss > 0.0 ? hiss * hissSources[i].gaussian() : 0.0;
        out[i] = line.second.process (line.first.process (line.loss + noise));
    }

    writeIndex = (writeIndex + 1) & mask;
    left = input + wet * out[0];
    right = input + wet * out[1];
}

} // namespace junomos
