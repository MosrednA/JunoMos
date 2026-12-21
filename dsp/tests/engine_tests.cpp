#include "junomos/decimator.h"
#include "junomos/engine.h"
#include "junomos/measure.h"
#include "junomos/panel_laws.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

using namespace junomos;

namespace
{
    /** Table 6 of the Service Notes: test program 84. A test program is in
        ROM, not on the panel; its FREQ 3 is where the panel has
        vcf_panel::referenceSlider. */
    Patch testPatch84()
    {
        Patch patch;
        patch.saw = false;
        patch.pulse = false;
        patch.vcfFreq = vcf_panel::referenceSlider;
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
        engine.noteOn (note, 1.0);
        render (engine, 2.0, sampleRate);
        return measure (render (engine, 0.5, sampleRate), sampleRate);
    }

    /** The same, on one chosen channel: keys are handed out in turn, so a few
        short notes first move the next one along. */
    Reading playOnChannel (const Patch& patch, int note, int channel)
    {
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);

        for (int i = 0; i < channel; ++i)
        {
            engine.noteOn (note, 1.0);
            render (engine, 0.01, 48000.0);
            engine.noteOff (note);
            render (engine, 0.05, 48000.0);
        }

        engine.noteOn (note, 1.0);
        REQUIRE (engine.channelOf (note) == channel);
        render (engine, 2.0, 48000.0);
        return measure (render (engine, 0.5, 48000.0), 48000.0);
    }

    double rms (const std::vector<double>& signal)
    {
        double squares = 0.0;

        for (double value : signal)
            squares += value * value;

        return std::sqrt (squares / static_cast<double> (signal.size()));
    }

    /** How much of one frequency is in the signal, over a whole number of
        its cycles. */
    double amplitude (const std::vector<double>& signal, double hz, double sampleRate)
    {
        double sine = 0.0, cosine = 0.0;

        for (size_t i = 0; i < signal.size(); ++i)
        {
            const double phase = 2.0 * pi * hz * static_cast<double> (i) / sampleRate;
            sine += signal[i] * std::sin (phase);
            cosine += signal[i] * std::cos (phase);
        }

        return 2.0 * std::hypot (sine, cosine) / static_cast<double> (signal.size());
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
    const double c4 = play (patch, 60).hz;

    // KYBD at 0: the key does not matter.
    CHECK (std::abs (play (patch, 84).hz / c4 - 1.0) < 0.002);

    // KYBD at 10: C4 stays where it is, C6 is two octaves up.
    patch.vcfKybd = 10.0;
    CHECK (std::abs (play (patch, 60).hz / c4 - 1.0) < 0.002);
    CHECK (std::abs (play (patch, 84).hz / c4 - 4.0) < 0.02);
}

TEST_CASE ("KYBD follows the sounding pitch: RANGE moves the filter with the oscillator", "[engine][calibration]")
{
    // Notes p. 14: one control voltage for the waveform and the VCF.
    Patch patch = testPatch84();
    const double eightFoot = play (patch, 60).hz;

    // KYBD at 0: RANGE does not reach the filter.
    patch.range = Range::sixteenFoot;
    CHECK (std::abs (play (patch, 60).hz / eightFoot - 1.0) < 0.002);

    patch.vcfKybd = 10.0;
    CHECK (std::abs (play (patch, 60).hz / eightFoot - 0.5) < 0.005);
    CHECK (std::abs (play (patch, 72).hz / eightFoot - 1.0) < 0.005);

    patch.range = Range::fourFoot;
    CHECK (std::abs (play (patch, 60).hz / eightFoot - 2.0) < 0.02);

    // Half way the filter goes half as far.
    patch.vcfKybd = 5.0;
    CHECK (std::abs (play (patch, 60).hz / eightFoot - std::sqrt (2.0)) < 0.01);
}

TEST_CASE ("items 8-1 and 8-2: every channel is trimmed to 248 Hz and the same swing", "[engine][calibration]")
{
    const Patch patch = testPatch84();
    std::array<Reading, 6> readings;

    for (int channel = 0; channel < 6; ++channel)
        readings[static_cast<size_t> (channel)] = playOnChannel (patch, 60, channel);

    // A technician with a counter and a scope: a few cents, a few per cent.
    for (const auto& reading : readings)
    {
        INFO (reading.hz << " Hz, " << reading.peakToPeak << " p-p");
        CHECK (std::abs (1200.0 * std::log2 (reading.hz / 248.0)) < 6.0);
        CHECK (std::abs (reading.peakToPeak / readings[0].peakToPeak - 1.0) < 0.06);
    }
}

TEST_CASE ("item 9-1: every channel gives a square with PWM at 0", "[engine][calibration]")
{
    Patch patch;
    patch.saw = false;
    patch.pulse = true;
    patch.sub = 0.0;
    patch.pwm = 0.0;
    patch.vcfFreq = 10.0;
    patch.vcfRes = patch.vcfEnv = patch.vcfKybd = 0.0;
    patch.sustain = 10.0;
    patch.release = 0.0;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);

    for (int channel = 0; channel < 6; ++channel)
    {
        engine.noteOn (69, 1.0);
        REQUIRE (engine.channelOf (69) == channel);
        render (engine, 0.3, 48000.0);
        const auto signal = render (engine, 0.1, 48000.0);
        engine.noteOff (69);
        render (engine, 0.1, 48000.0);

        // The second harmonic of a pulse is cos (pi x width) of its first:
        // none in a square. The recorded instrument reads 50.3 % on this
        // key; hold every channel within half a per cent of 50.
        const double second = amplitude (signal, 880.0, 48000.0) / amplitude (signal, 440.0, 48000.0);
        INFO ("channel " << channel + 1 << ", second harmonic " << second);
        CHECK (second < std::sin (pi * 0.005));
    }
}

TEST_CASE ("item 3: the bender at 10 moves the pitch a fifth each way", "[engine][calibration]")
{
    Patch patch;
    patch.vcfFreq = 5.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.sustain = 10.0;
    patch.bendDco = 10.0;

    auto bent = [&patch] (int note, double lever)
    {
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.setBend (lever);
        engine.noteOn (note, 1.0);
        render (engine, 1.0, 48000.0);
        return measure (render (engine, 0.5, 48000.0), 48000.0).hz;
    };

    // The notes: E5 with the lever left and D4 with it right both read as A4.
    CHECK (std::abs (1200.0 * std::log2 (bent (76, -1.0) / 440.0)) < 1.0);
    CHECK (std::abs (1200.0 * std::log2 (bent (62, 1.0) / 440.0)) < 1.0);
}

TEST_CASE ("item 8-7: LFO at 10 sweeps the cutoff from 40-50 Hz to 4-5 kHz", "[engine][calibration]")
{
    // Test program 87: the filter sings at FREQ 3.5, half a unit above
    // program 84, and the LFO moves it.
    Patch patch = testPatch84();
    patch.vcfFreq = vcf_panel::referenceSlider + 0.5;
    patch.vcfLfo = 10.0;
    patch.lfoRate = 1.7; // a turn in three seconds: two of them in what is read

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);
    engine.noteOn (60, 1.0);
    render (engine, 1.0, 48000.0);
    const auto signal = render (engine, 7.0, 48000.0);

    // Pitch from one upward zero crossing to the next.
    double lowest = 1.0e9, highest = 0.0, last = -1.0;

    for (size_t n = 1; n < signal.size(); ++n)
    {
        if (signal[n - 1] < 0.0 && signal[n] >= 0.0)
        {
            const double at = static_cast<double> (n) - signal[n] / (signal[n] - signal[n - 1]);

            if (last >= 0.0)
            {
                const double hz = 48000.0 / (at - last);
                lowest = std::min (lowest, hz);
                highest = std::max (highest, hz);
            }

            last = at;
        }
    }

    INFO (lowest << " Hz to " << highest << " Hz");
    CHECK (lowest > 35.0);
    CHECK (lowest < 55.0);
    CHECK (highest > 3600.0);
    CHECK (highest < 5500.0);
}

TEST_CASE ("item 8-9: ENV at 10 takes FREQ 0 to about 30 kHz", "[engine][calibration]")
{
    // Test program 93 has FREQ at 0, three units under program 84. The
    // panel does not go that low: its slider stops where the memory is
    // empty, a fifth of a unit higher, and the reading is higher with it.
    Patch patch = testPatch84();
    patch.vcfFreq = 0.0;
    patch.vcfEnv = 10.0;

    const double unitsAboveProgram = panel_laws::memoryEmptyAt - (vcf_panel::referenceSlider - vcf_panel::testProgramSlider);
    const double expected = 30000.0 * std::exp2 (unitsAboveProgram * vcf_panel::octavesPerUnit);

    // At 192 kHz the voices run at the host's rate and this passes.
    const double hz = play (patch, 60, 192000.0).hz;
    CHECK (hz > 0.9 * expected);
    CHECK (hz < 1.1 * expected);
}

TEST_CASE ("the envelope reaches the filter with its top flattened, either way up", "[engine]")
{
    // IC23 on panel board A: half an envelope opens the filter by
    // tanh (0.6) / tanh (1.2) of the depth, 0.64 and not a half.
    for (const auto polarity : { EnvelopePolarity::normal, EnvelopePolarity::inverted })
    {
        const bool normal = polarity == EnvelopePolarity::normal;

        const auto octavesAt = [&] (double sustain)
        {
            Patch patch = testPatch84();
            patch.vcaMode = VcaMode::gate;
            patch.vcfPolarity = polarity;
            patch.vcfFreq = vcf_panel::referenceSlider + (normal ? 0.0 : 2.0);
            patch.vcfEnv = 4.5;
            patch.sustain = sustain;
            return std::log2 (play (patch, 60).hz);
        };

        const double closed = octavesAt (0.0);
        const double whole = octavesAt (10.0) - closed;
        const double half = octavesAt (5.0) - closed;
        INFO ((normal ? "normal " : "inverted ") << whole << " " << half);
        CHECK ((normal ? whole : -whole) > 3.0);
        CHECK (std::abs (half / whole - 0.64) < 0.02);
    }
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
        engine.noteOn (60 + i, 1.0);
        CHECK (engine.channelOf (60 + i) == i);
    }

    engine.noteOn (70, 1.0);
    CHECK (engine.channelOf (60) == -1);
    CHECK (engine.channelOf (70) == 0);

    engine.noteOff (62);
    engine.noteOff (64);
    engine.noteOn (72, 1.0);
    CHECK (engine.channelOf (72) == 2);
    engine.noteOn (73, 1.0);
    CHECK (engine.channelOf (73) == 4);
}

TEST_CASE ("item 10: attack at 10 takes about three seconds", "[engine][calibration]")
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
    engine.noteOn (60, 1.0);
    const auto signal = render (engine, 4.5, 48000.0);

    const double full = peak (signal, 3.9, 4.3, 48000.0);
    CHECK (full > 0.04);

    // Open-filter ATTACK 10 take, normalized to the peak. The old
    // steeper rise also passed the 10 to 90 % timing check. The take's
    // clock starts at the first sound, a little after the key: the VCA
    // opens when the envelope has passed levels::vcaOpens.
    const auto first = std::find_if (signal.begin(), signal.end(), [full] (double s) { return std::abs (s) > 0.01 * full; });
    const double from = static_cast<double> (first - signal.begin()) / 48000.0;
    CHECK (from < 0.08);
    CHECK (std::abs (peak (signal, from + 0.99, from + 1.0, 48000.0) / full - 0.41) < 0.015);
    CHECK (std::abs (peak (signal, from + 1.61, from + 1.625, 48000.0) / full - 0.61) < 0.015);

    CHECK (peak (signal, 3.05, 3.15, 48000.0) / full < 0.985);
    CHECK (peak (signal, 3.25, 3.27, 48000.0) / full > 0.995);

    const auto reaches = [&signal, full] (double part)
    {
        for (double at = 0.0; at < 4.0; at += 0.01)
            if (peak (signal, at, at + 0.01, 48000.0) >= part * full)
                return at;

        return 4.0;
    };

    CHECK (std::abs (reaches (0.9) - reaches (0.1) - 2.546) < 0.04);
}

TEST_CASE ("it is silent before the first note and after the last has died away", "[engine]")
{
    Patch patch;
    patch.noise = 10.0;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) == 0.0);

    engine.noteOn (60, 1.0);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) > 0.01);

    // What is left then is the coupling capacitor before the level VCA
    // letting go of its charge, 100 dB down and falling.
    engine.noteOff (60);
    render (engine, 1.0, 48000.0);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) < 1.0e-5);
    render (engine, 20.0, 48000.0);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) == 0.0);
}

TEST_CASE ("a note falls silent as on the recorded instrument", "[engine]")
{
    // DECAY and RELEASE at 5 on the dry takes, in seconds from the top (or
    // from the key) down to -20 and -50 dB. A plain exponential would need
    // two and a half times as long for the second as for the first; the
    // instrument needs 1.8.
    const auto fallsTo = [] (bool release, double decibels)
    {
        Patch patch;
        patch.pulse = true;
        patch.saw = false;
        patch.vcfFreq = 10.0;
        patch.vcfRes = 0.0;
        patch.vcfEnv = 0.0;
        patch.attack = 0.0;
        patch.decay = 5.0;
        patch.release = 5.0;
        patch.sustain = release ? 10.0 : 0.0;
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.noteOn (69, 1.0);

        if (release)
        {
            render (engine, 0.5, 48000.0);
            engine.noteOff (69);
        }

        const auto sound = render (engine, 3.0, 48000.0);
        const double top = peak (sound, 0.0, 0.01, 48000.0);
        double at = 0.0;

        while (at < 2.9 && peak (sound, at, at + 0.005, 48000.0) > top * std::pow (10.0, decibels / 20.0))
            at += 0.005;

        return at;
    };

    CHECK (fallsTo (false, -20.0) == Catch::Approx (0.649).margin (0.02));
    CHECK (fallsTo (false, -50.0) == Catch::Approx (1.151).margin (0.03));
    CHECK (fallsTo (true, -20.0) == Catch::Approx (0.635).margin (0.02));
    CHECK (fallsTo (true, -50.0) == Catch::Approx (1.118).margin (0.03));
}

TEST_CASE ("the filters are served in turns, one channel after another", "[engine]")
{
    // Until a filter's first turn after the key, its envelope cannot be
    // heard: the note is the same with VCF ENV up and down. Where the two
    // part is the turn, 50 us later for every next channel.
    const auto partsAt = [] (int channel)
    {
        const auto note = [channel] (double env)
        {
            Patch patch;
            patch.saw = true;
            patch.vcfFreq = 4.0;
            patch.vcfRes = 0.0;
            patch.vcfEnv = env;
            patch.vcaMode = VcaMode::gate;
            patch.attack = 0.0;
            patch.decay = 0.0;
            patch.sustain = 10.0;
            patch.release = 0.0;

            Engine engine;
            engine.prepare (48000.0);
            engine.setPatch (patch);
            render (engine, 0.1, 48000.0);

            for (int i = 0; i < channel; ++i)
            {
                engine.noteOn (60, 1.0);
                render (engine, 0.02, 48000.0);
                engine.noteOff (60);
                render (engine, 0.3, 48000.0);
            }

            engine.noteOn (60, 1.0);
            return render (engine, 0.02, 48000.0);
        };

        const auto open = note (8.0);
        const auto shut = note (0.0);
        const double top = peak (open, 0.0, 0.02, 48000.0);
        size_t n = 0;

        while (n < open.size() && std::abs (open[n] - shut[n]) < 0.001 * top)
            ++n;

        return static_cast<double> (n) / 48000.0;
    };

    const double first = partsAt (0);
    CHECK (first > filter_turns::first);
    CHECK (first < filter_turns::first + 0.001);
    CHECK (std::abs (partsAt (5) - first - 5.0 * filter_turns::width) < 0.0001);
}

TEST_CASE ("the host's block size does not change the sound", "[engine]")
{
    Patch patch;
    patch.pulse = true;
    patch.sub = 6.0;
    patch.vcfRes = 8.0;
    patch.vcfFreq = 3.0;
    patch.vcfEnv = 8.0;
    patch.decay = 2.0;
    patch.dcoLfo = 3.0;
    patch.pwmMode = PwmMode::lfo;
    patch.pwm = 6.0;
    patch.hpf = 1;
    patch.chorusI = true;

    // A key goes down and another comes up in the middle of a block, as a
    // host delivers them: the block is cut there.
    auto run = [&patch] (int block)
    {
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.noteOn (48, 1.0);

        const int total = 24000;
        const std::array<int, 2> events { 5003, 14011 };
        std::vector<float> left (static_cast<size_t> (block)), right (static_cast<size_t> (block));
        std::vector<double> out;

        for (int position = 0; position < total;)
        {
            int count = std::min (block, total - position);

            for (int at : events)
            {
                if (at == position)
                {
                    if (at == events[0])
                        engine.noteOn (55, 1.0);
                    else
                        engine.noteOff (48);
                }
                else if (at > position)
                {
                    count = std::min (count, at - position);
                }
            }

            engine.process (left.data(), right.data(), count);

            for (int i = 0; i < count; ++i)
            {
                out.push_back (left[static_cast<size_t> (i)]);
                out.push_back (right[static_cast<size_t> (i)]);
            }

            position += count;
        }

        return out;
    };

    const auto reference = run (8);
    CHECK (rms (reference) > 0.005);

    for (int block : { 1, 7, 63, 512 })
    {
        const auto other = run (block);
        REQUIRE (other.size() == reference.size());

        double difference = 0.0;

        for (size_t n = 0; n < other.size(); ++n)
            difference = std::max (difference, std::abs (other[n] - reference[n]));

        INFO ("blocks of " << block);
        CHECK (difference == 0.0);
    }
}

TEST_CASE ("preparing again gives the same instrument as a new one", "[engine]")
{
    Patch patch;
    patch.saw = false;
    patch.sub = 10.0;
    patch.vcfFreq = 7.0;
    patch.vcfEnv = 0.0;
    patch.chorusII = true;

    Engine used;
    used.prepare (48000.0);
    used.setPatch (patch);
    used.noteOn (69, 1.0);
    render (used, 0.0025, 48000.0);
    used.prepare (48000.0);
    used.setPatch (patch);
    used.noteOn (69, 1.0);

    Engine fresh;
    fresh.prepare (48000.0);
    fresh.setPatch (patch);
    fresh.noteOn (69, 1.0);

    CHECK (render (used, 0.2, 48000.0) == render (fresh, 0.2, 48000.0));
}

TEST_CASE ("a note still sounds with FREQ and RES both at 10", "[engine]")
{
    // The filter then oscillates far above hearing, where Newton's method
    // needs its step control (see Vcf::process).
    Patch patch;
    patch.vcfFreq = 10.0;
    patch.vcfEnv = 0.0;
    patch.vcfKybd = 0.0;
    patch.sustain = 10.0;

    auto level = [&patch] (double res)
    {
        patch.vcfRes = res;
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.noteOn (69, 1.0);
        render (engine, 0.5, 48000.0);
        return rms (render (engine, 0.5, 48000.0));
    };

    const double plain = level (0.0);
    const double singing = level (10.0);
    INFO (plain << " without resonance, " << singing << " with");
    CHECK (singing > 0.2 * plain);
    CHECK (singing < 2.0 * plain);
}

TEST_CASE ("a silent channel counts from its first key through the next attack", "[engine][dco]")
{
    // At 440 Hz, another 25 ms in silence means 11 full cycles. The
    // saw comes back in phase and the sub reverses. Read both on the
    // repeated note, well after its attack, over 22 sub periods.
    auto phases = [] (int extra, double release, int block, double initialSilence)
    {
        constexpr double rate = 48000.0;
        Patch patch;
        patch.assign = VoiceAssign::mono;
        patch.saw = true;
        patch.sub = 10.0;
        patch.vcfFreq = 10.0;
        patch.vcfRes = patch.vcfEnv = patch.vcfKybd = 0.0;
        patch.sustain = 10.0;
        patch.release = release;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        render (engine, initialSilence, rate, block);
        engine.noteOn (69, 1.0);
        render (engine, 0.1, rate, block);
        engine.noteOff (69);
        render (engine, (24000 + extra) / rate, rate, block);
        engine.noteOn (69, 1.0);
        render (engine, 0.1, rate, block);
        const auto signal = render (engine, 0.1, rate, block);
        auto phase = [&] (double hz)
        {
            double sine = 0.0, cosine = 0.0;
            for (size_t i = 0; i < signal.size(); ++i)
            {
                const double angle = 2.0 * pi * hz * static_cast<double> (i) / rate;
                sine += signal[i] * std::sin (angle);
                cosine += signal[i] * std::cos (angle);
            }
            REQUIRE (std::hypot (sine, cosine) > 1.0);
            return std::atan2 (-sine, cosine);
        };
        return std::array { phase (440.0), phase (220.0) };
    };

    const auto base = phases (0, 0.0, 64, 0.0);
    for (int extra : { 0, 32, 1200 })
    {
        const auto shifted = phases (extra, 1.5, 37, 0.016);
        for (size_t i = 0; i < base.size(); ++i)
        {
            const double expected = 2.0 * pi * (i == 0 ? 440.0 : 220.0) * extra / 48000.0;
            CHECK (std::abs (std::remainder (shifted[i] - base[i] - expected, 2.0 * pi)) < 0.001);
        }
    }
}

TEST_CASE ("a channel that has been idle wakes without a thump", "[engine]")
{
    Patch patch;
    patch.saw = false;
    patch.pulse = true;
    patch.pwm = 10.0;
    patch.vcfFreq = 5.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.vcfKybd = 0.0;
    patch.sustain = 10.0;
    patch.release = 0.0;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);

    for (int note = 60; note <= 65; ++note)
        engine.noteOn (note, 1.0);

    render (engine, 1.0, 48000.0);
    engine.allNotesOff();
    render (engine, 0.2, 48000.0);

    // Everything off, then a key: nothing but the filter's own noise.
    patch.pulse = false;
    engine.setPatch (patch);
    render (engine, 3.0, 48000.0);
    engine.noteOn (60, 1.0);
    CHECK (peak (render (engine, 0.1, 48000.0), 0.0, 0.1, 48000.0) < 1.0e-4);
}

TEST_CASE ("a MIDI note below the counter's reach plays an octave up, in tune", "[engine]")
{
    Patch patch;
    patch.vcfFreq = 4.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.vcfKybd = 0.0;
    patch.sustain = 10.0;

    // C0 is 16.35 Hz; the lowest the divider reaches is 29 Hz.
    CHECK (std::abs (1200.0 * std::log2 (play (patch, 12).hz / 32.703)) < 0.5);

    patch.range = Range::sixteenFoot;
    CHECK (std::abs (1200.0 * std::log2 (play (patch, 24).hz / 32.703)) < 0.5);
}

TEST_CASE ("PWM by the LFO does not wait for the delay or for LFO TRIG", "[engine]")
{
    // The PWM switch is fed from before the delay VCA (panel board A).
    Patch patch;
    patch.saw = false;
    patch.pulse = true;
    patch.pwm = 10.0;
    patch.pwmMode = PwmMode::lfo;
    patch.lfoRate = 4.4; // 2.5 Hz
    patch.dcoLfo = 10.0;
    patch.vcfFreq = 10.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.sustain = 10.0;

    // A pulse without its mean is loudest as a square and quieter the
    // narrower it gets: over one turn of the LFO the level has to move.
    // Each window holds eleven whole cycles of the note.
    auto levelSwing = [] (Engine& engine)
    {
        double low = 1.0e9, high = 0.0;

        for (int window = 0; window < 40; ++window)
        {
            const double level = rms (render (engine, 0.025, 48000.0));
            low = std::min (low, level);
            high = std::max (high, level);
        }

        return low / high;
    };

    for (const bool manual : { true, false })
    {
        patch.lfoTrigger = manual ? LfoTrigger::manual : LfoTrigger::automatic;
        patch.lfoDelay = 10.0;

        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.noteOn (69, 1.0);
        render (engine, 0.2, 48000.0);

        // The pitch does wait: DCO LFO is at 10 and the note stays put.
        CHECK (std::abs (1200.0 * std::log2 (measure (render (engine, 0.4, 48000.0), 48000.0).hz / 440.0)) < 1.0);
        CHECK (levelSwing (engine) < 0.7);
    }

    // With the switch at MAN the width is fixed.
    patch.pwmMode = PwmMode::manual;
    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);
    engine.noteOn (69, 1.0);
    render (engine, 0.6, 48000.0);
    CHECK (levelSwing (engine) > 0.98);
}

TEST_CASE ("GATE opens and closes the VCA through C9; ENV does not pass it", "[engine]")
{
    // A square of 4.2 kHz through an open filter: its height is the VCA's
    // gain, read as the largest sample of each half cycle.
    constexpr double sampleRate = 96000.0;
    constexpr int key = 96;
    constexpr int halfCycle = 12;

    Patch patch;
    patch.range = Range::fourFoot;
    patch.saw = false;
    patch.pulse = true;
    patch.pwm = 0.0;
    patch.vcfFreq = 10.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.vcfKybd = 0.0;
    patch.attack = 0.0;
    patch.decay = 0.0;
    patch.sustain = 10.0;
    patch.release = 0.0;

    struct Edges { double rise = 0.0; double fall = 0.0; };

    const auto edges = [&] (VcaMode mode)
    {
        patch.vcaMode = mode;

        Engine engine;
        engine.prepare (sampleRate);
        engine.setPatch (patch);
        render (engine, 0.05, sampleRate);
        engine.noteOn (key, 1.0);
        auto out = render (engine, 0.05, sampleRate);
        engine.noteOff (key);
        const auto tail = render (engine, 0.05, sampleRate);
        const size_t released = out.size();
        out.insert (out.end(), tail.begin(), tail.end());

        std::vector<double> height (out.size(), 0.0);

        for (size_t i = 0; i < out.size(); ++i)
            for (size_t j = i >= halfCycle ? i - halfCycle : 0; j <= i; ++j)
                height[i] = std::max (height[i], std::abs (out[j]));

        const double held = height[released - 1];
        REQUIRE (held > 0.01);

        const auto firstAbove = [&] (double part)
        {
            return static_cast<double> (std::find_if (height.begin(), height.end(), [&] (double h) { return h > part * held; }) - height.begin());
        };

        const auto firstBelow = [&] (double part)
        {
            return static_cast<double> (std::find_if (height.begin() + static_cast<std::ptrdiff_t> (released), height.end(), [&] (double h) { return h < part * held; }) - height.begin());
        };

        return Edges { (firstAbove (0.632) - firstAbove (0.1)) / sampleRate, (firstBelow (0.368) - firstBelow (0.9)) / sampleRate };
    };

    // CPU board: 0.22 uF charged through 5.6k and 12k side by side (0.84 ms),
    // emptied through the 12k alone (2.64 ms). From a tenth to 63 % and from
    // nine tenths to 37 % is 0.895 of a time constant.
    const Edges gate = edges (VcaMode::gate);
    CHECK (gate.rise > 0.895 * 0.84e-3 * 0.75);
    CHECK (gate.rise < 0.895 * 0.84e-3 * 1.25);
    CHECK (gate.fall > 0.895 * 2.64e-3 * 0.8);
    CHECK (gate.fall < 0.895 * 2.64e-3 * 1.2);

    // At ENV the envelope reaches the VCA as it is: ATTACK 0 is at half its
    // height in 0.4 ms on a recorded instrument, and RELEASE 0 is gone in
    // 2 ms.
    const Edges envelope = edges (VcaMode::envelope);
    CHECK (envelope.rise < 0.65e-3);
    CHECK (envelope.fall < 0.65e-3);
}

TEST_CASE ("all sound off is silence at once, also for notes that were dying away", "[engine]")
{
    Patch patch;
    patch.sustain = 10.0;
    patch.release = 10.0;
    patch.chorusI = true;

    Engine engine;
    engine.prepare (48000.0);
    engine.setPatch (patch);
    engine.noteOn (60, 1.0);
    engine.noteOn (64, 1.0);
    render (engine, 0.3, 48000.0, 37);
    engine.noteOff (64);
    render (engine, 0.1, 48000.0, 37);
    CHECK (peak (render (engine, 0.1, 48000.0), 0.0, 0.1, 48000.0) > 0.01);

    engine.allSoundOff();
    CHECK (peak (render (engine, 0.5, 48000.0, 37), 0.0, 0.5, 48000.0) == 0.0);
    CHECK (engine.channelOf (60) == -1);

    engine.noteOn (67, 1.0);
    CHECK (peak (render (engine, 0.2, 48000.0), 0.0, 0.2, 48000.0) > 0.01);
}

TEST_CASE ("a released note is gone within the tail the instrument reports", "[engine]")
{
    CHECK (Engine::tailSeconds (10.0) == Catch::Approx (24.13).margin (0.01));

    for (const double release : { 0.0, 5.0, 7.0 })
    {
        Patch patch;
        patch.sustain = 10.0;
        patch.release = release;
        patch.chorusI = true;
        patch.drift = 10.0;

        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);

        for (int note : { 48, 55, 60, 64, 67, 72 })
            engine.noteOn (note, 1.0);

        render (engine, 0.3, 48000.0);
        engine.allNotesOff();
        render (engine, Engine::tailSeconds (release), 48000.0);

        // What is left, 90 dB down and far below hearing in pitch, is the
        // coupling capacitor of the output letting go of its charge.
        CHECK (peak (render (engine, 0.1, 48000.0), 0.0, 0.1, 48000.0) < 5.0e-5);
    }
}

TEST_CASE ("the mixer loads the sub when the pulse and saw are in", "[engine][mixer]")
{
    // Measure the sub fundamental in the dry Mixdown takes' setup. This
    // avoids counting the much louder 440 Hz line as part of the sub.
    auto fundamental = [] (bool mixed)
    {
        Patch patch;
        patch.pulse = patch.saw = mixed;
        patch.sub = 5.0;
        patch.vcfFreq = 10.0;
        patch.vcfRes = patch.vcfEnv = patch.vcfKybd = 0.0;
        patch.vcaMode = VcaMode::gate;
        Engine engine;
        engine.prepare (48000.0);
        engine.setPatch (patch);
        engine.noteOn (69, 1.0);
        render (engine, 0.5, 48000.0);
        return amplitude (render (engine, 0.5, 48000.0), 220.0, 48000.0);
    };

    // Recorded drop 3.6 dB, formerly only 1.2 dB in the model.
    const double drop = 20.0 * std::log10 (fundamental (false) / fundamental (true));
    CHECK (drop > 1.6);
    CHECK (drop < 4.0);
}

TEST_CASE ("the loudest chord of the panel stays under full scale at LEVEL 7", "[engine]")
{
    // Six low notes, sawtooth, square and sub oscillator, the filter open,
    // chorus I: found in review to peak 3.4 dB over with the scale as it was.
    Patch patch;
    patch.pulse = true;
    patch.sub = 10.0;
    patch.vcfFreq = 10.0;
    patch.vcfRes = 0.0;
    patch.vcfEnv = 0.0;
    patch.vcfKybd = 0.0;
    patch.sustain = 10.0;
    patch.chorusI = true;

    for (const double sampleRate : { 44100.0, 48000.0, 96000.0 })
    {
        Engine engine;
        engine.prepare (sampleRate);
        engine.setPatch (patch);

        for (int note : { 36, 43, 48, 52, 55, 60 })
            engine.noteOn (note, 1.0);

        std::vector<float> left (512), right (512);
        float loudest = 0.0f;

        for (int block = 0; block < static_cast<int> (2.0 * sampleRate / 512.0); ++block)
        {
            engine.process (left.data(), right.data(), 512);

            for (size_t i = 0; i < left.size(); ++i)
                loudest = std::max ({ loudest, std::abs (left[i]), std::abs (right[i]) });
        }

        CHECK (loudest < 1.0f);
        CHECK (loudest > 0.9f);
    }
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
        engine.noteOn (note, 1.0);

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
