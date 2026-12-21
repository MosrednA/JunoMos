#pragma once

#include "junomos/math.h"

#include <algorithm>
#include <array>
#include <limits>

namespace junomos
{

/** The voltage controlled filter, modelled from the circuit on the CPU board
    (Service Notes, first edition 1983, p. 9, block "VCF").

    The circuit: four transconductance stages in one chip, each charging
    240 pF. The input of every stage is a summing node, 560 ohm to ground, that
    receives the previous stage through 68k and the stage's own output through
    68k. A stage inverts, so the node carries the difference between what goes
    in and what comes out, and the stage's differential pair bends only that
    difference (a tanh). A signal the filter follows easily stays clean; a
    signal that is fast for the cutoff, or large, is rounded.

    Resonance is a second transconductance amplifier. Its inverting input
    takes the filter output through 100k, and its other input takes the filter
    INPUT through 47k, both across 1.5k. Its output current goes back into the
    first summing node. So turning resonance up also adds input signal, which
    is why this filter keeps its low end: the passband falls 7 dB at
    self-oscillation where a plain four-pole loop loses 14 dB. Because input
    and feedback share that amplifier's tanh, a loud input also pushes the
    resonance down, and the same tanh sets the level of self-oscillation.

    Signals are in units of the differential pair's own scale (twice the
    thermal voltage, about 52 mV) as seen at a stage input. The oscillator
    level in those units is in voice.h. */
namespace vcf_circuit
{
    inline constexpr double inputResistor = 10.0e3;        // R14
    inline constexpr double stageResistor = 68.0e3;        // R7 R8 R10 R11 R17 R16 R12
    inline constexpr double stageShunt = 560.0;            // R6 R9 R18 R15
    inline constexpr double resonanceOutputResistor = 100.0e3; // R3, filter output to the amplifier
    inline constexpr double resonanceInputResistor = 47.0e3;   // R5, filter input to the amplifier
    inline constexpr double resonanceShunt = 1.5e3;        // R1 R2

    constexpr double parallel (double a, double b) noexcept { return a * b / (a + b); }

    inline constexpr double firstNode = parallel (parallel (stageShunt, stageResistor), inputResistor);
    inline constexpr double laterNode = parallel (parallel (stageShunt, stageResistor), stageResistor);

    /** Volts at a stage input per volt of stage output; the unit of every
        stage variable below. */
    inline constexpr double stageGain = laterNode / stageResistor;

    /** The first node is loaded by the 10k input resistor as well, so the
        first stage feeds a little less of itself back: its pole sits 4.5 %
        below the other three and it has that much gain. */
    inline constexpr double firstStageFeedback = (firstNode / stageResistor) / stageGain;

    /** Filter output into the resonance amplifier. */
    inline constexpr double feedback = (resonanceShunt / (resonanceShunt + resonanceOutputResistor)) / stageGain;

    /** Filter input into the resonance amplifier. */
    inline constexpr double feedForward = (resonanceShunt / (resonanceShunt + resonanceInputResistor))
                                          / (firstNode / inputResistor);
}

/** Where the small-signal loop resonates and how much resonance current it
    needs to oscillate, found from the pole positions. */
struct VcfLoop
{
    /** Resonant frequency as a fraction of the integrator rate. */
    double resonantRatio;

    /** Resonance (current gain of the amplifier into the first node) at which
        the loop gain reaches one. */
    double criticalResonance;
};

inline VcfLoop analyseVcfLoop() noexcept
{
    const double rho = vcf_circuit::firstStageFeedback;
    double w = 1.0;

    // Total phase of the four poles is half a turn at resonance.
    for (int i = 0; i < 20; ++i)
    {
        const double phase = std::atan (w / rho) + 3.0 * std::atan (w) - pi;
        const double slope = (1.0 / rho) / (1.0 + (w / rho) * (w / rho)) + 3.0 / (1.0 + w * w);
        w -= phase / slope;
    }

    const double magnitude = std::sqrt (rho * rho + w * w) * std::pow (1.0 + w * w, 1.5);
    return { w, magnitude / vcf_circuit::feedback };
}

inline const VcfLoop& vcfLoop() noexcept
{
    static const VcfLoop loop = analyseVcfLoop();
    return loop;
}

/** The two trimmers of the service procedure, set by measuring the model the
    way the notes measure the instrument (tools/calibrate.cpp prints them).

    8-1 RESONANCE: with the oscillators off and RESO at 10, the filter's own
    oscillation is trimmed to the same 4 V p-p that a 50 % pulse gives through
    the open filter (item 5-1). 8-2 FREQUENCY: the cutoff is tuned by counting
    that oscillation, so a set frequency means the pitch at RESO 10, which
    sits a little below the small-signal resonance. */
namespace vcf_calibration
{
    /** Resonance current gain with RESO at 10. */
    inline constexpr double resonanceAtTen = 2.278;

    /** Pitch of the oscillation at RESO 10 over the small-signal resonant
        frequency. The stages round the oscillation, which slows it down. */
    inline constexpr double selfOscillationPitch = 0.9228;
}

class Vcf
{
public:
    /** How often the four stages may be evaluated for one sample before the
        slow, certain way is taken (see solveByBisection). */
    static constexpr int maxIterations = 40;

    /** What the two inputs of each differential pair differ by inside the
        chip: the four stages, then the resonance amplifier, in units of the
        pairs' scale. No pair is perfect; without this the filter is
        symmetrical and makes no even harmonics of its own. */
    using Offsets = std::array<double, 5>;

    void setOffsets (const Offsets& values) noexcept { offset = values; }

    void reset() noexcept
    {
        output.fill (0.0);
        state.fill (0.0);
        iterations = 0;
    }

    /** Puts the filter where it comes to rest without a signal, which the
        offsets hold a little away from zero, and returns its output there.
        At rest no stage passes current: every pair's input is zero. Stages 2
        to 4 give their outputs from the first one's, which leaves one
        equation, solved by Newton's method. */
    double settle (double resonance) noexcept
    {
        const double rho = vcf_circuit::firstStageFeedback;
        const double beta = vcf_circuit::feedback;
        const double last = offset[2] - offset[1] - offset[3];
        double y1 = 0.0;

        for (int i = 0; i < 4; ++i)
        {
            const double tr = tanhFast (offset[4] - beta * (last - y1));
            y1 -= (rho * y1 + resonance * tr + offset[0]) / (rho + resonance * beta * (1.0 - tr * tr));
        }

        const double y2 = -offset[1] - y1;
        const double y3 = -offset[2] - y2;
        output = { y1, y2, y3, -offset[3] - y3 };
        state = output;
        return output[3];
    }

    /** Integrator gain for a filter tuned to `hz`, as the service procedure
        tunes it (see vcf_calibration). The bilinear warp is taken at the
        resonant frequency, so the pitch of the resonance is exact at every
        sample rate. */
    static double integratorGain (double hz, double sampleRate) noexcept
    {
        const double resonantHz = hz / vcf_calibration::selfOscillationPitch;
        const double turns = std::min (resonantHz / sampleRate, 0.45);
        return std::tan (pi * turns) / vcfLoop().resonantRatio;
    }

    /** One sample. `g` comes from integratorGain, `resonance` is the current
        gain of the resonance amplifier (0 to resonanceAtTen and beyond).

        The four stages and the resonance amplifier are solved together with
        the trapezoidal rule and Newton's method, so there is no delay in the
        loop and the resonance stays in tune up to the top (the "zero-delay
        feedback" approach of Zavalishin, "The Art of VA Filter Design", 2012,
        with the full nonlinear system solved per sample instead of
        linearised).

        With the cutoff far up, a full Newton step can throw a stage from one
        side of its curve to the other and back. So a step that makes the
        equations fit worse is halved until it helps (a backtracking line
        search; Nocedal and Wright, "Numerical Optimization", 2006, ch. 11).
        The Jacobian is never singular, which makes that always possible. */
    double process (double input, double g, double resonance) noexcept
    {
        const double rho = vcf_circuit::firstStageFeedback;
        const double beta = vcf_circuit::feedback;
        const double forward = vcf_circuit::feedForward * input;

        double y1 = output[0], y2 = output[1], y3 = output[2], y4 = output[3];
        double from1 = y1, from2 = y2, from3 = y3, from4 = y4;
        double step1 = 0.0, step2 = 0.0, step3 = 0.0, step4 = 0.0;
        double misfitBefore = std::numeric_limits<double>::infinity();
        double scale = 1.0;
        bool solved = false;
        int used = 0;

        while (used < maxIterations)
        {
            ++used;

            const double tr = tanhFast (forward - beta * y4 + offset[4]);
            const double t1 = tanhFast (input + rho * y1 + resonance * tr + offset[0]);
            const double t2 = tanhFast (y1 + y2 + offset[1]);
            const double t3 = tanhFast (y2 + y3 + offset[2]);
            const double t4 = tanhFast (y3 + y4 + offset[3]);

            const double f1 = y1 - state[0] + g * t1;
            const double f2 = y2 - state[1] + g * t2;
            const double f3 = y3 - state[2] + g * t3;
            const double f4 = y4 - state[3] + g * t4;
            const double misfit = f1 * f1 + f2 * f2 + f3 * f3 + f4 * f4;

            if (misfit > misfitBefore)
            {
                scale *= 0.5;
                y1 = from1 + scale * step1;
                y2 = from2 + scale * step2;
                y3 = from3 + scale * step3;
                y4 = from4 + scale * step4;
                continue;
            }

            const double d1 = g * (1.0 - t1 * t1);
            const double d2 = g * (1.0 - t2 * t2);
            const double d3 = g * (1.0 - t3 * t3);
            const double d4 = g * (1.0 - t4 * t4);
            const double q = resonance * beta * (1.0 - tr * tr);

            // The Jacobian is a bidiagonal chain plus the one feedback term,
            // so stages 2 to 4 are written as a + b * (change of stage 1).
            const double i2 = 1.0 / (1.0 + d2);
            const double i3 = 1.0 / (1.0 + d3);
            const double i4 = 1.0 / (1.0 + d4);
            const double a2 = -f2 * i2;
            const double b2 = -d2 * i2;
            const double a3 = (-f3 - d3 * a2) * i3;
            const double b3 = -d3 * b2 * i3;
            const double a4 = (-f4 - d4 * a3) * i4;
            const double b4 = -d4 * b3 * i4;

            step1 = (-f1 + d1 * q * a4) / (1.0 + d1 * rho - d1 * q * b4);
            step2 = a2 + b2 * step1;
            step3 = a3 + b3 * step1;
            step4 = a4 + b4 * step1;

            from1 = y1;
            from2 = y2;
            from3 = y3;
            from4 = y4;
            misfitBefore = misfit;
            scale = 1.0;

            y1 += step1;
            y2 += step2;
            y3 += step3;
            y4 += step4;

            const double largest = std::max (std::max (std::abs (step1), std::abs (step2)),
                                             std::max (std::abs (step3), std::abs (step4)));

            if (largest < tolerance)
            {
                solved = true;
                break;
            }
        }

        iterations = used;

        if (! solved)
        {
            const auto certain = solveByBisection (input, g, resonance);
            y1 = certain[0];
            y2 = certain[1];
            y3 = certain[2];
            y4 = certain[3];
        }

        // Trapezoidal state for the next sample: y = state - g * tanh(node).
        state[0] = 2.0 * y1 - state[0];
        state[1] = 2.0 * y2 - state[1];
        state[2] = 2.0 * y3 - state[2];
        state[3] = 2.0 * y4 - state[3];

        output = { y1, y2, y3, y4 };
        return y4;
    }

    /** How often the last sample evaluated the stages; maxIterations means
        Newton gave up and the sample was solved by bisection. */
    int lastIterations() const noexcept { return iterations; }

    /** The same equations solved without Newton, for the sample Newton could
        not finish and as a reference in the tests. Slow.

        Each stage on its own, y + g tanh(a + c y) = s, rises with y, so it
        has one root between s - g and s + g. Guess the last stage's output:
        the resonance amplifier then gives the first stage its input, and the
        chain gives a last-stage output that falls as the guess rises. Where
        the two meet is the answer, and it is the only one. */
    std::array<double, 4> solveByBisection (double input, double g, double resonance) const noexcept
    {
        const double rho = vcf_circuit::firstStageFeedback;
        const double beta = vcf_circuit::feedback;
        const double forward = vcf_circuit::feedForward * input;

        const auto stage = [g] (double s, double a, double c) noexcept
        {
            double low = s - g, high = s + g;

            for (int i = 0; i < bisections; ++i)
            {
                const double middle = 0.5 * (low + high);

                if (middle - s + g * tanhFast (a + c * middle) > 0.0)
                    high = middle;
                else
                    low = middle;
            }

            return 0.5 * (low + high);
        };

        double low = state[3] - g, high = state[3] + g;
        std::array<double, 4> y {};

        for (int i = 0; i < bisections; ++i)
        {
            const double guess = 0.5 * (low + high);
            y[0] = stage (state[0], input + resonance * tanhFast (forward - beta * guess + offset[4]) + offset[0], rho);
            y[1] = stage (state[1], y[0] + offset[1], 1.0);
            y[2] = stage (state[2], y[1] + offset[2], 1.0);
            y[3] = stage (state[3], y[2] + offset[3], 1.0);

            if (y[3] > guess)
                low = guess;
            else
                high = guess;
        }

        return y;
    }

private:
    /** Newton converges quadratically near the answer: once a step is this
        small, what is left is of the order of its square. */
    static constexpr double tolerance = 1.0e-6;
    static constexpr int bisections = 52;

    Offsets offset {};
    std::array<double, 4> output {};
    std::array<double, 4> state {};
    int iterations = 0;
};

} // namespace junomos
