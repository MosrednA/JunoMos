#include "junomos/engine.h"
#include "junomos/lfo2.h"
#include "junomos/measure.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <cmath>
#include <vector>

using namespace junomos;

// LFO 2, an extra: its waves, its two clocks and what it moves.

namespace
{
    constexpr double rate = 48000.0;

    struct Stereo
    {
        std::vector<double> left, right;
    };

    /** One held key, `skip` seconds after it went down. */
    Stereo play (const Patch& patch, double skip, double seconds, int note = 57)
    {
        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (note, 1.0);

        std::vector<float> left (48), right (48);
        Stereo out;
        const int blocks = static_cast<int> (std::lround ((skip + seconds) * 1000.0));

        for (int block = 0; block < blocks; ++block)
        {
            engine.process (left.data(), right.data(), 48);

            if (block >= std::lround (skip * 1000.0))
            {
                out.left.insert (out.left.end(), left.begin(), left.end());
                out.right.insert (out.right.end(), right.begin(), right.end());
            }
        }

        return out;
    }

    /** The level of every 10 ms. */
    std::vector<double> loudness (const std::vector<double>& signal)
    {
        std::vector<double> out;

        for (size_t start = 0; start + 480 <= signal.size(); start += 480)
        {
            double sum = 0.0;

            for (size_t i = start; i < start + 480; ++i)
                sum += signal[i] * signal[i];

            out.push_back (std::sqrt (sum / 480.0));
        }

        return out;
    }

    double lowest (const std::vector<double>& values) { return *std::min_element (values.begin(), values.end()); }
    double highest (const std::vector<double>& values) { return *std::max_element (values.begin(), values.end()); }

    /** A held square, near a sine. */
    Patch held()
    {
        Patch patch;
        patch.saw = false;
        patch.pulse = true;
        patch.vcfFreq = 4.0;
        patch.vcfRes = 0.0;
        patch.vcfEnv = 0.0;
        patch.vcfKybd = 0.0;
        patch.sustain = 10.0;
        patch.lfo2Rate = 5.0; // a cycle a second
        return patch;
    }

    Patch moving (Lfo2Target target, double depth, Lfo2Wave wave = Lfo2Wave::sine)
    {
        Patch patch = held();
        patch.lfo2Target = target;
        patch.lfo2Depth = depth;
        patch.lfo2Wave = wave;
        return patch;
    }
}

TEST_CASE ("LFO 2's RATE and waves", "[lfo2]")
{
    CHECK (Lfo2::rateHz (0.0) == Catch::Approx (0.05));
    CHECK (Lfo2::rateHz (5.0) == Catch::Approx (1.0));
    CHECK (Lfo2::rateHz (10.0) == Catch::Approx (20.0));

    Lfo2 lfo;
    CHECK (lfo.value (Lfo2Wave::sine) == Catch::Approx (1.0));
    CHECK (lfo.value (Lfo2Wave::sawUp) == Catch::Approx (-1.0));
    CHECK (lfo.value (Lfo2Wave::sawDown) == Catch::Approx (1.0));
    CHECK (lfo.value (Lfo2Wave::square) == 1.0);

    lfo.advance (0.75, 1.0);
    CHECK (std::abs (lfo.value (Lfo2Wave::sine)) < 1.0e-9);
    CHECK (lfo.value (Lfo2Wave::sawUp) == Catch::Approx (0.5));
    CHECK (lfo.value (Lfo2Wave::sawDown) == Catch::Approx (-0.5));
    CHECK (lfo.value (Lfo2Wave::square) == -1.0);
}

TEST_CASE ("LFO 2's RANDOM holds a value for a cycle and fills the range", "[lfo2]")
{
    Lfo2 lfo;
    double sum = 0.0, squares = 0.0, together = 0.0, before = 0.0;
    constexpr int cycles = 4000;

    for (int i = 0; i < cycles; ++i)
    {
        lfo.follow (i, 1.0);
        const double value = lfo.value (Lfo2Wave::random);
        lfo.follow (i + 0.9, 1.0);
        CHECK (lfo.value (Lfo2Wave::random) == value);

        sum += value;
        squares += value * value;
        together += value * before;
        before = value;
    }

    // Uniform from -1 to 1: mean 0, mean square a third, and no value
    // follows from the one before.
    CHECK (std::abs (sum / cycles) < 0.05);
    CHECK (std::abs (squares / cycles - 1.0 / 3.0) < 0.03);
    CHECK (std::abs (together / cycles) < 0.03);
}

TEST_CASE ("LFO 2 on the song's clock starts a cycle on the line", "[lfo2][clock]")
{
    Lfo2 lfo;
    const double third = Lfo2::cycleBeats (Lfo2Clock::eighthTriplet);

    for (int line = 0; line < 300; ++line)
    {
        lfo.follow (line * third, third);
        CHECK (lfo.value (Lfo2Wave::sawUp) == Catch::Approx (-1.0).margin (1.0e-6));
    }

    // Before the start of the song, as in a count-in.
    lfo.follow (-0.25, 1.0);
    CHECK (lfo.value (Lfo2Wave::sawUp) == Catch::Approx (0.5).margin (1.0e-6));

    CHECK (Lfo2::cycleBeats (Lfo2Clock::bar) == 4.0);
    CHECK (Lfo2::cycleBeats (Lfo2Clock::internal) == 0.0);
}

TEST_CASE ("LFO 2 on the volume goes from the panel's level to silence", "[lfo2]")
{
    const double still = highest (loudness (play (held(), 0.5, 1.0).left));
    const auto moved = loudness (play (moving (Lfo2Target::volume, 10.0), 0.5, 1.0).left);
    CHECK (highest (moved) == Catch::Approx (still).epsilon (0.02));
    CHECK (lowest (moved) < 0.01 * still);

    const auto half = loudness (play (moving (Lfo2Target::volume, 5.0), 0.5, 1.0).left);
    // 10 ms is 2.2 waves of the note, so the readings ripple by a few percent.
    CHECK (lowest (half) == Catch::Approx (0.5 * still).epsilon (0.07));
}

TEST_CASE ("LFO 2 on PAN moves the sound across at the same power", "[lfo2]")
{
    const auto still = loudness (play (held(), 0.5, 1.0).left);
    const auto moved = play (moving (Lfo2Target::pan, 10.0), 0.5, 1.0);
    const auto left = loudness (moved.left), right = loudness (moved.right);

    CHECK (lowest (left) < 0.1 * highest (left));
    CHECK (lowest (right) < 0.1 * highest (right));

    for (size_t i = 0; i < left.size(); ++i)
        CHECK (std::hypot (left[i], right[i]) == Catch::Approx (std::sqrt (2.0) * still[i]).epsilon (0.03));
}

TEST_CASE ("LFO 2 on the pitch: an octave each way at 10, a quarter of that at 5", "[lfo2]")
{
    // SQUARE stands at its top in the first half of a cycle, at its bottom
    // in the second.
    for (const auto& [depth, cents] : { std::pair { 10.0, 1200.0 }, std::pair { 5.0, 300.0 } })
    {
        const Patch patch = moving (Lfo2Target::pitch, depth, Lfo2Wave::square);
        const double up = measure (play (patch, 0.2, 0.25).left, rate).hz;
        const double down = measure (play (patch, 0.7, 0.25).left, rate).hz;
        CHECK (1200.0 * std::log2 (up / 220.0) == Catch::Approx (cents).margin (5.0));
        CHECK (1200.0 * std::log2 (down / 220.0) == Catch::Approx (-cents).margin (5.0));
    }
}

TEST_CASE ("LFO 2 moves the cutoff, the resonance and the pulse width", "[lfo2]")
{
    // A high key under a low cutoff: the level follows the cutoff.
    const auto cutoff = loudness (play (moving (Lfo2Target::cutoff, 5.0), 0.5, 1.0, 81).left);
    CHECK (highest (cutoff) > 10.0 * lowest (cutoff));

    // Alone, the filter whistles only while the resonance is pushed up.
    Patch whistle = moving (Lfo2Target::resonance, 10.0, Lfo2Wave::square);
    whistle.pulse = false;
    whistle.vcfFreq = 6.0;
    whistle.vcfRes = 6.0;
    whistle.vcaLevel = 10.0;
    whistle.lfo2Rate = 1.0;
    Patch quiet = whistle;
    quiet.lfo2Depth = 0.0;
    CHECK (highest (loudness (play (whistle, 1.0, 0.5).left)) > 100.0 * highest (loudness (play (quiet, 1.0, 0.5).left)));

    // From a square, which has no second harmonic, to a needle and back: the
    // fundamental of a pulse is as tall as sin (pi x width).
    Patch pulse = moving (Lfo2Target::pulseWidth, 10.0, Lfo2Wave::square);
    pulse.vcfFreq = 3.0;
    const double wide = highest (loudness (play (pulse, 0.2, 0.25).left));
    const double narrow = highest (loudness (play (pulse, 0.7, 0.25).left));
    CHECK (narrow < 0.35 * wide);
}

TEST_CASE ("LFO 2 on the first LFO's speed: two octaves each way at 10", "[lfo2]")
{
    // The first LFO sweeps the level through the cutoff; count its waves.
    const auto waves = [] (double from)
    {
        Patch patch = moving (Lfo2Target::lfoRate, 10.0, Lfo2Wave::square);
        patch.lfo2Rate = 2.0; // a cycle in 6 s
        patch.lfoRate = 5.0;  // 3.4 Hz
        patch.vcfLfo = 5.0;
        const auto level = loudness (play (patch, from, 2.4, 81).left);
        const double middle = std::sqrt (highest (level) * lowest (level));
        int rises = 0;

        for (size_t i = 1; i < level.size(); ++i)
            rises += level[i - 1] < middle && level[i] >= middle ? 1 : 0;

        return rises;
    };

    CHECK (std::abs (waves (0.3) - 33) <= 2); // 13.7 Hz
    CHECK (std::abs (waves (3.3) - 2) <= 1);  // 0.86 Hz
}

TEST_CASE ("a jump of LFO 2 on the volume does not click", "[lfo2]")
{
    // The steepest step from sample to sample stays near what the wave has
    // by itself.
    const auto steepest = [] (const std::vector<double>& signal)
    {
        double most = 0.0;

        for (size_t i = 1; i < signal.size(); ++i)
            most = std::max (most, std::abs (signal[i] - signal[i - 1]));

        return most;
    };

    const double still = steepest (play (held(), 0.5, 1.0).left);
    CHECK (steepest (play (moving (Lfo2Target::volume, 10.0, Lfo2Wave::square), 0.5, 1.0).left) < 1.3 * still);
    CHECK (steepest (play (moving (Lfo2Target::pan, 10.0, Lfo2Wave::square), 0.5, 1.0).left) < 1.3 * std::sqrt (2.0) * still);
}

TEST_CASE ("LFO 2 on the song's clock does not depend on the block size", "[lfo2][clock]")
{
    const auto playSong = [] (int block)
    {
        Patch patch = moving (Lfo2Target::cutoff, 6.0, Lfo2Wave::random);
        patch.lfo2Clock = Lfo2Clock::sixteenth;
        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (57, 1.0);

        std::vector<float> left (static_cast<size_t> (block)), right (static_cast<size_t> (block)), out;

        for (int done = 0; done < 48000;)
        {
            const int count = std::min (block, 48000 - done);
            engine.setSongClock ({ .running = true, .beats = 16.0 + done * 133.0 / (60.0 * rate), .beatsPerMinute = 133.0 });
            engine.process (left.data(), right.data(), count);
            out.insert (out.end(), left.begin(), left.begin() + count);
            done += count;
        }

        return out;
    };

    const auto reference = playSong (512);

    for (const int block : { 1, 37 })
    {
        const auto other = playSong (block);
        float apart = 0.0f;

        for (size_t i = 0; i < reference.size(); ++i)
            apart = std::max (apart, std::abs (reference[i] - other[i]));

        CHECK (apart < 1.0e-6f);
    }
}
