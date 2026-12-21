#pragma once

#include "junomos/math.h"
#include "junomos/patch.h"

#include <cmath>
#include <cstdint>

namespace junomos
{

/** LFO 2, an extra: the instrument has one LFO. Every number here is our own
    choice (docs/extras.md, "LFO 2"). One for all voices, like the first. It
    never stops and no key starts it over; on the song's clock a cycle starts
    on the line of its note value, with the wave at its highest there (SAW UP
    at its lowest). */
class Lfo2
{
public:
    void reset() noexcept
    {
        phase = 0.0;
        cycle = 0;
    }

    /** RATE with CLOCK at INT: 0.05 Hz at 0, 1 Hz at 5, 20 Hz at 10. */
    static double rateHz (double slider) noexcept { return 0.05 * std::pow (400.0, slider / 10.0); }

    /** The length of a cycle in quarter notes; 0 for LFO 2's own RATE. A bar
        counts four of them, whatever the song's time signature. */
    static double cycleBeats (Lfo2Clock clock) noexcept
    {
        switch (clock)
        {
            case Lfo2Clock::fourBars:       return 16.0;
            case Lfo2Clock::twoBars:        return 8.0;
            case Lfo2Clock::bar:            return 4.0;
            case Lfo2Clock::half:           return 2.0;
            case Lfo2Clock::quarterDotted:  return 1.5;
            case Lfo2Clock::quarter:        return 1.0;
            case Lfo2Clock::quarterTriplet: return 2.0 / 3.0;
            case Lfo2Clock::eighthDotted:   return 0.75;
            case Lfo2Clock::eighth:         return 0.5;
            case Lfo2Clock::eighthTriplet:  return 1.0 / 3.0;
            case Lfo2Clock::sixteenth:      return 0.25;
            case Lfo2Clock::thirtySecond:   return 0.125;
            case Lfo2Clock::internal:       break;
        }

        return 0.0;
    }

    /** Moves on by `seconds` at its own speed. */
    void advance (double seconds, double hz) noexcept
    {
        phase += seconds * hz;
        const double whole = std::floor (phase);
        phase -= whole;
        cycle += static_cast<std::int64_t> (whole);
    }

    /** Goes to where the song is, with a cycle every `length` beats. */
    void follow (double beats, double length) noexcept
    {
        // A hair past the line counts as on it, as in the arpeggio.
        const double position = beats / length + 1.0e-9;
        const double line = std::floor (position);
        phase = position - line;
        cycle = static_cast<std::int64_t> (line);
    }

    /** The wave where the LFO is now, -1 to 1. */
    double value (Lfo2Wave wave) const noexcept
    {
        switch (wave)
        {
            case Lfo2Wave::sine:    return std::cos (2.0 * pi * phase);
            case Lfo2Wave::sawUp:   return 2.0 * phase - 1.0;
            case Lfo2Wave::sawDown: return 1.0 - 2.0 * phase;
            case Lfo2Wave::square:  return phase < 0.5 ? 1.0 : -1.0;
            case Lfo2Wave::random:  break;
        }

        // A new value every cycle. It hangs on the cycle's number, so a song
        // sounds the same each time it is played or bounced.
        Random draw (static_cast<std::uint32_t> (cycle) * 0x9E3779B9u + 0x2545F491u);
        draw.next();
        draw.next();
        return draw.bipolar();
    }

private:
    double phase = 0.0;
    std::int64_t cycle = 0;
};

} // namespace junomos
