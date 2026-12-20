#pragma once

#include "junomos/patch.h"

#include <array>
#include <bitset>
#include <cmath>
#include <cstdint>
#include <limits>

namespace junomos
{

/** What is known of the arpeggio, and what is assumed. */
namespace arpeggio_spec
{
    /** RATE runs from 1.5 to 50 Hz (Service Notes p. 1, specifications), one
        step for every pulse of the clock (same page, the clock input). How
        the slider divides that range is not given: taken as even steps in
        pitch, an estimate. */
    inline constexpr double slowestHz = 1.5;
    inline constexpr double fastestHz = 50.0;

    /** How much of a step the key is held. The notes do not say; half, the
        clock's own high time, is an estimate. */
    inline constexpr double gate = 0.5;
}

/** Plays the held keys one after another. The order of the three modes and
    the octaves of RANGE are as the instrument is known to behave; the notes
    only name the switches (p. 14, table 1). In UP & DOWN the top and bottom
    notes are played once per turn, an assumption. */
class Arpeggiator
{
public:
    static constexpr int keyCount = 128;
    using Keys = std::bitset<keyCount>;

    /** At most one note ends and one begins in a stretch; -1 is none. */
    struct Step
    {
        int stop = -1;
        int start = -1;
    };

    static double rateHz (double slider) noexcept
    {
        return arpeggio_spec::slowestHz * std::pow (arpeggio_spec::fastestHz / arpeggio_spec::slowestHz, slider / 10.0);
    }

    /** The length of a step in quarter notes; 0 for the arpeggio's own RATE. */
    static double stepBeats (ArpClock clock) noexcept
    {
        switch (clock)
        {
            case ArpClock::quarter:       return 1.0;
            case ArpClock::eighth:        return 0.5;
            case ArpClock::eighthTriplet: return 1.0 / 3.0;
            case ArpClock::sixteenth:     return 0.25;
            case ArpClock::thirtySecond:  return 0.125;
            case ArpClock::internal:      break;
        }

        return 0.0;
    }

    /** Back to the first note, which then starts on the next advance. */
    void reset() noexcept
    {
        phase = 1.0;
        index = -1;
        sounding = -1;
        playedStep = noStep;
    }

    /** Ends the note that is sounding and starts over. Returns that note. */
    int stop() noexcept
    {
        const int was = sounding;
        reset();
        return was;
    }

    /** Moves on by `seconds`. `range` is 1 to 3 octaves. */
    Step advance (double seconds, double hz, const Keys& keys, ArpMode mode, int range) noexcept
    {
        Step step;

        if (keys.none())
        {
            step.stop = stop();
            return step;
        }

        phase += seconds * hz;

        if (phase >= 1.0)
        {
            phase -= std::floor (phase);
            step.stop = sounding;
            ++index;
            step.start = sounding = noteAt (keys, mode, range);
        }
        else if (sounding >= 0 && phase >= arpeggio_spec::gate)
        {
            step.stop = sounding;
            sounding = -1;
        }

        return step;
    }

    /** The same on the grid of a song: a note for every `stepLength` beats,
        starting on the step's line. `beats` is where the song is now. A key
        that comes down in the sounding half of a step still gets that step,
        so that a chord played a little late is not a whole step late; in
        the silent half it waits for the next line. Our own rule: the
        instrument's clock input simply waited for the next pulse. */
    Step follow (double beats, double stepLength, const Keys& keys, ArpMode mode, int range) noexcept
    {
        Step step;

        if (keys.none())
        {
            step.stop = stop();
            return step;
        }

        // A hair past the line counts as on it, so that rounding in the
        // song's position cannot move a step by one stretch.
        const double position = beats / stepLength + 1.0e-9;
        const double line = std::floor (position);
        const double within = position - line;
        const auto number = static_cast<std::int64_t> (line);

        if (number != playedStep && within < arpeggio_spec::gate)
        {
            playedStep = number;
            step.stop = sounding;
            ++index;
            step.start = sounding = noteAt (keys, mode, range);
        }
        else if (sounding >= 0 && (number != playedStep || within >= arpeggio_spec::gate))
        {
            step.stop = sounding;
            sounding = -1;
        }

        return step;
    }

private:
    static constexpr std::int64_t noStep = std::numeric_limits<std::int64_t>::min();

    int noteAt (const Keys& keys, ArpMode mode, int range) noexcept
    {
        std::array<int, keyCount> held {};
        int count = 0;

        for (int key = 0; key < keyCount; ++key)
            if (keys[static_cast<size_t> (key)])
                held[static_cast<size_t> (count++)] = key;

        // One turn upwards: every key, then every key an octave higher.
        const int length = count * (range < 1 ? 1 : (range > 3 ? 3 : range));
        int place = 0;

        if (mode == ArpMode::upAndDown)
        {
            const int turn = length > 1 ? 2 * length - 2 : 1;
            index %= turn;
            place = index < length ? index : turn - index;
        }
        else
        {
            index %= length;
            place = mode == ArpMode::up ? index : length - 1 - index;
        }

        int note = held[static_cast<size_t> (place % count)] + 12 * (place / count);

        // Above the last key there is nothing to play: stay in the top octave.
        while (note >= keyCount)
            note -= 12;

        return note;
    }

    double phase = 1.0;
    int index = -1;
    int sounding = -1;

    /** The step of the song that has had its note. */
    std::int64_t playedStep = noStep;
};

} // namespace junomos
