#include "junomos/arpeggio.h"
#include "junomos/engine.h"
#include "junomos/measure.h"

#include <catch2/catch_test_macros.hpp>

#include <array>
#include <cmath>
#include <vector>

using namespace junomos;

namespace
{
    Arpeggiator::Keys keys (std::initializer_list<int> notes)
    {
        Arpeggiator::Keys set;

        for (const int note : notes)
            set.set (static_cast<size_t> (note));

        return set;
    }

    /** The notes an arpeggio starts, in order. */
    std::vector<int> sequence (const Arpeggiator::Keys& held, ArpMode mode, int range, int count)
    {
        Arpeggiator arpeggiator;
        std::vector<int> started;

        while (static_cast<int> (started.size()) < count)
            if (const auto step = arpeggiator.advance (0.001, 10.0, 0.5, held, mode, range); step.start >= 0)
                started.push_back (step.start);

        return started;
    }

    std::vector<double> render (Engine& engine, double seconds)
    {
        std::vector<float> left (64), right (64);
        std::vector<double> out;
        const int total = static_cast<int> (seconds * 48000.0);

        for (int start = 0; start < total; start += 64)
        {
            const int count = std::min (64, total - start);
            engine.process (left.data(), right.data(), count);
            out.insert (out.end(), left.begin(), left.begin() + count);
        }

        return out;
    }

    double loudest (const std::vector<double>& signal)
    {
        double peak = 0.0;

        for (const double value : signal)
            peak = std::max (peak, std::abs (value));

        return peak;
    }

    /** A plain sawtooth that starts and stops at once, so a pitch can be
        read from a short stretch. */
    Patch organPatch()
    {
        Patch patch;
        patch.vcfFreq = 8.0;
        patch.vcfRes = 0.0;
        patch.vcfEnv = 0.0;
        patch.sustain = 10.0;
        patch.release = 0.0;
        return patch;
    }

    int noteOf (double hz)
    {
        return static_cast<int> (std::lround (69.0 + 12.0 * std::log2 (hz / 440.0)));
    }
}

TEST_CASE ("the arpeggio's RATE runs from 1.5 to 50 Hz", "[arpeggio]")
{
    CHECK (std::abs (Arpeggiator::rateHz (0.0) - 1.5) < 1.0e-9);
    CHECK (std::abs (Arpeggiator::rateHz (10.0) - 50.0) < 1.0e-9);
    CHECK (Arpeggiator::rateHz (5.0) > Arpeggiator::rateHz (4.0));
}

TEST_CASE ("the three modes play the held keys in their order", "[arpeggio]")
{
    const auto chord = keys ({ 64, 60, 67 });

    CHECK (sequence (chord, ArpMode::up, 1, 7) == std::vector<int> { 60, 64, 67, 60, 64, 67, 60 });
    CHECK (sequence (chord, ArpMode::down, 1, 7) == std::vector<int> { 67, 64, 60, 67, 64, 60, 67 });

    // Up and down: the ends are played once per turn.
    CHECK (sequence (chord, ArpMode::upAndDown, 1, 9) == std::vector<int> { 60, 64, 67, 64, 60, 64, 67, 64, 60 });

    // One key simply repeats.
    CHECK (sequence (keys ({ 60 }), ArpMode::upAndDown, 1, 3) == std::vector<int> { 60, 60, 60 });
}

TEST_CASE ("RANDOM plays every note, never the same one twice in a row", "[arpeggio]")
{
    // Three keys over two octaves: six notes.
    const auto played = sequence (keys ({ 60, 64, 67 }), ArpMode::random, 2, 1200);
    std::array<int, 128> times {};

    for (size_t i = 0; i < played.size(); ++i)
    {
        ++times[static_cast<size_t> (played[i])];
        CHECK ((i == 0 || played[i] != played[i - 1]));
    }

    // About 200 each; five standard deviations is 65.
    for (const int note : { 60, 64, 67, 72, 76, 79 })
        CHECK (std::abs (times[static_cast<size_t> (note)] - 200) < 65);

    // The same keys give the same notes after a new start: a bounce repeats.
    CHECK (sequence (keys ({ 60, 64, 67 }), ArpMode::random, 2, 1200) == played);

    // One key has no other to go to.
    CHECK (sequence (keys ({ 60 }), ArpMode::random, 1, 3) == std::vector<int> { 60, 60, 60 });
}

TEST_CASE ("RANGE adds the same keys one and two octaves up", "[arpeggio]")
{
    const auto chord = keys ({ 60, 67 });

    CHECK (sequence (chord, ArpMode::up, 2, 5) == std::vector<int> { 60, 67, 72, 79, 60 });
    CHECK (sequence (chord, ArpMode::up, 3, 7) == std::vector<int> { 60, 67, 72, 79, 84, 91, 60 });
    CHECK (sequence (chord, ArpMode::down, 2, 5) == std::vector<int> { 79, 72, 67, 60, 79 });
    CHECK (sequence (chord, ArpMode::upAndDown, 2, 7) == std::vector<int> { 60, 67, 72, 79, 72, 67, 60 });

    // The top of the keyboard: an octave that does not exist is not played.
    CHECK (sequence (keys ({ 120 }), ArpMode::up, 3, 4) == std::vector<int> { 120, 120, 120, 120 });
}

TEST_CASE ("an arpeggio note lasts half a step and the first one starts at once", "[arpeggio]")
{
    Arpeggiator arpeggiator;
    const auto chord = keys ({ 60, 64 });

    // 10 steps a second, looked at every millisecond.
    auto step = arpeggiator.advance (0.001, 10.0, 0.5, chord, ArpMode::up, 1);
    CHECK (step.start == 60);

    int stoppedAt = -1, nextAt = -1;

    for (int ms = 1; ms <= 120 && nextAt < 0; ++ms)
    {
        step = arpeggiator.advance (0.001, 10.0, 0.5, chord, ArpMode::up, 1);

        if (step.stop == 60 && stoppedAt < 0)
            stoppedAt = ms;

        if (step.start == 64)
            nextAt = ms;
    }

    CHECK (std::abs (stoppedAt - 50) <= 1);
    CHECK (std::abs (nextAt - 100) <= 1);

    // With no key left the note ends and the next key starts from the first.
    arpeggiator.advance (0.001, 10.0, 0.5, chord, ArpMode::up, 1);
    CHECK (arpeggiator.advance (0.001, 10.0, 0.5, {}, ArpMode::up, 1).stop == 64);
    CHECK (arpeggiator.advance (0.001, 10.0, 0.5, chord, ArpMode::up, 1).start == 60);
}

TEST_CASE ("the arpeggio plays one key at a time through the instrument", "[arpeggio][engine]")
{
    Performance playing;
    playing.arpeggio = true;
    playing.arpRange = 2;
    playing.arpRate = 2.8; // four steps a second

    const double step = 1.0 / Arpeggiator::rateHz (playing.arpRate);
    CHECK (std::abs (step - 0.25) < 0.005);

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (organPatch());
    engine.setPerformance (playing);

    for (const int note : { 60, 64, 67 })
        engine.noteOn (note, 1.0);

    std::vector<int> heard;

    for (int n = 0; n < 7; ++n)
    {
        const auto sound = render (engine, step);

        // The middle of the sounding half, then silence in the other half.
        const std::vector<double> held (sound.begin() + 1200, sound.begin() + 5400);
        const std::vector<double> rest (sound.begin() + 8400, sound.begin() + 11400);
        heard.push_back (noteOf (measure (held, 48000.0).hz));
        CHECK (loudest (rest) < 1.0e-3);
    }

    CHECK (heard == std::vector<int> { 60, 64, 67, 72, 76, 79, 60 });

    // Keys up: it stops.
    engine.allNotesOff();
    render (engine, 0.1);
    CHECK (loudest (render (engine, 0.5)) < 1.0e-3);
}

TEST_CASE ("HOLD keeps notes after the keys are let go, button or pedal", "[hold][engine]")
{
    for (const bool pedal : { false, true })
    {
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (organPatch());

        Performance playing;
        playing.hold = ! pedal;
        engine.setPerformance (playing);
        engine.setHoldPedal (pedal);
        render (engine, 0.01);

        engine.noteOn (60, 1.0);
        engine.noteOn (67, 1.0);
        render (engine, 0.1);
        engine.noteOff (60);
        engine.noteOff (67);
        render (engine, 0.2);
        CHECK (loudest (render (engine, 0.2)) > 0.01);
        CHECK (engine.channelOf (60) >= 0);
        CHECK (engine.channelOf (67) >= 0);

        // A key that is still down stays when HOLD goes off; the rest go.
        engine.noteOn (72, 1.0);
        render (engine, 0.05);
        playing.hold = false;
        engine.setPerformance (playing);
        engine.setHoldPedal (false);
        render (engine, 0.2);
        CHECK (engine.channelOf (60) == -1);
        CHECK (engine.channelOf (67) == -1);
        CHECK (engine.channelOf (72) >= 0);

        engine.noteOff (72);
        render (engine, 0.2);
        CHECK (loudest (render (engine, 0.2)) < 1.0e-3);
    }
}

TEST_CASE ("a held arpeggio runs on, and a new chord replaces it", "[arpeggio][hold][engine]")
{
    Performance playing;
    playing.hold = true;
    playing.arpeggio = true;
    playing.arpRate = 2.8;
    const double step = 1.0 / Arpeggiator::rateHz (playing.arpRate);

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (organPatch());
    engine.setPerformance (playing);
    render (engine, 0.01);

    auto nextNote = [&]
    {
        const auto sound = render (engine, step);
        return noteOf (measure (std::vector<double> (sound.begin() + 1200, sound.begin() + 5400), 48000.0).hz);
    };

    engine.noteOn (60, 1.0);
    engine.noteOn (64, 1.0);
    CHECK (nextNote() == 60);
    engine.noteOff (60);
    engine.noteOff (64);
    CHECK (nextNote() == 64);
    CHECK (nextNote() == 60);

    // Played after all keys were up: these two are the arpeggio now, and it
    // starts from its first note.
    engine.noteOn (67, 1.0);
    engine.noteOn (72, 1.0);
    engine.noteOff (67);
    engine.noteOff (72);
    CHECK (nextNote() == 67);
    CHECK (nextNote() == 72);
    CHECK (nextNote() == 67);

    // ARPEGGIO off: what is kept sounds as a chord; HOLD off: silence.
    playing.arpeggio = false;
    engine.setPerformance (playing);
    render (engine, 0.05);
    CHECK (engine.channelOf (67) >= 0);
    CHECK (engine.channelOf (72) >= 0);

    playing.hold = false;
    engine.setPerformance (playing);
    render (engine, 0.2);
    CHECK (loudest (render (engine, 0.2)) < 1.0e-3);
}

TEST_CASE ("the arpeggio does not depend on the host's block size", "[arpeggio][engine]")
{
    auto play = [] (int block)
    {
        Performance playing;
        playing.arpeggio = true;
        playing.arpMode = ArpMode::upAndDown;
        playing.arpRange = 3;
        playing.arpRate = 8.0;

        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (organPatch());
        engine.setPerformance (playing);

        std::vector<float> left (static_cast<size_t> (block)), right (static_cast<size_t> (block)), out;
        int done = 0;

        for (const int note : { 48, 55, 63 })
            engine.noteOn (note, 1.0);

        while (done < 24000)
        {
            const int count = std::min (block, 24000 - done);
            engine.process (left.data(), right.data(), count);
            out.insert (out.end(), left.begin(), left.begin() + count);
            done += count;
        }

        return out;
    };

    const auto reference = play (512);
    CHECK (play (1) == reference);
    CHECK (play (37) == reference);
}

TEST_CASE ("on the song's clock a step starts on its line and lasts half of it", "[arpeggio][clock]")
{
    CHECK (Arpeggiator::stepBeats (ArpClock::sixteenth) == 0.25);
    CHECK (std::abs (3.0 * Arpeggiator::stepBeats (ArpClock::eighthTriplet) - 1.0) < 1.0e-12);

    Arpeggiator arpeggiator;
    const auto chord = keys ({ 60, 64, 67 });
    std::vector<double> starts, stops;
    std::vector<int> notes;

    // Sixteenths, looked at every thousandth of a beat, from before the start.
    for (int n = -200; n <= 1000; ++n)
    {
        const double beats = n * 0.001;
        const auto step = arpeggiator.follow (beats, 0.25, 0.5, chord, ArpMode::up, 1);

        if (step.start >= 0)
        {
            starts.push_back (beats);
            notes.push_back (step.start);
        }
        else if (step.stop >= 0)
        {
            stops.push_back (beats);
        }
    }

    // The keys are down in the sounding half of the step before 0, so that
    // step is played too; the last note ends after the song is looked at.
    REQUIRE (starts.size() == 6);
    REQUIRE (stops.size() == 5);
    CHECK (notes == std::vector<int> { 60, 64, 67, 60, 64, 67 });
    CHECK (std::abs (starts[0] + 0.2) < 1.0e-9);

    for (size_t n = 1; n < stops.size(); ++n)
    {
        CHECK (std::abs (starts[n] - 0.25 * static_cast<double> (n - 1)) < 1.0e-9);
        CHECK (std::abs (stops[n] - (0.25 * static_cast<double> (n - 1) + 0.125)) < 1.0e-9);
    }
}

TEST_CASE ("a key that is a little late still gets its step; later it waits for the line", "[arpeggio][clock]")
{
    const auto chord = keys ({ 60, 64 });

    Arpeggiator early;
    CHECK (early.follow (0.30, 0.25, 0.5, {}, ArpMode::up, 1).start == -1);
    CHECK (early.follow (0.31, 0.25, 0.5, chord, ArpMode::up, 1).start == 60);  // 0.06 into the step
    CHECK (early.follow (0.36, 0.25, 0.5, chord, ArpMode::up, 1).start == -1);
    CHECK (early.follow (0.43, 0.25, 0.5, chord, ArpMode::up, 1).stop == -1);  // half a step from its start
    CHECK (early.follow (0.44, 0.25, 0.5, chord, ArpMode::up, 1).stop == 60);
    CHECK (early.follow (0.50, 0.25, 0.5, chord, ArpMode::up, 1).start == 64);

    Arpeggiator late;
    CHECK (late.follow (0.40, 0.25, 0.5, chord, ArpMode::up, 1).start == -1);   // the second half
    CHECK (late.follow (0.49, 0.25, 0.5, chord, ArpMode::up, 1).start == -1);
    CHECK (late.follow (0.50, 0.25, 0.5, chord, ArpMode::up, 1).start == 60);

    // The song jumps back: the step it lands on is played again.
    CHECK (late.follow (0.01, 0.25, 0.5, chord, ArpMode::up, 1).start == 64);
}

TEST_CASE ("the arpeggio follows the song's tempo through the instrument", "[arpeggio][clock][engine]")
{
    // 120 beats a minute: an eighth is a quarter of a second.
    for (const bool running : { true, false })
    {
        Performance playing;
        playing.arpeggio = true;
        playing.arpClock = ArpClock::eighth;
        playing.arpRate = 10.0; // must not matter

        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (organPatch());
        engine.setPerformance (playing);

        for (const int note : { 60, 64, 67 })
            engine.noteOn (note, 1.0);

        std::vector<float> left (64), right (64);
        std::vector<double> sound;

        for (int start = 0; start < 48000; start += 64)
        {
            // A song that stands still stays at its place; the tempo is all
            // the arpeggio has then.
            engine.setSongClock ({ .running = running, .beats = running ? start / 24000.0 : 7.3, .beatsPerMinute = 120.0 });
            engine.process (left.data(), right.data(), 64);
            sound.insert (sound.end(), left.begin(), left.end());
        }

        std::vector<int> heard;

        for (int n = 0; n < 4; ++n)
        {
            const auto from = sound.begin() + n * 12000;
            heard.push_back (noteOf (measure (std::vector<double> (from + 1200, from + 5400), 48000.0).hz));
            CHECK (loudest (std::vector<double> (from + 8400, from + 11400)) < 1.0e-3);
        }

        CHECK (heard == std::vector<int> { 60, 64, 67, 60 });
    }
}

TEST_CASE ("the song's clock does not make the output depend on the block size", "[arpeggio][clock][engine]")
{
    // At 120 a sixteenth ends exactly on the edge of a piece; at 133 it never does.
    for (const double tempo : { 120.0, 133.0 })
    {
        auto play = [tempo] (int block)
        {
            Performance playing;
            playing.arpeggio = true;
            playing.arpMode = ArpMode::down;
            playing.arpRange = 2;
            playing.arpClock = ArpClock::sixteenth;

            Engine engine;
            engine.prepare (48000.0);
            engine.setPatch (organPatch());
            engine.setPerformance (playing);

            std::vector<float> left (static_cast<size_t> (block)), right (static_cast<size_t> (block)), out;
            int done = 0;

            for (const int note : { 48, 55, 63 })
                engine.noteOn (note, 1.0);

            while (done < 48000)
            {
                const int count = std::min (block, 48000 - done);
                engine.setSongClock ({ .running = true, .beats = 16.0 + done * tempo / (60.0 * 48000.0), .beatsPerMinute = tempo });
                engine.process (left.data(), right.data(), count);
                out.insert (out.end(), left.begin(), left.begin() + count);
                done += count;
            }

            return out;
        };

        const auto reference = play (512);
        CHECK (play (1) == reference);
        CHECK (play (37) == reference);
        CHECK (loudest (std::vector<double> (reference.begin(), reference.end())) > 0.01);
    }
}

TEST_CASE ("GATE sets how long an arpeggio note lasts", "[arpeggio][gate]")
{
    CHECK (Arpeggiator::gateLength (5.0) == 0.5);
    CHECK (Arpeggiator::gateLength (10.0) == 1.0);
    CHECK (Arpeggiator::gateLength (0.0) == 0.05);

    const auto chord = keys ({ 60, 64 });

    // On its own rate, 10 steps a second: when the first note ends, in ms.
    auto endOfFirst = [&] (double gate)
    {
        Arpeggiator arpeggiator;
        arpeggiator.advance (0.001, 10.0, gate, chord, ArpMode::up, 1);

        for (int ms = 1; ms <= 150; ++ms)
        {
            const auto step = arpeggiator.advance (0.001, 10.0, gate, chord, ArpMode::up, 1);

            if (step.stop == 60)
                return std::pair { ms, step.start };
        }

        return std::pair { -1, -1 };
    };

    CHECK (std::abs (endOfFirst (0.2).first - 20) <= 1);
    CHECK (endOfFirst (0.2).second == -1);
    CHECK (std::abs (endOfFirst (0.8).first - 80) <= 1);

    // The whole step: the note ends as the next one starts.
    CHECK (std::abs (endOfFirst (1.0).first - 100) <= 1);
    CHECK (endOfFirst (1.0).second == 64);

    // On the song's clock, sixteenths.
    Arpeggiator onClock;
    CHECK (onClock.follow (0.0, 0.25, 0.2, chord, ArpMode::up, 1).start == 60);
    CHECK (onClock.follow (0.04, 0.25, 0.2, chord, ArpMode::up, 1).stop == -1);
    CHECK (onClock.follow (0.051, 0.25, 0.2, chord, ArpMode::up, 1).stop == 60);

    const auto tied = onClock.follow (0.25, 0.25, 1.0, chord, ArpMode::up, 1);
    CHECK (tied.start == 64);
    CHECK (onClock.follow (0.49, 0.25, 1.0, chord, ArpMode::up, 1).stop == -1);

    const auto next = onClock.follow (0.50, 0.25, 1.0, chord, ArpMode::up, 1);
    CHECK (next.stop == 64);
    CHECK (next.start == 60);

    // A late key gets a note of the same length, here a fifth of a step.
    Arpeggiator late;
    CHECK (late.follow (0.35, 0.25, 0.2, chord, ArpMode::up, 1).start == 60); // 0.4 into the step
    CHECK (late.follow (0.39, 0.25, 0.2, chord, ArpMode::up, 1).stop == -1);
    CHECK (late.follow (0.401, 0.25, 0.2, chord, ArpMode::up, 1).stop == 60);

    // But never beyond its step.
    Arpeggiator longLate;
    CHECK (longLate.follow (0.35, 0.25, 0.9, chord, ArpMode::up, 1).start == 60);
    CHECK (longLate.follow (0.499, 0.25, 0.9, chord, ArpMode::up, 1).stop == -1);
    const auto after = longLate.follow (0.50, 0.25, 0.9, chord, ArpMode::up, 1);
    CHECK (after.stop == 60);
    CHECK (after.start == 64);
}

TEST_CASE ("GATE at 10 leaves no silence between arpeggio notes", "[arpeggio][gate][engine]")
{
    Performance playing;
    playing.arpeggio = true;
    playing.arpRate = 2.8; // four steps a second
    playing.arpGate = 10.0;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (organPatch());
    engine.setPerformance (playing);
    engine.noteOn (60, 1.0);
    engine.noteOn (67, 1.0);

    const double step = 1.0 / Arpeggiator::rateHz (playing.arpRate);
    std::vector<int> heard;

    for (int n = 0; n < 4; ++n)
    {
        // Both halves of the step sound, at the step's own pitch.
        const auto sound = render (engine, step);
        heard.push_back (noteOf (measure (std::vector<double> (sound.begin() + 1200, sound.begin() + 5400), 48000.0).hz));
        heard.push_back (noteOf (measure (std::vector<double> (sound.begin() + 6600, sound.begin() + 10800), 48000.0).hz));
    }

    CHECK (heard == std::vector<int> { 60, 60, 67, 67, 60, 60, 67, 67 });
}
