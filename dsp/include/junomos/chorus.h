#pragma once

#include "junomos/decimator.h"
#include "junomos/math.h"

#include <array>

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

    /** From the parts: 2.05 s and 1.22 s, where the schematic's own legend
        says 2 s and 1.2 s; and 0.104 s with both buttons, where the
        legend's figure is not readable. */
    inline constexpr double partsPeriodI = periodOver (dividerWith (3.9e3));
    inline constexpr double partsPeriodII = periodOver (dividerWith (6.8e3));
    inline constexpr double partsPeriodBoth = periodOver (100.0e3 / 370.0e3);

    /** The rates used: those measured on recordings of an instrument
        (pendragon-andyh, Juno60/Chorus/README.md: 0.513, 0.863 and
        9.75 Hz). The parts give 5 % slower in I and II and 1 % with both,
        within the tolerance of the capacitors; the recordings are what an
        instrument does. */
    inline constexpr double periodI = 1.0 / 0.513;
    inline constexpr double periodII = 1.0 / 0.863;
    inline constexpr double periodBoth = 1.0 / 9.75;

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

    /** C6 (0.1 uF) couples the signal into the line, onto R14 (100k) to the
        bias trimmer: a high-pass at 16 Hz. */
    inline constexpr double couplingCornerHz = 15.9;

    /** Where a line starts to clip, as a peak at its input in the engine's
        units. The adjustment (Service Notes PDF p. 19, printed p. 25,
        VR1 and VR2) centres the bias so that the line clips evenly at top
        and bottom, so it does clip when driven hard; at what level could
        not be worked out from the scan. An estimate: the loudest chord of
        the panel (peaks of 0.51 here at LEVEL 10) loses about 1 dB at its
        peaks in the delayed copy; ordinary playing stays clean. */
    inline constexpr double clipLevel = 0.8;

    /** The hiss of a line, as RMS where it leaves the line, with NOISE at
        5. Measured on the recordings: with a chorus button in, the hiss
        between the notes is 61 dB under a sawtooth on A2 with the filter
        open (2 to 8 kHz), and as bright as the filters after the line
        leave it; with the chorus off there is none. This level gives the
        same against the same note at LEVEL 7, which assumes the recording
        was made near that setting. At 10 it is four times as loud. */
    inline constexpr double hissAtFive = 3.2e-5;

    /** How long the lines delay, per line: the middle and how far either
        way. The clock oscillator could not be worked out from the scan;
        these are fitted to recordings of an instrument (pendragon-andyh,
        Juno60/Chorus, a sawtooth on A2 through I and II; see
        docs/chorus-and-lfo.md). The first line (left) runs from 1.51 to
        5.16 ms, the second (right) from 1.51 to 5.40 ms: its clock spans a
        little more, as two clock oscillators within tolerance may. The
        delay moves in a straight line with the oscillator's voltage. */
    inline constexpr std::array<double, 2> centreSeconds { 3.335e-3, 3.455e-3 };
    inline constexpr std::array<double, 2> depthSeconds { 1.825e-3, 1.945e-3 };

    /** The output amplifiers mix the direct signal through 47k and a delay
        line through 39k (R86, R89). What the line itself gives, 1.14, is
        measured on the same recordings: the delayed copy is 2.7 dB above
        the direct signal at low frequencies. */
    inline constexpr double wetLevel = (47.0 / 39.0) * 1.14;

    /** A line of 256 stages holds 128 samples: two clock phases move a
        sample on by two stages a cycle (MN3009 data sheet: delay = stages
        over twice the clock). So the clock is 128 over the delay, 24 to
        85 kHz over the sweep, and the line gives its samples out as steps
        that long. */
    inline constexpr int samplesHeld = 128;

    /** Each delayed copy loses more of its top than the filters above and
        the steps take: measured on the recordings, where a first-order
        low-pass fits. The schematic shows no such part; the transfer losses
        inside the lines are the likely cause. */
    inline constexpr double lineCornerHz = 5500.0;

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

    /** How far the lines are swept, 0 to 1 of the circuit's sweep. Not on
        the instrument. */
    void setDepth (double share) noexcept;

    /** The lines' hiss, 0 to 1: 0.5 is the estimate of the instrument's. */
    void setNoise (double share) noexcept;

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

    /** One delay line and its two filter stages. It counts in cycles of its
        own clock: `readAt` is where the clock is, `writtenTo` how far the
        input has been taken in, and a sample leaves a full line after it
        came in. */
    struct Line
    {
        std::array<double, chorus_circuit::samplesHeld> samples {};
        double readAt = 0.0;
        double writtenTo = 0.0;
        int nextRead = 1;
        int nextWrite = 1;
        double held = 0.0; // what the line gives out until the next cycle
        double loss = 0.0; // the line's own roll-off, see lineCornerHz
        LowPass first, second;
        Decimator decimator;

        void silence() noexcept;

        /** One fine step of the clock, over which the input goes from `from`
            to `to`. Returns the mean of what the line gives out. */
        double advance (double cycles, double lead, double from, double to) noexcept;
    };

    /** The lines run this many times over the host rate. */
    int oversampling = 4;
    double rate = 48000.0;
    double fineRate = 192000.0;

    /** How much later than the direct signal the lines' path is by its own
        filters here; the lines take their input in that much later. */
    double lateSeconds = 0.0;

    /** The lines' input, the last four host samples, and the value the last
        fine step between them ended at. */
    std::array<double, 4> recent {};
    double reached = 0.0;
    double inputState = 0.0;
    double couplingState = 0.0;

    bool both = false;
    bool on = false;
    double phase = 0.0;
    double phaseStep = 0.0;
    double sweep = 0.0;
    double wet = 0.0;
    double depth = 1.0;
    double depthTarget = 1.0;
    double hiss = 0.0;

    double smoothing = 0.0;
    double bridged = 0.0;
    double switching = 0.0;
    double inputCoefficient = 0.0;
    double couplingCoefficient = 0.0;
    double lineCoefficient = 0.0;

    LowPass preFirst, preSecond;
    std::array<Line, 2> lines;
    std::array<Random, 2> hissSources { Random (0xB0B1u), Random (0xB0B2u) };
};

} // namespace junomos
