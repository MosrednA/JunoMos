#include "junomos/arpeggio.h"
#include "junomos/engine.h"
#include "junomos/measure.h"

#include <catch2/catch_test_macros.hpp>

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
            if (const auto step = arpeggiator.advance (0.001, 10.0, held, mode, range); step.start >= 0)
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
    auto step = arpeggiator.advance (0.001, 10.0, chord, ArpMode::up, 1);
    CHECK (step.start == 60);

    int stoppedAt = -1, nextAt = -1;

    for (int ms = 1; ms <= 120 && nextAt < 0; ++ms)
    {
        step = arpeggiator.advance (0.001, 10.0, chord, ArpMode::up, 1);

        if (step.stop == 60 && stoppedAt < 0)
            stoppedAt = ms;

        if (step.start == 64)
            nextAt = ms;
    }

    CHECK (std::abs (stoppedAt - 50) <= 1);
    CHECK (std::abs (nextAt - 100) <= 1);

    // With no key left the note ends and the next key starts from the first.
    arpeggiator.advance (0.001, 10.0, chord, ArpMode::up, 1);
    CHECK (arpeggiator.advance (0.001, 10.0, {}, ArpMode::up, 1).stop == 64);
    CHECK (arpeggiator.advance (0.001, 10.0, chord, ArpMode::up, 1).start == 60);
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
        engine.noteOn (note);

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

        engine.noteOn (60);
        engine.noteOn (67);
        render (engine, 0.1);
        engine.noteOff (60);
        engine.noteOff (67);
        render (engine, 0.2);
        CHECK (loudest (render (engine, 0.2)) > 0.01);
        CHECK (engine.channelOf (60) >= 0);
        CHECK (engine.channelOf (67) >= 0);

        // A key that is still down stays when HOLD goes off; the rest go.
        engine.noteOn (72);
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

    engine.noteOn (60);
    engine.noteOn (64);
    CHECK (nextNote() == 60);
    engine.noteOff (60);
    engine.noteOff (64);
    CHECK (nextNote() == 64);
    CHECK (nextNote() == 60);

    // Played after all keys were up: these two are the arpeggio now, and it
    // starts from its first note.
    engine.noteOn (67);
    engine.noteOn (72);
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
            engine.noteOn (note);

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
