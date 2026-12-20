#include "junomos/chorus.h"

#include <algorithm>
#include <cmath>

namespace junomos
{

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
    return v2;
}

/** Third-order Lagrange interpolation between four samples. */
double Chorus::Line::read (double delaySamples, int writeIndex) const noexcept
{
    const int whole = static_cast<int> (delaySamples);
    const double d = delaySamples - whole;
    const int size = static_cast<int> (buffer.size());
    const int base = writeIndex - whole + size;

    const double y0 = buffer[static_cast<size_t> ((base + 1) % size)];
    const double y1 = buffer[static_cast<size_t> (base % size)];
    const double y2 = buffer[static_cast<size_t> ((base - 1) % size)];
    const double y3 = buffer[static_cast<size_t> ((base - 2) % size)];

    return y0 * (-d * (d - 1.0) * (d - 2.0) / 6.0)
           + y1 * ((d + 1.0) * (d - 1.0) * (d - 2.0) / 2.0)
           + y2 * (-(d + 1.0) * d * (d - 2.0) / 2.0)
           + y3 * ((d + 1.0) * d * (d - 1.0) / 6.0);
}

void Chorus::prepare (double sampleRate)
{
    using namespace chorus_circuit;

    rate = sampleRate;

    const double longest = (centreSeconds + depthSeconds) * sampleRate + 8.0;
    int size = 1;

    while (size < static_cast<int> (longest))
        size *= 2;

    for (auto& line : lines)
    {
        line.buffer.assign (static_cast<size_t> (size), 0.0);
        line.first.set (firstCornerHz, firstQ, sampleRate);
        line.second.set (secondCornerHz, secondQ, sampleRate);
    }

    preFirst.set (firstCornerHz, firstQ, sampleRate);
    preSecond.set (secondCornerHz, secondQ, sampleRate);

    smoothing = 1.0 - std::exp (-1.0 / (smoothingSeconds * sampleRate));
    bridged = 1.0 - std::exp (-1.0 / (bridgedSeconds * sampleRate));
    switching = 1.0 - std::exp (-1.0 / (switchSeconds * sampleRate));
    inputCoefficient = 1.0 - std::exp (-2.0 * pi * inputCornerHz / sampleRate);

    reset();
    setButtons (false, false);
}

void Chorus::reset() noexcept
{
    for (auto& line : lines)
    {
        std::fill (line.buffer.begin(), line.buffer.end(), 0.0);
        line.inputState = 0.0;
        line.first.s1 = line.first.s2 = 0.0;
        line.second.s1 = line.second.s2 = 0.0;
    }

    preFirst.s1 = preFirst.s2 = 0.0;
    preSecond.s1 = preSecond.s2 = 0.0;
    writeIndex = 0;
    phase = 0.0;
    sweep = 0.0;
    wet = 0.0;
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

void Chorus::process (double input, double& left, double& right) noexcept
{
    using namespace chorus_circuit;

    phase += phaseStep;

    if (phase >= 1.0)
        phase -= 1.0;

    const double triangle = phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase;
    sweep += (both ? smoothing : bridged) * (triangle - sweep);
    wet += switching * ((on ? wetLevel : 0.0) - wet);

    const double filtered = preSecond.process (preFirst.process (input));
    const int size = static_cast<int> (lines[0].buffer.size());
    double out[2];

    for (size_t i = 0; i < 2; ++i)
    {
        auto& line = lines[i];
        line.inputState += inputCoefficient * (filtered - line.inputState);
        line.buffer[static_cast<size_t> (writeIndex)] = line.inputState;

        // The second line gets the oscillator upside down.
        const double seconds = centreSeconds + (i == 0 ? depthSeconds : -depthSeconds) * sweep;
        const double delayed = line.read (seconds * rate, writeIndex);
        out[i] = line.second.process (line.first.process (delayed));
    }

    writeIndex = (writeIndex + 1) % size;
    left = input + wet * out[0];
    right = input + wet * out[1];
}

} // namespace junomos
