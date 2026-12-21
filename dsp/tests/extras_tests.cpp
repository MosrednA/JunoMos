#include "junomos/engine.h"
#include "junomos/measure.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace junomos;

// The extras: MONO, UNISON, LEGATO, PORTAMENTO, velocity and aftertouch.

namespace
{
    constexpr double rate = 48000.0;

    std::vector<double> render (Engine& engine, double seconds)
    {
        std::vector<float> left (64), right (64);
        std::vector<double> out;
        const int total = static_cast<int> (seconds * rate);

        for (int start = 0; start < total; start += 64)
        {
            const int count = std::min (64, total - start);
            engine.process (left.data(), right.data(), count);
            out.insert (out.end(), left.begin(), left.begin() + count);
        }

        return out;
    }

    double rms (const std::vector<double>& signal)
    {
        double sum = 0.0;

        for (const double sample : signal)
            sum += sample * sample;

        return std::sqrt (sum / static_cast<double> (signal.size()));
    }

    /** A square through a filter that follows the keys: near a sine, so the
        counter reads the pitch. */
    Patch tone()
    {
        Patch patch;
        patch.saw = false;
        patch.pulse = true;
        patch.vcfFreq = 3.0;
        patch.vcfRes = 0.0;
        patch.vcfEnv = 0.0;
        patch.vcfKybd = 10.0;
        patch.vcaLevel = 10.0;
        patch.sustain = 10.0;
        patch.release = 0.0;
        return patch;
    }

    double keyHz (int note) { return 440.0 * std::exp2 ((note - 69) / 12.0); }
}

TEST_CASE ("with the extras at rest, velocity and their other settings change nothing", "[extras]")
{
    Patch plain;
    plain.chorusI = true;

    Patch other = plain;
    other.legato = false;
    other.unisonDetune = 10.0;

    // ENV 2's sliders do nothing while it is off.
    other.filterAttack = 7.0;
    other.filterDecay = 1.0;
    other.filterSustain = 0.0;
    other.filterRelease = 9.0;

    // LFO 2 without depth.
    other.lfo2Target = Lfo2Target::volume;
    other.lfo2Wave = Lfo2Wave::random;
    other.lfo2Clock = Lfo2Clock::sixteenth;
    other.lfo2Rate = 9.0;

    Engine hard, soft;
    hard.prepare (rate);
    soft.prepare (rate);
    hard.setPatch (plain);
    soft.setPatch (other);

    for (const int note : { 48, 55, 64 })
    {
        hard.noteOn (note, 1.0);
        soft.noteOn (note, 0.2);
    }

    hard.setPressure (0.0);
    soft.setPressure (1.0);

    CHECK (render (hard, 1.0) == render (soft, 1.0));
}

TEST_CASE ("VOICES gives POLY up to twelve voices", "[extras][voices]")
{
    Performance playing;
    Engine engine;
    engine.prepare (rate);
    engine.setPatch (tone());

    const auto press = [&engine] (int count)
    {
        for (int i = 0; i < count; ++i)
            engine.noteOn (40 + i, 1.0);
    };

    // The instrument: the seventh key takes the first one's voice.
    press (7);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 6);
    CHECK (engine.channelOf (40) == -1);

    engine.allNotesOff();
    render (engine, 0.2);
    playing.voices = 12;
    engine.setPerformance (playing);
    press (13);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 12);
    CHECK (engine.channelOf (40) == -1);
    CHECK (engine.channelOf (52) >= 0);

    // Back to eight: the other four let go, and later keys stay under eight.
    playing.voices = 8;
    engine.setPerformance (playing);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 8);

    engine.noteOn (80, 1.0);
    CHECK (engine.channelOf (80) < 8);
    CHECK (engine.heldChannels() == 8);

    // UNISON is six voices whatever POLY has.
    Patch unison = tone();
    unison.assign = VoiceAssign::unison;
    engine.setPatch (unison);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 6);
}

TEST_CASE ("the voices beyond the sixth sound like the others", "[extras][voices]")
{
    Performance playing;
    playing.voices = 12;
    Engine engine;
    engine.prepare (rate);
    engine.setPatch (tone());
    engine.setPerformance (playing);
    render (engine, 0.1);

    double quietest = 1.0, loudest = 0.0;

    for (int channel = 0; channel < Engine::maxVoices; ++channel)
    {
        engine.noteOn (57, 1.0);
        CHECK (engine.channelOf (57) == channel);
        render (engine, 0.2);
        const auto held = render (engine, 0.3);
        CHECK (measure (held, rate).hz == Catch::Approx (220.0).epsilon (0.001));
        quietest = std::min (quietest, rms (held));
        loudest = std::max (loudest, rms (held));
        engine.noteOff (57);
        render (engine, 0.1);
    }

    CHECK (loudest / quietest < 1.1);
}

TEST_CASE ("MONO plays one voice and goes back to the key held before", "[extras]")
{
    Patch patch;
    patch.assign = VoiceAssign::mono;

    Engine engine;
    engine.prepare (rate);
    engine.setPatch (patch);
    render (engine, 0.01);

    engine.noteOn (60, 1.0);
    render (engine, 0.01);
    engine.noteOn (64, 1.0);
    render (engine, 0.01);

    CHECK (engine.heldChannels() == 1);
    CHECK (engine.channelOf (64) == 0);
    CHECK (engine.channelOf (60) == -1);

    engine.noteOff (64);
    render (engine, 0.01);
    CHECK (engine.channelOf (60) == 0);

    engine.noteOff (60);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 0);
}

TEST_CASE ("UNISON puts all six voices on the last key", "[extras]")
{
    Patch patch;
    patch.assign = VoiceAssign::unison;

    Engine engine;
    engine.prepare (rate);
    engine.setPatch (patch);
    render (engine, 0.01);

    engine.noteOn (60, 1.0);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 6);

    engine.noteOn (67, 1.0);
    render (engine, 0.01);
    CHECK (engine.heldChannels() == 6);
    CHECK (engine.channelOf (67) == 0);
}

TEST_CASE ("UNISON's DETUNE spreads the voices around the key", "[extras]")
{
    auto play = [] (double detune)
    {
        Patch patch = tone();
        patch.assign = VoiceAssign::unison;
        patch.unisonDetune = detune;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (57, 1.0);
        render (engine, 0.5);
        return render (engine, 2.0);
    };

    const auto together = play (0.0);
    const auto spread = play (10.0);
    CHECK (together != spread);

    // Six voices on one pitch stay at one level; spread, they beat.
    auto swing = [] (const std::vector<double>& signal)
    {
        double low = 1.0e9, high = 0.0;

        for (size_t start = 0; start + 2400 <= signal.size(); start += 2400)
        {
            const double level = rms ({ signal.begin() + static_cast<long> (start), signal.begin() + static_cast<long> (start + 2400) });
            low = std::min (low, level);
            high = std::max (high, level);
        }

        return high / low;
    };

    CHECK (swing (together) < 1.05);
    CHECK (swing (spread) > 1.3);
}

TEST_CASE ("LEGATO goes on with the envelope; without it every key starts it again", "[extras]")
{
    auto secondKey = [] (bool legato)
    {
        Patch patch;
        patch.assign = VoiceAssign::mono;
        patch.legato = legato;
        patch.attack = 0.0;
        patch.decay = 3.0;
        patch.sustain = 0.0;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (60, 1.0);
        render (engine, 0.5);
        engine.noteOn (64, 1.0);
        return rms (render (engine, 0.05));
    };

    CHECK (secondKey (true) < 1.0e-4);
    CHECK (secondKey (false) > 1.0e-3);
}

TEST_CASE ("PORTAMENTO glides to the new key; without it the pitch jumps", "[extras]")
{
    auto play = [] (double portamento)
    {
        Patch patch = tone();
        patch.assign = VoiceAssign::mono;
        patch.portamento = portamento;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (48, 1.0);
        render (engine, 1.0);
        engine.noteOn (60, 1.0);

        const double early = measure (render (engine, 0.08), rate).hz;
        render (engine, 1.5);
        const double late = measure (render (engine, 0.5), rate).hz;
        return std::pair { early, late };
    };

    const auto [glidingEarly, glidingLate] = play (7.0);
    CHECK (glidingEarly > keyHz (48) * 1.1);
    CHECK (glidingEarly < keyHz (60) * 0.9);
    CHECK (glidingLate == Catch::Approx (keyHz (60)).epsilon (0.002));

    const auto [jumpingEarly, jumpingLate] = play (0.0);
    CHECK (jumpingEarly == Catch::Approx (keyHz (60)).epsilon (0.01));
    CHECK (jumpingLate == Catch::Approx (keyHz (60)).epsilon (0.002));
}

TEST_CASE ("PORTAMENTO in POLY glides each channel from its own last key", "[extras]")
{
    Patch patch = tone();
    patch.portamento = 7.0;

    Engine engine;
    engine.prepare (rate);
    engine.setPatch (patch);

    // Six short notes on 48 give every channel that key last.
    for (int i = 0; i < Engine::voiceCount; ++i)
    {
        engine.noteOn (48, 1.0);
        render (engine, 0.3);
        engine.noteOff (48);
        render (engine, 0.05);
    }

    engine.noteOn (60, 1.0);
    const double early = measure (render (engine, 0.08), rate).hz;
    CHECK (early < keyHz (60) * 0.9);
}

TEST_CASE ("velocity sets the level with VCA velocity up", "[extras]")
{
    auto level = [] (double velocity)
    {
        Patch patch;
        patch.sustain = 10.0;
        patch.velocityVca = 10.0;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (60, velocity);
        render (engine, 0.5);
        return rms (render (engine, 0.5));
    };

    CHECK (level (0.5) / level (1.0) == Catch::Approx (0.5).epsilon (0.02));
}

TEST_CASE ("velocity sets the filter envelope's amount with VCF velocity up", "[extras]")
{
    auto level = [] (double envelope, double velocity)
    {
        Patch patch;
        patch.vcfFreq = 2.0;
        patch.vcfEnv = envelope;
        patch.sustain = 10.0;
        patch.velocityVcf = 10.0;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (48, velocity);
        render (engine, 0.5);
        return rms (render (engine, 0.5));
    };

    // Struck as softly as can be, the envelope does not move the cutoff.
    CHECK (level (8.0, 0.0) == Catch::Approx (level (0.0, 1.0)).epsilon (1.0e-6));
    CHECK (level (8.0, 1.0) > 2.0 * level (8.0, 0.0));
}

TEST_CASE ("aftertouch opens the cutoff", "[extras]")
{
    auto level = [] (double pressure)
    {
        Patch patch;
        patch.vcfFreq = 1.0;
        patch.vcfEnv = 0.0;
        patch.sustain = 10.0;
        patch.aftertouchVcf = 10.0;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.setPressure (pressure);
        engine.noteOn (48, 1.0);
        render (engine, 0.5);
        return rms (render (engine, 0.5));
    };

    CHECK (level (1.0) > 2.0 * level (0.0));
}

TEST_CASE ("changing how voices are assigned while keys are held", "[extras]")
{
    Engine engine;
    engine.prepare (rate);
    Patch patch;
    engine.setPatch (patch);

    for (const int note : { 60, 64, 67 })
        engine.noteOn (note, 1.0);

    render (engine, 0.05);
    CHECK (engine.heldChannels() == 3);

    patch.assign = VoiceAssign::mono;
    engine.setPatch (patch);
    render (engine, 0.05);
    CHECK (engine.heldChannels() == 1);

    patch.assign = VoiceAssign::unison;
    engine.setPatch (patch);
    render (engine, 0.05);
    CHECK (engine.heldChannels() == 6);

    patch.assign = VoiceAssign::poly;
    engine.setPatch (patch);
    render (engine, 0.05);
    CHECK (engine.heldChannels() == 3);

    engine.allNotesOff();
    render (engine, 0.05);
    CHECK (engine.heldChannels() == 0);
}

TEST_CASE ("the arpeggio plays through MONO one note at a time", "[extras]")
{
    Patch patch;
    patch.assign = VoiceAssign::mono;

    Performance performance;
    performance.arpeggio = true;
    performance.arpGate = 10.0;

    Engine engine;
    engine.prepare (rate);
    engine.setPatch (patch);
    engine.setPerformance (performance);

    for (const int note : { 60, 64, 67 })
        engine.noteOn (note, 1.0);

    bool sounded = false;

    for (int i = 0; i < 200; ++i)
    {
        render (engine, 0.01);
        CHECK (engine.heldChannels() <= 1);
        sounded = sounded || engine.heldChannels() == 1;
    }

    CHECK (sounded);
}

TEST_CASE ("a full chord in UNISON stays under full scale at LEVEL 7", "[extras]")
{
    Patch patch;
    patch.assign = VoiceAssign::unison;
    patch.unisonDetune = 0.0;
    patch.pulse = true;
    patch.sub = 10.0;
    patch.vcfFreq = 10.0;
    patch.vcfRes = 0.0;
    patch.sustain = 10.0;
    patch.vcaLevel = 7.0;
    patch.chorusI = true;

    Engine engine;
    engine.prepare (rate);
    engine.setPatch (patch);
    engine.noteOn (36, 1.0);

    double peak = 0.0;

    for (const double sample : render (engine, 2.0))
        peak = std::max (peak, std::abs (sample));

    CHECK (peak < 1.0);
}

TEST_CASE ("the modulation wheel gives a vibrato as deep as it is turned", "[extras]")
{
    auto swing = [] (double wheel)
    {
        Engine engine;
        engine.prepare (rate);
        engine.setPatch (tone());
        engine.setModWheel (wheel);
        engine.noteOn (57, 1.0);
        render (engine, 0.5);

        double low = 1.0e9, high = 0.0;

        for (int i = 0; i < 40; ++i)
        {
            const double hz = measure (render (engine, 0.02), rate).hz;
            low = std::min (low, hz);
            high = std::max (high, hz);
        }

        return high / low;
    };

    CHECK (swing (0.0) < 1.005);
    CHECK (swing (0.5) > 1.01);
    CHECK (swing (1.0) > 1.04);
    CHECK (swing (1.0) < 1.07);
}

TEST_CASE ("ENV 2 with ENV's settings sounds exactly as without it", "[extras]")
{
    Patch plain;
    plain.pulse = true;
    plain.pwm = 8.0;
    plain.pwmMode = PwmMode::envelope;
    plain.attack = 3.0;
    plain.decay = 6.0;
    plain.sustain = 3.0;
    plain.release = 4.0;

    Patch second = plain;
    second.filterEnvelope = true;
    second.filterAttack = plain.attack;
    second.filterDecay = plain.decay;
    second.filterSustain = plain.sustain;
    second.filterRelease = plain.release;

    Engine one, two;
    one.prepare (rate);
    two.prepare (rate);
    one.setPatch (plain);
    two.setPatch (second);

    for (Engine* engine : { &one, &two })
    {
        engine->noteOn (48, 1.0);
        engine->noteOn (60, 1.0);
    }

    CHECK (render (one, 1.0) == render (two, 1.0));

    one.noteOff (48);
    two.noteOff (48);
    CHECK (render (one, 1.0) == render (two, 1.0));
}

TEST_CASE ("ENV 2 sweeps the filter while ENV holds the level", "[extras]")
{
    // A low cutoff opened by the envelope: bright while it is high.
    Patch patch;
    patch.vcfFreq = 2.0;
    patch.vcfEnv = 8.0;
    patch.sustain = 10.0;

    Patch second = patch;
    second.filterEnvelope = true;
    second.filterDecay = 2.0;
    second.filterSustain = 0.0;

    auto late = [] (const Patch& p)
    {
        Engine engine;
        engine.prepare (rate);
        engine.setPatch (p);
        engine.noteOn (48, 1.0);
        render (engine, 1.0);
        return rms (render (engine, 0.5));
    };

    // With its own envelope decayed the filter has closed; the level, on
    // ENV at full sustain, is still there.
    const double shared = late (patch);
    const double own = late (second);
    INFO (shared << " " << own);
    CHECK (own < 0.6 * shared);
    CHECK (own > 0.0);
}

TEST_CASE ("DRIVE changes the level into the filter, and gives half of it back", "[extras]")
{
    auto level = [] (double drive)
    {
        Patch patch;
        patch.vcfFreq = 8.0;
        patch.vcfRes = 0.0;
        patch.vcfEnv = 0.0;
        patch.sustain = 10.0;
        patch.drive = drive;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);
        engine.noteOn (60, 1.0);
        render (engine, 0.3);
        return rms (render (engine, 0.5));
    };

    // An open filter follows the signal and hardly bends it, so what is
    // heard is the half of DRIVE's 12 dB that is not given back.
    const double rest = level (5.0);
    CHECK (20.0 * std::log10 (level (10.0) / rest) == Catch::Approx (6.0).margin (0.6));
    CHECK (20.0 * std::log10 (level (0.0) / rest) == Catch::Approx (-6.0).margin (0.6));
}

TEST_CASE ("DRIFT sets the voices apart, a little", "[extras]")
{
    auto chord = [] (double drift)
    {
        Patch patch;
        patch.vcfFreq = 4.0;
        patch.sustain = 10.0;
        patch.drift = drift;

        Engine engine;
        engine.prepare (rate);
        engine.setPatch (patch);

        for (const int note : { 48, 55, 60, 64, 67, 72 })
            engine.noteOn (note, 1.0);

        return render (engine, 2.0);
    };

    const auto still = chord (0.0);
    const auto drifting = chord (10.0);
    CHECK (still != drifting);

    // Heard, not noticed: the level within a decibel.
    CHECK (std::abs (20.0 * std::log10 (rms (drifting) / rms (still))) < 1.0);
}
