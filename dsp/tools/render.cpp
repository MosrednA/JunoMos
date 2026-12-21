// Offline render: a patch and some notes to a 32-bit float WAV file.
//
//   junomos_render --out saw.wav --notes 48,55,60 --seconds 4 --hold 3
//                  --set freq=4 --set res=7 --sweep freq:0:10
//
// --set takes panel names (see `names` below) with slider values 0 to 10;
// switches take 0 or 1, range takes 16, 8 or 4, pwmmode 0 (LFO), 1 (manual)
// or 2 (envelope), hpf 0 to 3, chorus 0 (off), 1, 2 or 3 (both). --sweep moves one slider in a
// straight line over the whole file. --tempo <bpm> runs a song from the first
// sample, for the arpeggio to follow. --stagger <seconds> starts the notes one
// after another instead of together. --preset <number> starts from a factory
// preset, counted from 1; a --set after it changes that preset. --velocity
// <0 to 1> strikes every key that hard (1 if not given); --wheel <0 to 1>
// turns the modulation wheel; --bend <-1 to 1> holds the bender lever left
// or right. --score <file> replaces the chord with lines of
// <on seconds> <off seconds> <MIDI key>, including any lead-in silence.

#include "junomos/engine.h"
#include "junomos/presets.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace
{
    struct Sweep
    {
        std::string name;
        double from = 0.0;
        double to = 0.0;
    };

    struct KeyEvent
    {
        double time;
        int key;
        bool down;
    };

    struct Job
    {
        std::string out = "render.wav";
        double sampleRate = 48000.0;
        double seconds = 4.0;
        double hold = 3.0;
        double stagger = 0.0;

        /** Beats a minute of a running song; 0 for no song. */
        double tempo = 0.0;
        double velocity = 1.0;
        double wheel = 0.0;
        double bend = 0.0;
        std::vector<int> notes { 60 };
        std::vector<KeyEvent> events;
        junomos::Patch patch;
        junomos::Performance performance;
        std::vector<Sweep> sweeps;
    };

    const char* const names = "range pwm pwmmode pulse saw sub noise dcolfo hpf freq res polarity env vcflfo kybd "
                              "gate level a d s r lfo delay trig chorus benddco bendvcf; "
                              "the extras: assign (0 poly, 1 mono, 2 unison) legato porta detune velvca velvcf atvcf "
                              "env2 (0 off, 1 on) env2a env2d env2s env2r drive drift chdepth chnoise "
                              "lfo2depth lfo2rate lfo2to (0 cutoff, 1 resonance, 2 pitch, 3 pulse width, 4 volume, 5 pan, 6 LFO rate) "
                              "lfo2wave (0 sine, 1 saw up, 2 saw down, 3 square, 4 random) "
                              "lfo2clock (0 own rate, 1 to 3 are 4, 2, 1 bars, 4 1/2, 5 1/4D, 6 1/4, 7 1/4T, 8 1/8D, 9 1/8, 10 1/8T, 11 1/16, 12 1/32); "
                              "and for playing: voices (6 to 12) hold arp arpmode (0 up, 1 up and down, 2 down, 3 random) arprange (1 to 3) arprate arpgate "
                              "arpclock (0 own rate, 1 1/4, 2 1/8, 3 1/8T, 4 1/16, 5 1/32; give --tempo too)";

    bool setPlaying (junomos::Performance& performance, const std::string& name, double value)
    {
        using namespace junomos;

        if (name == "hold") performance.hold = value != 0.0;
        else if (name == "voices") performance.voices = static_cast<int> (value);
        else if (name == "arp") performance.arpeggio = value != 0.0;
        else if (name == "arpmode")
            performance.arpMode = static_cast<ArpMode> (std::clamp (static_cast<int> (value), 0, 3));
        else if (name == "arprange") performance.arpRange = static_cast<int> (value);
        else if (name == "arprate") performance.arpRate = value;
        else if (name == "arpgate") performance.arpGate = value;
        else if (name == "arpclock")
        {
            constexpr ArpClock clocks[] { ArpClock::internal, ArpClock::quarter, ArpClock::eighth,
                                          ArpClock::eighthTriplet, ArpClock::sixteenth, ArpClock::thirtySecond };
            const int index = static_cast<int> (value);

            if (index < 0 || index > 5)
                return false;

            performance.arpClock = clocks[index];
        }
        else return false;

        return true;
    }

    bool setSlider (junomos::Patch& patch, const std::string& name, double value)
    {
        using namespace junomos;

        if (name == "range")
            patch.range = value >= 16.0 ? Range::sixteenFoot : (value >= 8.0 ? Range::eightFoot : Range::fourFoot);
        else if (name == "pwm") patch.pwm = value;
        else if (name == "pulse") patch.pulse = value != 0.0;
        else if (name == "saw") patch.saw = value != 0.0;
        else if (name == "sub") patch.sub = value;
        else if (name == "noise") patch.noise = value;
        else if (name == "freq") patch.vcfFreq = value;
        else if (name == "res") patch.vcfRes = value;
        else if (name == "polarity") patch.vcfPolarity = value != 0.0 ? EnvelopePolarity::inverted : EnvelopePolarity::normal;
        else if (name == "env") patch.vcfEnv = value;
        else if (name == "kybd") patch.vcfKybd = value;
        else if (name == "gate") patch.vcaMode = value != 0.0 ? VcaMode::gate : VcaMode::envelope;
        else if (name == "level") patch.vcaLevel = value;
        else if (name == "a") patch.attack = value;
        else if (name == "d") patch.decay = value;
        else if (name == "s") patch.sustain = value;
        else if (name == "r") patch.release = value;
        else if (name == "pwmmode")
            patch.pwmMode = value <= 0.0 ? PwmMode::lfo : (value <= 1.0 ? PwmMode::manual : PwmMode::envelope);
        else if (name == "dcolfo") patch.dcoLfo = value;
        else if (name == "hpf") patch.hpf = static_cast<int> (value);
        else if (name == "vcflfo") patch.vcfLfo = value;
        else if (name == "lfo") patch.lfoRate = value;
        else if (name == "delay") patch.lfoDelay = value;
        else if (name == "trig") patch.lfoTrigger = value != 0.0 ? LfoTrigger::manual : LfoTrigger::automatic;
        else if (name == "chorus")
        {
            // 0 off, 1 and 2 the buttons, 3 both.
            patch.chorusI = value == 1.0 || value == 3.0;
            patch.chorusII = value == 2.0 || value == 3.0;
        }
        else if (name == "benddco") patch.bendDco = value;
        else if (name == "bendvcf") patch.bendVcf = value;
        else if (name == "assign")
            patch.assign = value <= 0.0 ? VoiceAssign::poly : (value <= 1.0 ? VoiceAssign::mono : VoiceAssign::unison);
        else if (name == "legato") patch.legato = value != 0.0;
        else if (name == "porta") patch.portamento = value;
        else if (name == "detune") patch.unisonDetune = value;
        else if (name == "velvca") patch.velocityVca = value;
        else if (name == "velvcf") patch.velocityVcf = value;
        else if (name == "atvcf") patch.aftertouchVcf = value;
        else if (name == "env2") patch.filterEnvelope = value >= 0.5;
        else if (name == "env2a") patch.filterAttack = value;
        else if (name == "env2d") patch.filterDecay = value;
        else if (name == "env2s") patch.filterSustain = value;
        else if (name == "env2r") patch.filterRelease = value;
        else if (name == "drive") patch.drive = value;
        else if (name == "drift") patch.drift = value;
        else if (name == "chdepth") patch.chorusDepth = value;
        else if (name == "chnoise") patch.chorusNoise = value;
        else if (name == "lfo2depth") patch.lfo2Depth = value;
        else if (name == "lfo2rate") patch.lfo2Rate = value;
        else if (name == "lfo2to") patch.lfo2Target = static_cast<Lfo2Target> (std::clamp (static_cast<int> (value), 0, lfo2TargetCount - 1));
        else if (name == "lfo2wave") patch.lfo2Wave = static_cast<Lfo2Wave> (std::clamp (static_cast<int> (value), 0, 4));
        else if (name == "lfo2clock") patch.lfo2Clock = static_cast<Lfo2Clock> (std::clamp (static_cast<int> (value), 0, 12));
        else return false;

        return true;
    }

    std::vector<std::string> split (const std::string& text, char separator)
    {
        std::vector<std::string> parts;
        std::size_t start = 0;

        while (true)
        {
            const auto end = text.find (separator, start);
            parts.push_back (text.substr (start, end == std::string::npos ? end : end - start));

            if (end == std::string::npos)
                return parts;

            start = end + 1;
        }
    }

    bool readScore (const std::string& path, Job& job)
    {
        std::ifstream file (path);
        std::string line;
        while (std::getline (file, line))
        {
            std::istringstream row (line);
            double on, off;
            int key;
            std::string extra;
            if (! (row >> on >> off >> key) || row >> extra
                || ! std::isfinite (on) || ! std::isfinite (off)
                || on < 0 || off <= on || key < 0 || key > 127)
                return false;
            job.events.push_back ({ on, key, true });
            job.events.push_back ({ off, key, false });
        }
        if (! file.eof() || job.events.empty())
            return false;

        // Release before retrigger at equal times. Preserve chord order.
        std::stable_sort (job.events.begin(), job.events.end(), [] (KeyEvent a, KeyEvent b)
        {
            return a.time == b.time ? a.down < b.down : a.time < b.time;
        });
        job.notes.clear();
        return true;
    }

    bool parse (int argc, char** argv, Job& job)
    {
        std::string score;
        for (int i = 1; i < argc; ++i)
        {
            const std::string option = argv[i];

            if (i + 1 >= argc)
            {
                std::fprintf (stderr, "%s needs a value\n", option.c_str());
                return false;
            }

            const std::string value = argv[++i];

            if (option == "--out") job.out = value;
            else if (option == "--score") score = value;
            else if (option == "--rate") job.sampleRate = std::atof (value.c_str());
            else if (option == "--seconds") job.seconds = std::atof (value.c_str());
            else if (option == "--hold") job.hold = std::atof (value.c_str());
            else if (option == "--stagger") job.stagger = std::atof (value.c_str());
            else if (option == "--tempo") job.tempo = std::atof (value.c_str());
            else if (option == "--velocity") job.velocity = std::atof (value.c_str());
            else if (option == "--wheel") job.wheel = std::atof (value.c_str());
            else if (option == "--bend") job.bend = std::atof (value.c_str());
            else if (option == "--notes")
            {
                job.notes.clear();

                for (const auto& part : split (value, ','))
                    job.notes.push_back (std::atoi (part.c_str()));
            }
            else if (option == "--preset")
            {
                const auto presets = junomos::factoryPresets();
                const int number = std::atoi (value.c_str());

                if (number < 1 || number > static_cast<int> (presets.size()))
                {
                    std::fprintf (stderr, "--preset %s: there are %d, counted from 1\n", value.c_str(),
                                  static_cast<int> (presets.size()));
                    return false;
                }

                job.patch = presets[static_cast<std::size_t> (number - 1)].patch;
            }
            else if (option == "--set")
            {
                const auto parts = split (value, '=');

                if (parts.size() != 2
                    || ! (setPlaying (job.performance, parts[0], std::atof (parts[1].c_str()))
                          || setSlider (job.patch, parts[0], std::atof (parts[1].c_str()))))
                {
                    std::fprintf (stderr, "--set %s: use name=value with one of: %s\n", value.c_str(), names);
                    return false;
                }
            }
            else if (option == "--sweep")
            {
                const auto parts = split (value, ':');
                junomos::Patch scratch;

                if (parts.size() != 3 || ! setSlider (scratch, parts[0], 0.0))
                {
                    std::fprintf (stderr, "--sweep %s: use name:from:to with one of: %s\n", value.c_str(), names);
                    return false;
                }

                job.sweeps.push_back ({ parts[0], std::atof (parts[1].c_str()), std::atof (parts[2].c_str()) });
            }
            else
            {
                std::fprintf (stderr, "unknown option %s\n", option.c_str());
                return false;
            }
        }

        if (! score.empty() && ! readScore (score, job))
        {
            std::fprintf (stderr, "%s: expected on_seconds off_seconds midi_key per line\n", score.c_str());
            return false;
        }
        return true;
    }

    void put32 (std::ofstream& file, std::uint32_t value) { file.write (reinterpret_cast<const char*> (&value), 4); }
    void put16 (std::ofstream& file, std::uint16_t value) { file.write (reinterpret_cast<const char*> (&value), 2); }

    bool writeWav (const std::string& path, const std::vector<float>& stereo, double sampleRate)
    {
        std::ofstream file (path, std::ios::binary);

        if (! file)
            return false;

        const auto dataBytes = static_cast<std::uint32_t> (stereo.size() * sizeof (float));
        const auto rate = static_cast<std::uint32_t> (sampleRate);

        file.write ("RIFF", 4);
        put32 (file, 36 + dataBytes);
        file.write ("WAVEfmt ", 8);
        put32 (file, 16);
        put16 (file, 3); // IEEE float
        put16 (file, 2);
        put32 (file, rate);
        put32 (file, rate * 8);
        put16 (file, 8);
        put16 (file, 32);
        file.write ("data", 4);
        put32 (file, dataBytes);
        file.write (reinterpret_cast<const char*> (stereo.data()), dataBytes);
        return static_cast<bool> (file);
    }
}

int main (int argc, char** argv)
{
    Job job;

    if (! parse (argc, argv, job))
        return 1;

    junomos::Engine engine;
    engine.prepare (job.sampleRate);
    engine.setPatch (job.patch);
    engine.setPerformance (job.performance);
    engine.setModWheel (job.wheel);
    engine.setBend (job.bend);

    constexpr int block = 32;
    const int total = static_cast<int> (job.seconds * job.sampleRate);
    std::vector<float> left (block), right (block), stereo;
    stereo.reserve (static_cast<size_t> (total) * 2);
    float peak = 0.0f;
    auto event = job.events.begin();

    for (int start = 0; start < total; start += block)
    {
        const int count = std::min (block, total - start);
        const double now = start / job.sampleRate;
        const double next = (start + count) / job.sampleRate;

        while (event != job.events.end() && event->time < next)
        {
            if (event->down)
                engine.noteOn (event->key, job.velocity);
            else
                engine.noteOff (event->key);
            ++event;
        }

        for (std::size_t n = 0; n < job.notes.size(); ++n)
        {
            const double on = job.stagger * static_cast<double> (n);
            const double off = on + job.hold;

            if (on >= now && on < next)
                engine.noteOn (job.notes[n], job.velocity);

            if (off >= now && off < next)
                engine.noteOff (job.notes[n]);
        }

        if (! job.sweeps.empty())
        {
            for (const auto& sweep : job.sweeps)
                setSlider (job.patch, sweep.name, sweep.from + (sweep.to - sweep.from) * now / job.seconds);

            engine.setPatch (job.patch);
        }

        if (job.tempo > 0.0)
            engine.setSongClock ({ .running = true, .beats = now * job.tempo / 60.0, .beatsPerMinute = job.tempo });

        engine.process (left.data(), right.data(), count);

        for (int i = 0; i < count; ++i)
        {
            stereo.push_back (left[static_cast<size_t> (i)]);
            stereo.push_back (right[static_cast<size_t> (i)]);
            peak = std::max ({ peak, std::abs (left[static_cast<size_t> (i)]), std::abs (right[static_cast<size_t> (i)]) });
        }
    }

    if (! writeWav (job.out, stereo, job.sampleRate))
    {
        std::fprintf (stderr, "could not write %s\n", job.out.c_str());
        return 1;
    }

    std::printf ("%s  %.1f s  peak %.3f\n", job.out.c_str(), job.seconds, static_cast<double> (peak));
    return 0;
}
