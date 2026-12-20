#pragma once

namespace junomos
{

enum class Range
{
    sixteenFoot,
    eightFoot,
    fourFoot
};

enum class PwmMode
{
    lfo,
    manual,
    envelope
};

enum class EnvelopePolarity
{
    normal,
    inverted
};

enum class VcaMode
{
    envelope,
    gate
};

enum class LfoTrigger
{
    automatic,
    manual
};

enum class ArpMode
{
    up,
    upAndDown,
    down
};

/** What gives the arpeggio its steps: its own RATE, or a note value of the
    host's song. The instrument took its steps from a pulse on the clock
    input instead (Service Notes p. 1); following the song is that idea for
    an instrument that lives in a host. */
enum class ArpClock
{
    internal,
    quarter,
    eighth,
    eighthTriplet,
    sixteenth,
    thirtySecond
};

/** Where the host's song is at the first sample of the next stretch that is
    rendered. Without a host, or with the song stopped, only the tempo
    counts. */
struct SongClock
{
    bool running = false;

    /** In quarter notes from the start of the song. */
    double beats = 0.0;
    double beatsPerMinute = 120.0;
};

/** What the hands set while playing: HOLD and the arpeggio. They are not
    part of a patch. The instrument's CPU reads these switches apart from the
    programmable ones (Service Notes p. 14, table 1), and choosing another
    patch should not stop an arpeggio. */
struct Performance
{
    bool hold = false;

    bool arpeggio = false;
    ArpMode arpMode = ArpMode::up;

    /** 1 to 3 octaves. */
    int arpRange = 1;
    double arpRate = 5.0;
    ArpClock arpClock = ArpClock::internal;

    /** The length of each note: half a step at 5, the whole step at 10. */
    double arpGate = 5.0;
};

/** The front panel and the bender panel. Sliders run from 0 to 10 as they
    are printed. */
struct Patch
{
    double lfoRate = 5.0;
    double lfoDelay = 0.0;
    LfoTrigger lfoTrigger = LfoTrigger::automatic;

    Range range = Range::eightFoot;
    double dcoLfo = 0.0;
    double pwm = 0.0;
    PwmMode pwmMode = PwmMode::manual;
    bool pulse = false;
    bool saw = true;
    double sub = 0.0;
    double noise = 0.0;

    /** 0 to 3, the four positions of the switch. */
    int hpf = 0;

    double vcfFreq = 5.5;
    double vcfRes = 2.0;
    EnvelopePolarity vcfPolarity = EnvelopePolarity::normal;
    double vcfEnv = 4.0;
    double vcfLfo = 0.0;
    double vcfKybd = 5.0;

    VcaMode vcaMode = VcaMode::envelope;
    double vcaLevel = 7.0;

    double attack = 0.0;
    double decay = 5.0;
    double sustain = 5.0;
    double release = 3.0;

    bool chorusI = false;
    bool chorusII = false;

    /** Bender panel: how far the lever moves the pitch (10 is a fifth each
        way) and the cutoff. */
    double bendDco = 2.86;
    double bendVcf = 0.0;
};

} // namespace junomos
