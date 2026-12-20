#pragma once

#include "junomos/math.h"

#include <cmath>

namespace junomos
{

/** The first part of the chorus board (Service Notes PDF p. 5): the high-pass
    filter and the level VCA that all six voices pass together. */
namespace output_circuit
{
    /** The HPF switch puts one of three capacitors in series (C29, C28, C27).
        Behind them sit R66 (470k) to ground and R69 (33k) into the VCA, whose
        input is taken as a virtual ground: a first-order high-pass. */
    inline constexpr double load = 1.0 / (1.0 / 470.0e3 + 1.0 / 33.0e3);

    /** On the recorded instrument (see panel_laws.h) the three corners read
        250, 555 and 1173 Hz where these parts give 235, 517 and 1102: all
        three 6.7 % higher, so one cause. It is taken as the load. */
    inline constexpr double measuredOverParts = 1.067;

    inline constexpr double cornerHz (double farads) noexcept
    {
        return measuredOverParts / (2.0 * pi * load * farads);
    }

    /** Position 0 has no capacitor; what is left on this board is the
        coupling capacitor C47 (10 uF) into R70 (33k), 0.5 Hz. The recorded
        instrument loses its low end sooner than the coupling capacitors
        read from the notes add up to (1 Hz and 2.4 Hz in each voice, 0.5 Hz
        here): the flat top of a 55 Hz pulse falls as one corner of 13.7 Hz
        would make it. Which part does that is not known, and the recorder
        may have a share in it. The 10 Hz that is missing is put here. */
    inline constexpr double openCornerHz = 10.0;

    inline constexpr double corners[4] { openCornerHz, cornerHz (0.022e-6), cornerHz (0.01e-6),
                                         cornerHz (0.0047e-6) };

    /** The top of the instrument. Against the model, the recorded sawtooth
        through the open filter is down 0.3 dB at 5 kHz, 1.2 dB at 10.5 kHz,
        2.1 dB at 14 kHz and 3.2 dB at 17.6 kHz, whatever the note: one
        low-pass at 18 kHz fits all of that within 0.3 dB. Where it sits (the
        filter chip's own bandwidth, the amplifiers behind it) is not known,
        and the recorder may have a share in it. */
    inline constexpr double topCornerHz = 18000.0;

    /** VCA LEVEL reaches the uPC1252 through an inverting stage (R62 15k in,
        R73 39k back, R79 150k to -15 V) and a divider of 2.2k over 22 ohm
        (R72, R68). Read as a differential pair that steers the signal
        current, with the slider's voltage running from 0 to 5 V, that gave
        0.97 at 10, 0.73 at 5 and 0.19 at 0: 14 dB, most of it in the lower
        half. Both the voltage and the chip's inner circuit were guesses.

        The recorded instrument (see panel_laws.h) says otherwise: against
        the slider's middle it is 9.2 dB down at 0 and 10.3 dB up at 10,
        19.5 dB between the stops and as good as the same number of dB for
        every unit. That is the law here. The slider still never closes the
        VCA, as the chorus adjustment (p. 25) wants when it puts a test
        signal through with VCA LEVEL at "approx. 0". */
    inline constexpr double levelDecibelsPerUnit = 1.95;

    /** At 7 the gain is left where the reading of the circuit had it, so
        that the chorus's lines, whose clipping and hiss were set at that
        level, are driven as before. */
    inline constexpr double levelGainAtSeven = 0.88;

    inline double levelGain (double slider) noexcept
    {
        return levelGainAtSeven * std::pow (10.0, levelDecibelsPerUnit * (slider - 7.0) / 20.0);
    }
}

/** The high-pass filter: one capacitor and one resistance, solved with the
    trapezoidal rule. */
class Hpf
{
public:
    void reset() noexcept { state = 0.0; }

    static double coefficient (double hz, double sampleRate) noexcept
    {
        const double g = std::tan (pi * hz / sampleRate);
        return g / (1.0 + g);
    }

    double process (double input, double coefficient) noexcept
    {
        const double step = coefficient * (input - state);
        const double low = state + step;
        state = low + step;

        // Let go of the last of the charge, rather than fade for minutes
        // through numbers a processor is slow with.
        if (std::abs (state) < 1.0e-9)
            state = 0.0;

        return input - low;
    }

private:
    double state = 0.0;
};

} // namespace junomos
