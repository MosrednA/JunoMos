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

/** How keys are given to the voices. Not on the instrument, which is always
    poly: an extra. */
enum class VoiceAssign
{
    /** Each key its own voice, handed out in turn: the instrument. */
    poly,

    /** One voice; the last key played sounds, and letting it go returns to
        the key held before it. */
    mono,

    /** As mono, with all six voices on the one key, spread by DETUNE. */
    unison
};

enum class ArpMode
{
    up,
    upAndDown,
    down,

    /** Any of the notes, never the same one twice in a row. Not on the
        instrument: an extra. */
    random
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

/** The waves of LFO 2; `random` holds a new value every cycle. */
enum class Lfo2Wave
{
    sine,
    sawUp,
    sawDown,
    square,
    random
};

/** How long a cycle of LFO 2 is: its own RATE, or a stretch of the song. */
enum class Lfo2Clock
{
    internal,
    fourBars,
    twoBars,
    bar,
    half,
    quarterDotted,
    quarter,
    quarterTriplet,
    eighthDotted,
    eighth,
    eighthTriplet,
    sixteenth,
    thirtySecond
};

/** What LFO 2 moves. */
enum class Lfo2Target
{
    cutoff,
    resonance,
    pitch,
    pulseWidth,
    volume,
    pan,

    /** The speed of the first LFO. */
    lfoRate
};

inline constexpr int lfo2TargetCount = 7;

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

/** What the hands set while playing: HOLD, the arpeggio and the number of
    voices. They are not part of a patch. The instrument's CPU reads these switches apart from the
    programmable ones (Service Notes p. 14, table 1), and choosing another
    patch should not stop an arpeggio. */
struct Performance
{
    bool hold = false;

    /** How many voices POLY hands out, 6 to 12. The instrument has six; more
        is an extra. MONO and UNISON do not change with it. */
    int voices = 6;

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
    double lfoRate = 7.4;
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

    double vcfFreq = 5.54;
    double vcfRes = 3.4;
    EnvelopePolarity vcfPolarity = EnvelopePolarity::normal;
    double vcfEnv = 3.66;
    double vcfLfo = 0.0;
    double vcfKybd = 5.0;

    VcaMode vcaMode = VcaMode::envelope;
    double vcaLevel = 7.0;

    double attack = 0.0;
    double decay = 2.68;
    double sustain = 5.0;
    double release = 1.49;

    bool chorusI = false;
    bool chorusII = false;

    /** Bender panel: how far the lever moves the pitch (10 is a fifth each
        way, 6 a whole tone) and the cutoff. */
    double bendDco = 6.0;
    double bendVcf = 0.0;

    // The extras: not on the instrument. With these as they are here the
    // instrument plays and sounds as it does without them.

    VoiceAssign assign = VoiceAssign::poly;

    /** In MONO and UNISON: a key played while another is held moves the
        voice without starting its envelope again. */
    bool legato = true;

    /** How long a voice takes to glide to a new key; 0 jumps. */
    double portamento = 0.0;

    /** How far apart the six voices of UNISON are tuned. */
    double unisonDetune = 3.0;

    /** How much the velocity of a key sets its level, and its filter
        envelope's amount. At 0 every key plays as hard as the hardest. */
    double velocityVca = 0.0;
    double velocityVcf = 0.0;

    /** How far pressing a key down harder (channel aftertouch) opens the
        cutoff. */
    double aftertouchVcf = 0.0;

    /** ENV 2, an envelope of the filter's own. Switched on, the filter (and
        PWM in its ENV position) follow it and the panel's ENV is left to the
        VCA; off, the filter follows ENV as on the instrument. */
    bool filterEnvelope = false;
    double filterAttack = 0.0;
    double filterDecay = 2.68;
    double filterSustain = 5.0;
    double filterRelease = 1.49;

    /** How hard the mixer drives the filter: 5 is the circuit as read, each
        step up or down 2.4 dB. */
    double drive = 5.0;

    /** How far the six voices differ from each other in cutoff, envelope
        times and level, and how much their pitch and cutoff wander. */
    double drift = 0.0;

    /** How far the chorus sweeps: 10 is the circuit, 0 holds the delay
        still. */
    double chorusDepth = 10.0;

    /** The hiss of the chorus's delay lines: 5 is an estimate of the
        instrument's, 0 none. */
    double chorusNoise = 0.0;

    /** LFO 2: what it moves, how far (0 is nothing), its wave, and its speed:
        `lfo2Rate` counts with the clock at `internal`. */
    Lfo2Target lfo2Target = Lfo2Target::cutoff;
    double lfo2Depth = 0.0;
    Lfo2Wave lfo2Wave = Lfo2Wave::sine;
    Lfo2Clock lfo2Clock = Lfo2Clock::internal;
    double lfo2Rate = 5.0;
};

} // namespace junomos
