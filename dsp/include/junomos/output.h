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

    inline constexpr double cornerHz (double farads) noexcept { return 1.0 / (2.0 * pi * load * farads); }

    /** Position 0 has no capacitor; what is left is the coupling capacitor
        C47 (10 uF) into R70 (33k). */
    inline constexpr double corners[4] { 1.0 / (2.0 * pi * 33.0e3 * 10.0e-6), cornerHz (0.022e-6),
                                         cornerHz (0.01e-6), cornerHz (0.0047e-6) };

    /** VCA LEVEL reaches the uPC1252 through an inverting stage (R62 15k in,
        R73 39k back, R79 150k to -15 V) and a divider of 2.2k over 22 ohm
        (R72, R68): between +39 mV and -90 mV on what is taken to be a
        differential pair that steers the signal current. The slider's voltage
        is assumed to run from 0 to 5 V.

        That gives 0.97 at 10, 0.73 at 5 and 0.19 at 0: the slider never
        closes the VCA. The chorus adjustment (p. 25) agrees, in that it puts
        a test signal through with VCA LEVEL at "approx. 0". */
    inline double levelGain (double slider) noexcept
    {
        const double inverted = 15.0 * 39.0 / 150.0 - (39.0 / 15.0) * 0.5 * slider;
        const double control = inverted * 22.0 / 2222.0;
        return 1.0 / (1.0 + std::exp (control / 0.02585));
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
