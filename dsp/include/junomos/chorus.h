#pragma once

#include "junomos/math.h"

#include <array>
#include <vector>

namespace junomos
{

/** The chorus: two bucket-brigade delay lines (MN3009, 256 stages) whose
    delay is swept in opposite directions by one slow oscillator. Each output
    is the direct signal plus one of the two lines, which is what makes it
    stereo. Chorus board, Service Notes PDF p. 5; its oscillator is on panel
    board B, PDF p. 25. */
namespace chorus_circuit
{
    /** The oscillator is a comparator and an integrator (R8 100k, C3 0.1 uF).
        The comparator turns over when the triangle reaches 33k/47k of its own
        output (R7 as modified, R12), and it drives the integrator through
        R11 (270k) with a resistor to ground switched in: 3.9k for I, 6.8k for
        II, none for both. One period is then 4 * (33/47) * R8 * C3 over the
        divider's ratio. */
    inline constexpr double periodOver (double ratio) noexcept
    {
        return 4.0 * (33.0 / 47.0) * 100.0e3 * 0.1e-6 / ratio;
    }

    inline constexpr double dividerWith (double shunt) noexcept
    {
        const double lower = 1.0 / (1.0 / shunt + 1.0 / 100.0e3);
        return lower / (270.0e3 + lower);
    }

    /** 2.05 s and 1.22 s; the schematic's own legend says 2 s and 1.2 s. */
    inline constexpr double periodI = periodOver (dividerWith (3.9e3));
    inline constexpr double periodII = periodOver (dividerWith (6.8e3));

    /** 0.104 s. The legend's figure for this one is not readable. */
    inline constexpr double periodBoth = periodOver (100.0e3 / 370.0e3);

    /** With both buttons in, a FET (TR1) opens and the triangle has to pass
        R6 (150k) into C2 (1 uF), which leaves 1.7 V p-p of the 20 V p-p; the
        legend says 1.6 V p-p. Otherwise the FET bridges the resistor: its
        on-resistance, about 500 ohm, is an estimate. */
    inline constexpr double smoothingSeconds = 150.0e3 * 1.0e-6;
    inline constexpr double bridgedSeconds = 500.0 * 1.0e-6;

    /** The filters before and after each delay line are the same pair of
        emitter followers with 22k, 22k and two capacitors: 820 pF with
        680 pF, then 1800 pF with 270 pF. Corner 1/(2 pi R sqrt(C1 C2)),
        Q = sqrt(C1/C2)/2. */
    inline constexpr double firstCornerHz = 9688.0;
    inline constexpr double firstQ = 0.549;
    inline constexpr double secondCornerHz = 10377.0;
    inline constexpr double secondQ = 1.291;

    /** R15 (10k) and C7 (2200 pF) at the delay line's input. */
    inline constexpr double inputCornerHz = 7234.0;

    /** How long the lines delay. This could not be worked out from the clock
        oscillator in the scan: an estimate, chosen as a delay that moves in a
        straight line with the oscillator's voltage between 1.65 and 5.35 ms,
        in line with what is commonly reported for the instrument. */
    inline constexpr double centreSeconds = 3.5e-3;
    inline constexpr double depthSeconds = 1.85e-3;

    /** The output amplifiers mix the direct signal through 47k and a delay
        line through 39k (R86, R89). The loss through the line itself, 0.95,
        is an estimate. */
    inline constexpr double wetLevel = (47.0 / 39.0) * 0.95;

    /** The lines are switched in by FETs behind 150k and 1 uF (R57, C26);
        the time is taken from those two parts and is approximate. */
    inline constexpr double switchSeconds = 0.03;
}

class Chorus
{
public:
    /** Allocates; call it outside the audio thread. */
    void prepare (double sampleRate);
    void reset() noexcept;

    /** Empties the delay lines and the filters; the oscillator runs on. */
    void silence() noexcept;

    /** The two buttons. Both in is the third mode, neither is off. */
    void setButtons (bool one, bool two) noexcept;

    void process (double input, double& left, double& right) noexcept;

private:
    /** Second-order low-pass. A. Simper, "Linear Trapezoidal Integrated SVF"
        (Cytomic, 2013). */
    struct LowPass
    {
        void set (double hz, double q, double sampleRate) noexcept;
        double process (double input) noexcept;

        double a1 = 0.0, a2 = 0.0, a3 = 0.0;
        double s1 = 0.0, s2 = 0.0;
    };

    /** What comes after one delay line: its two filter stages. */
    struct LineOutput
    {
        LowPass first, second;
    };

    double read (double delaySamples) const noexcept;

    double rate = 48000.0;

    /** Both lines get the same signal, so one record of it serves both;
        each reads it at its own delay. Its length is a power of two. */
    std::vector<double> history;
    int mask = 0;
    int writeIndex = 0;
    double inputState = 0.0;

    bool both = false;
    bool on = false;
    double phase = 0.0;
    double phaseStep = 0.0;
    double sweep = 0.0;
    double wet = 0.0;

    double smoothing = 0.0;
    double bridged = 0.0;
    double switching = 0.0;
    double inputCoefficient = 0.0;

    LowPass preFirst, preSecond;
    std::array<LineOutput, 2> lines;
};

} // namespace junomos
