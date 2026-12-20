#pragma once

#include "junomos/math.h"

#include <algorithm>
#include <cmath>

namespace junomos
{

/** The LFO and its delay on panel board A (Service Notes PDF p. 23), with the
    figures of adjustment items 7-1 to 7-4 (printed p. 23-24). */
namespace lfo_circuit
{
    /** Slowest rate of the specification (p. 1); RATE at 10 is trimmed to a
        45 ms period (item 7-1). The rate voltage reaches the oscillator's
        amplifier through a plain resistor (R52, 12k), so the rate is taken as
        linear in the slider. */
    inline constexpr double slowestHz = 0.3;
    inline constexpr double fastestHz = 22.0;

    /** The oscillator makes a 20 V p-p triangle. It enters the delay VCA (a
        BA662) through 100k across 1k: 99 mV peak on a differential pair with
        a thermal voltage of 25.85 mV, which rounds the tips. That is why the
        notes draw a sine at TP19 (fig. 29). */
    inline constexpr double shaperDrive = 10.0 * (1.0e3 / 101.0e3) / (2.0 * 0.02585);
    inline constexpr double shaperTop = tanhFast (shaperDrive);

    /** The delay is one ramp at TP20 (legend on the schematic). After a key
        it starts at -12 V; the VCA opens at 1 V and is fully open at 7 V.
        With DELAY TIME at 10 the LFO reappears after 2 s (item 7-4), so the
        ramp climbs 13 V in 2 s. In units of the 6 V the VCA needs: */
    inline constexpr double autoStart = -13.0 / 6.0;
    inline constexpr double autoRateAtTen = (13.0 / 2.0) / 6.0;

    /** With the LFO TRIG button the ramp starts at 0 V and takes 3.5 s to
        7 V at DELAY TIME 10 (same legend). */
    inline constexpr double manualStart = -1.0 / 6.0;
    inline constexpr double manualRateAtTen = (7.0 / 3.5) / 6.0;

    /** The slider's voltage is divided by 15k over a 560 ohm posistor (R67,
        R65) onto a transistor pair: 5 V becomes 180 mV, a current ratio of
        about a thousand between the ends of the slider. Assumes the slider
        voltage runs from 0 to 5 V. */
    inline constexpr double delayRange = 1000.0;
}

/** The LFO at its two taps, both -1 to 1. The triangle leaves the
    oscillator at TP17 and goes straight to the PWM switch (R110, 82k, to
    IC18); the rounded wave is what the delay VCA (IC14) lets through to
    the pitch and the cutoff at TP18. */
struct LfoWave
{
    double triangle;
    double rounded;
};

/** The low frequency oscillator: one for the whole instrument. */
class Lfo
{
public:
    void reset() noexcept { phase = 0.0; }

    static double rateHz (double slider) noexcept
    {
        return lfo_circuit::slowestHz + (lfo_circuit::fastestHz - lfo_circuit::slowestHz) * slider / 10.0;
    }

    /** Moves on by `seconds`. */
    LfoWave advance (double seconds, double hz) noexcept
    {
        phase += seconds * hz;
        phase -= std::floor (phase);

        const double triangle = phase < 0.5 ? 4.0 * phase - 1.0 : 3.0 - 4.0 * phase;
        return { triangle, tanhFast (lfo_circuit::shaperDrive * triangle) / lfo_circuit::shaperTop };
    }

private:
    double phase = 0.0;
};

/** How far the LFO is let through: 0 during the delay, then a straight fade
    up to 1. */
class LfoDelay
{
public:
    /** Starts fully open, as the instrument is once its ramp has run out. */
    void reset() noexcept
    {
        ramp = 1.0;
        keyWentDown = false;
        buttonWasHeld = false;
    }

    /** A key went down while none was held (the TOTAL GATE line rising).
        With TRIG MODE at AUTO that starts the delay over. */
    void keyDown() noexcept { keyWentDown = true; }

    /** `manual` is TRIG MODE at MAN. There the keys do nothing: the LFO only
        sounds while the LFO TRIG button is held, and fades in from the
        moment it goes down. Whether a key also restarts that ramp cannot be
        told from the schematic; it is taken not to. */
    double advance (double seconds, double delaySlider, bool manual, bool buttonHeld) noexcept
    {
        const double speed = std::pow (lfo_circuit::delayRange, (10.0 - delaySlider) / 10.0);
        const bool key = keyWentDown;
        const bool pressed = buttonHeld && ! buttonWasHeld;
        keyWentDown = false;
        buttonWasHeld = manual && buttonHeld;

        if (manual)
        {
            if (! buttonHeld || pressed)
                ramp = lfo_circuit::manualStart;

            if (! buttonHeld)
                return 0.0;

            ramp += seconds * speed * lfo_circuit::manualRateAtTen;
        }
        else
        {
            if (key)
                ramp = lfo_circuit::autoStart;

            ramp += seconds * speed * lfo_circuit::autoRateAtTen;
        }

        ramp = std::min (ramp, 1.0);
        return std::max (ramp, 0.0);
    }

private:
    double ramp = 1.0;
    bool keyWentDown = false;
    bool buttonWasHeld = false;
};

} // namespace junomos
