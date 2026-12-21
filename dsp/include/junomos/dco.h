#pragma once

#include "junomos/math.h"

namespace junomos
{

/** The master oscillator that every voice divides down (Service Notes p. 14:
    1 902 810 Hz over 4305 gives A4 at 442 Hz). Here it is set for A4 at 440. */
inline constexpr double masterOscillatorHz = 440.0 * 4305.0;

/** The 16-bit divisor the counter is loaded with for a pitch. The pitch a
    voice plays is the master oscillator over a whole number, so high notes
    are a fraction of a cent off, as on the instrument. */
inline double dcoDivisor (double pitchHz) noexcept
{
    const double divisor = std::round (masterOscillatorHz / pitchHz);
    return divisor < 1.0 ? 1.0 : (divisor > 65535.0 ? 65535.0 : divisor);
}

/** The three waveforms of one voice, each with a peak of 1, as they leave the
    waveform converter (Service Notes pp. 14-15).

    The counter resets a capacitor that then ramps down: the sawtooth. A
    comparator on that ramp makes the pulse, and a flip-flop on the counter
    makes the sub oscillator one octave down. All three therefore share their
    edges: the pulse rises where the sawtooth jumps up, and the sub oscillator
    turns over on that same edge. */
struct DcoWaves
{
    double saw;
    double pulse;
    double sub;
};

class Dco
{
public:
    /** Puts the counter at a place in its cycle, with the sub oscillator's
        flip-flop in its first half. */
    void setPhase (double newPhase) noexcept
    {
        phase = newPhase - std::floor (newPhase);
        subLevel = 1.0;
    }

    /** One sample of the counter and sub flip-flop, even with the VCA closed.
        The increment is in cycles per sample and always less than one. */
    void advance (double increment) noexcept
    {
        phase += increment;

        if (phase >= 1.0)
        {
            phase -= 1.0;
            subLevel = -subLevel;
        }
    }

    /** `width` is the part of the cycle the pulse is high (0.5 for a
        square, down to 0.05 with PWM at 10). */
    DcoWaves tick (double increment, double width) noexcept
    {
        advance (increment);

        DcoWaves waves;
        waves.saw = 1.0 - 2.0 * phase + polyBlep (phase, increment);

        double afterFall = phase - width;

        if (afterFall < 0.0)
            afterFall += 1.0;

        waves.pulse = (phase < width ? 1.0 : -1.0) + polyBlep (phase, increment) - polyBlep (afterFall, increment);

        // The sub oscillator has just turned over (first branch of polyBlep)
        // or is about to (second branch).
        const double edge = polyBlep (phase, increment);
        waves.sub = phase < 0.5 ? subLevel + subLevel * edge : subLevel - subLevel * edge;
        return waves;
    }

private:
    double phase = 0.0;
    double subLevel = 1.0;
};

} // namespace junomos
