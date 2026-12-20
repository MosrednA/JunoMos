#include "junomos/decimator.h"
#include "junomos/engine.h"
#include "junomos/measure.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace junomos;

namespace
{
    /** Table 6 of the Service Notes: the panel as the test patches set it. */
    Patch testPatch84()
    {
        Patch patch;
        patch.saw = false;
        patch.pulse = false;
        patch.vcfFreq = 3.0;
        patch.vcfRes = 10.0;
        patch.vcfEnv = 0.0;
        patch.vcfKybd = 0.0;
        patch.vcaLevel = 10.0;
        patch.attack = 0.0;
        patch.decay = 0.0;
        patch.sustain = 10.0;
        patch.release = 0.0;
        return patch;
    }

    std::vector<double> render (Engine& engine, double seconds, double sampleRate, int block = 64)
    {
        std::vector<float> left (static_cast<size_t> (block)), right (static_cast<size_t> (block));
        std::vector<double> out;
        const int total = static_cast<int> (seconds * sampleRate);

        for (int start = 0; start < total; start += block)
        {
            const int count = std::min (block, total - start);
            engine.process (left.data(), right.data(), count);
            out.insert (out.end(), left.begin(), left.begin() + count);
        }

        return out;
    }

    /** Plays one key on a fresh instrument and reads the settled output. */
    Reading play (const Patch& patch, int note, double sampleRate = 48000.0)
    {
        Engine engine;
        engine.prepare (sampleRate);
        engine.setPatch (patch);
        engine.noteOn (note);
        render (engine, 2.0, sampleRate);
        return measure (render (engine, 0.5, sampleRate), sampleRate);
    }

    double peak (const std::vector<double>& signal, double fromSeconds, double toSeconds, double sampleRate)
    {
        double largest = 0.0;

        for (auto n = static_cast<size_t> (fromSeconds * sampleRate); n < static_cast<size_t> (toSeconds * sampleRate); ++n)
            largest = std::max (largest, std::abs (signal[n]));

        return largest;
    }
}

TEST_CASE ("items 8-2 to 8-4: 248 Hz on C4, 992 Hz on C6 with KYBD at 10", "[engine][calibration]")
{
    Patch patch = testPatch84();

    // Each channel's own trim stays within a few per cent of the set pitch.
    const double c4 = play (patch, 60).hz;
    CHECK (std::abs (c4 / 248.0 - 1.0) < 0.03);

    // KYBD at 0: the key does not matter.
    CHECK (std::abs (play (patch, 84).hz / c4 - 1.0) < 0.002);

    // KYBD at 10: C4 stays where it is, C6 is two octaves up.
    patch.vcfKybd = 10.0;
    CHECK (std::abs (play (patch, 60).hz / c4 - 1.0) < 0.002);
    CHECK (std::abs (play (patch, 84).hz / c4 - 4.0) < 0.02);
}

TEST_CASE ("item 8-9: ENV at 10 takes FREQ 0 to about 30 kHz", "[engine][calibration]")
{
    Patch patch = testPatch84();
    patch.vcfFreq = 0.0;
    patch.vcfEnv = 10.0;

    // At 192 kHz the voices run at the host's rate and 30 kHz passes.
    const double hz = play (patch, 60, 192000.0).hz;
    CHECK (hz > 27000.0);
    CHECK (hz < 33000.0);
}

TEST_CASE ("A4 plays 440 Hz in the 8' range", "[engine]")
{
    Patch patch;
    patch.vcfFreq = 4.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.vcfKybd = 0.0;
    patch.sustain = 10.0;

    CHECK (std::abs (play (patch, 69).hz - 440.0) < 0.05);

    patch.range = Range::sixteenFoot;
    CHECK (std::abs (play (patch, 69).hz - 220.0) < 0.05);

    patch.range = Range::fourFoot;
    patch.vcfFreq = 5.0;
    // 880 Hz falls between two divisors, so it is 0.4 cents out, as on the instrument.
    CHECK (std::abs (1200.0 * std::log2 (play (patch, 69).hz / 880.0)) < 0.5);
}

TEST_CASE ("channels are handed out in turn and the seventh key takes the first", "[engine]")
{
    Engine engine;
    engine.prepare (48000.0);

    for (int i = 0; i < 6; ++i)
    {
        engine.noteOn (60 + i);
        CHECK (engine.channelOf (60 + i) == i);
    }

    engine.noteOn (70);
    CHECK (engine.channelOf (60) == -1);
    CHECK (engine.channelOf (70) == 0);

    engine.noteOff (62);
    engine.noteOff (64);
    engine.noteOn (72);
    CHECK (engine.channelOf (72) == 2);
    engine.noteOn (73);
    CHECK (engine.channelOf (73) == 4);
}

TEST_CASE ("item 10: attack at 10 takes three seconds", "[engine][calibration]")
{
    Patch patch;
    patch.saw = false;
    patch.pulse = true;
    patch.vcfFreq = 10.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.attack = 10.0;
    patch.sustain = 10.0;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);
    engine.noteOn (60);
    const auto signal = render (engine, 4.0, 48000.0);

    const double full = peak (signal, 3.5, 3.9, 48000.0);
    CHECK (full > 0.05);

    // Bowed like a charging capacitor: well past half way at half time.
    const double half = peak (signal, 1.45, 1.55, 48000.0) / full;
    CHECK (half > 0.62);
    CHECK (half < 0.76);

    CHECK (peak (signal, 2.7, 2.8, 48000.0) / full < 0.985);
    CHECK (peak (signal, 3.1, 3.2, 48000.0) / full > 0.995);
}

TEST_CASE ("it is silent before the first note and after the last has died away", "[engine]")
{
    Patch patch;
    patch.noise = 10.0;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) == 0.0);

    engine.noteOn (60);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) > 0.01);

    engine.noteOff (60);
    render (engine, 1.0, 48000.0);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) == 0.0);
}

TEST_CASE ("the host's block size does not change the sound", "[engine]")
{
    Patch patch;
    patch.pulse = true;
    patch.sub = 6.0;
    patch.vcfRes = 7.0;

    auto run = [&patch] (int block)
    {
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.noteOn (48);
        engine.noteOn (55);
        return render (engine, 0.5, 48000.0, block);
    };

    const auto small = run (8);
    const auto large = run (512);
    REQUIRE (small.size() == large.size());

    double difference = 0.0;

    for (size_t n = 0; n < small.size(); ++n)
        difference = std::max (difference, std::abs (small[n] - large[n]));

    CHECK (difference == 0.0);
}

TEST_CASE ("six voices with everything up stay bounded", "[engine]")
{
    Patch patch;
    patch.pulse = true;
    patch.sub = 10.0;
    patch.noise = 10.0;
    patch.pwm = 10.0;
    patch.vcfFreq = 10.0;
    patch.vcfRes = 10.0;
    patch.vcfEnv = 10.0;
    patch.vcfKybd = 10.0;
    patch.vcaLevel = 10.0;
    patch.sustain = 10.0;

    Engine engine;
    engine.prepare (44100.0);
    engine.setPatch (patch);

    for (int note : { 36, 43, 48, 52, 55, 96 })
        engine.noteOn (note);

    for (double value : render (engine, 1.0, 44100.0))
    {
        REQUIRE (std::isfinite (value));
        REQUIRE (std::abs (value) < 8.0);
    }
}

TEST_CASE ("the decimator passes the audio band and stops what would fold back", "[decimator]")
{
    auto gainAt = [] (double hz, int factor)
    {
        Decimator decimator;
        decimator.prepare (factor);
        const double rate = 48000.0 * factor;
        std::vector<double> group (static_cast<size_t> (factor));
        double squares = 0.0;
        int counted = 0;

        for (int n = 0; n < 48000; ++n)
        {
            for (int k = 0; k < factor; ++k)
                group[static_cast<size_t> (k)] = std::sin (2.0 * pi * hz * (n * factor + k) / rate);

            const double out = decimator.process (group.data());

            if (n > 4000)
            {
                squares += out * out;
                ++counted;
            }
        }

        return 10.0 * std::log10 (2.0 * squares / counted + 1.0e-24);
    };

    for (int factor : { 2, 4 })
    {
        CHECK (std::abs (gainAt (1000.0, factor)) < 0.01);
        CHECK (std::abs (gainAt (18000.0, factor)) < 0.1);
        CHECK (gainAt (28000.0, factor) < -80.0);
        CHECK (gainAt (40000.0, factor) < -80.0);
    }
}
