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

void Chorus::Line::silence() noexcept
{
    samples.fill (0.0);
    held = 0.0;
    loss = 0.0;
    first.s1 = first.s2 = 0.0;
    second.s1 = second.s2 = 0.0;
    decimator.reset();
}

double Chorus::Line::advance (double cycles, double lead, double from, double to) noexcept
{
    constexpr int mask = chorus_circuit::samplesHeld - 1;

    // Take in what the clock asks for. The input lies `lead` cycles behind
    // the output, for the time the filters after the line take here.
    const double writeTo = readAt + cycles - lead;

    while (nextWrite <= writeTo)
    {
        const double since = (writeTo - nextWrite) / (writeTo - writtenTo);
        samples[static_cast<size_t> (nextWrite & mask)] = to + (from - to) * since;
        ++nextWrite;
    }

    writtenTo = writeTo;

    // Give out the sample that came in a full line ago, and hold it.
    const double readTo = readAt + cycles;
    double area = 0.0;
    double left = 1.0;

    while (nextRead <= readTo)
    {
        const double since = std::min ((readTo - nextRead) / cycles, left);
        area += held * (left - since);
        left = since;
        held = samples[static_cast<size_t> (nextRead & mask)];
        ++nextRead;
    }

    area += held * left;
    readAt = readTo;

    if (readAt >= chorus_circuit::samplesHeld)
    {
        readAt -= chorus_circuit::samplesHeld;
        writtenTo -= chorus_circuit::samplesHeld;
        nextRead -= chorus_circuit::samplesHeld;
        nextWrite -= chorus_circuit::samplesHeld;
    }

    return area;
}

void Chorus::prepare (double sampleRate)
{
    using namespace chorus_circuit;

    rate = sampleRate;

    // The steps of the lines hold frequencies far above the host's, which
    // the filters after them take down before the decimator does the rest.
    oversampling = Decimator::factorFor (sampleRate);
    fineRate = sampleRate * oversampling;

    for (auto& line : lines)
    {
        line.first.set (firstCornerHz, firstQ, fineRate);
        line.second.set (secondCornerHz, secondQ, fineRate);
        line.decimator.prepare (oversampling);
        line.readAt = line.writtenTo = 0.0;
        line.nextRead = line.nextWrite = 1;
    }

    // One sample more: the input is drawn through the sample before last.
    lateSeconds = (lines[0].decimator.latency() + 1) / sampleRate;

    preFirst.set (firstCornerHz, firstQ, sampleRate);
    preSecond.set (secondCornerHz, secondQ, sampleRate);

    smoothing = 1.0 - std::exp (-1.0 / (smoothingSeconds * sampleRate));
    bridged = 1.0 - std::exp (-1.0 / (bridgedSeconds * sampleRate));
    switching = 1.0 - std::exp (-1.0 / (switchSeconds * sampleRate));
    inputCoefficient = 1.0 - std::exp (-2.0 * pi * inputCornerHz / sampleRate);
    couplingCoefficient = 1.0 - std::exp (-2.0 * pi * couplingCornerHz / sampleRate);
    lineCoefficient = 1.0 - std::exp (-2.0 * pi * lineCornerHz / fineRate);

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
    recent.fill (0.0);
    reached = 0.0;
    inputState = 0.0;
    couplingState = 0.0;

    for (auto& line : lines)
        line.silence();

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
    // Spread over the whole fine band, of which the host's band is a part.
    hiss = chorus_circuit::hissAtFive * amount * amount * std::sqrt (static_cast<double> (oversampling));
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

    // What the lines are given, clipped evenly at top and bottom, and the
    // course between the last samples but one: third-order Lagrange.
    recent = { recent[1], recent[2], recent[3], clipLevel * tanhFast (inputState / clipLevel) };
    std::array<double, 5> course {};
    course[0] = reached;

    for (int k = 1; k <= oversampling; ++k)
    {
        const double d = static_cast<double> (k) / oversampling;
        course[static_cast<size_t> (k)] = recent[0] * (-d * (d - 1.0) * (d - 2.0) / 6.0)
                                          + recent[1] * ((d + 1.0) * (d - 1.0) * (d - 2.0) / 2.0)
                                          + recent[2] * (-(d + 1.0) * d * (d - 2.0) / 2.0)
                                          + recent[3] * ((d + 1.0) * d * (d - 1.0) / 6.0);
    }

    reached = course[static_cast<size_t> (oversampling)];

    // The second line gets the oscillator upside down in I and in II, so
    // one delay grows while the other shrinks. With both buttons in the two
    // move together: the recordings of an instrument show it (left and
    // right delay correlate at +0.999, where I and II give -1), which is
    // why that mode is heard as mono. How the board does it could not be
    // read from the scan.
    const std::array<double, 2> sweeps { sweep, both ? sweep : -sweep };
    std::array<double, 2> out {};

    for (size_t i = 0; i < lines.size(); ++i)
    {
        auto& line = lines[i];
        // Half a cycle more: a sample is held for one, so it is that late on average.
        const double clockHz = (samplesHeld + 0.5) / (centreSeconds[i] + depthSeconds[i] * depth * sweeps[i]);
        const double cycles = clockHz / fineRate;
        const double lead = clockHz * lateSeconds;
        std::array<double, 4> fine {};

        for (int k = 0; k < oversampling; ++k)
        {
            const auto at = static_cast<size_t> (k);
            line.loss += lineCoefficient * (line.advance (cycles, lead, course[at], course[at + 1]) - line.loss);

            if (std::abs (line.loss) < tiny)
                line.loss = 0.0;

            // The hiss is as bright as the filters after the line let it be: on
            // the recordings it does not lose its top as the signal does.
            const double noise = hiss > 0.0 ? hiss * hissSources[i].gaussian() : 0.0;
            fine[at] = line.second.process (line.first.process (line.loss + noise));
        }

        out[i] = line.decimator.process (fine.data());
    }

    left = input + wet * out[0];
    right = input + wet * out[1];
}

} // namespace junomos
