#pragma once

#include "junomos/math.h"
#include "junomos/patch.h"

#include <algorithm>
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

    /** How much of a step the key is held is set by GATE, a slider of ours:
        the instrument has none and the notes do not give its gate. Half a
        step at 5, the clock's own high time; from a twentieth of a step at
        the bottom to the whole step at 10, where each note lasts until the
        next one starts. */
    inline constexpr double shortestGate = 0.05;

    /** On the song's clock, how far into a step a key may come down and
        still get that step. Our own rule. */
    inline constexpr double lateKeys = 0.5;
}

/** Plays the held keys one after another. The order of UP, UP & DOWN and
    DOWN and the octaves of RANGE are as the instrument is known to behave; the notes
    only name the switches (p. 14, table 1). In UP & DOWN the top and bottom
    notes are played once per turn, an assumption. RANDOM is ours. */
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

    /** The part of a step a note is held, for the GATE slider. */
    static double gateLength (double slider) noexcept
    {
        const double part = slider / 10.0;
        return part < arpeggio_spec::shortestGate ? arpeggio_spec::shortestGate : (part > 1.0 ? 1.0 : part);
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

    /** Moves on by `seconds`. `gate` is the part of a step a note is held,
        `range` is 1 to 3 octaves. */
    Step advance (double seconds, double hz, double gate, const Keys& keys, ArpMode mode, int range) noexcept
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
        else if (sounding >= 0 && phase >= gate)
        {
            step.stop = sounding;
            sounding = -1;
        }

        return step;
    }

    /** The same on the grid of a song: a note for every `stepLength` beats,
        starting on the step's line. `beats` is where the song is now. A key
        that comes down in the first half of a step still gets that step,
        so that a chord played a little late is not a whole step late; its
        note lasts as long as any other, but not beyond the step. In the
        second half the key waits for the next line. Our own rule: the
        instrument's clock input simply waited for the next pulse. */
    Step follow (double beats, double stepLength, double gate, const Keys& keys, ArpMode mode, int range) noexcept
    {
        Step step;

        if (keys.none())
        {
            step.stop = stop();
            return step;
        }

        // A hair past the line counts as on it, so that rounding in the
        // song's position cannot move a step by one stretch. The end of a
        // note is kept without that hair, for the same reason.
        constexpr double hair = 1.0e-9;
        const double position = beats / stepLength + hair;
        const double line = std::floor (position);
        const double within = position - line;
        const auto number = static_cast<std::int64_t> (line);

        if (number != playedStep && within < arpeggio_spec::lateKeys)
        {
            playedStep = number;
            step.stop = sounding;
            ++index;
            step.start = sounding = noteAt (keys, mode, range);
            soundingUntil = line + std::min (within - hair + gate, 1.0);
        }
        else if (sounding >= 0 && (number != playedStep || position >= soundingUntil))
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

        if (mode == ArpMode::random)
        {
            // `index` has moved on from the note before: leave that one out,
            // so that every step is heard as a new note.
            const int last = index - 1;
            const bool skip = length > 1 && last >= 0 && last < length;
            index = static_cast<int> (dice.next() % static_cast<std::uint32_t> (skip ? length - 1 : length));

            if (skip && index >= last)
                ++index;

            place = index;
        }
        else if (mode == ArpMode::upAndDown)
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

    Random dice { 0xD1CEu };

    double phase = 1.0;
    int index = -1;
    int sounding = -1;

    /** The step of the song that has had its note, and where in the song,
        counted in steps, that note ends. */
    std::int64_t playedStep = noStep;
    double soundingUntil = 0.0;
};

} // namespace junomos
