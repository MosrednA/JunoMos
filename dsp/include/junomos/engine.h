#pragma once

#include "junomos/arpeggio.h"
#include "junomos/chorus.h"
#include "junomos/decimator.h"
#include "junomos/lfo.h"
#include "junomos/lfo2.h"
#include "junomos/math.h"
#include "junomos/output.h"
#include "junomos/patch.h"
#include "junomos/voice.h"

#include <array>
#include <cmath>
#include <cstdint>

namespace junomos
{

/** The instrument without its plugin shell: six voices, run above the host's
    sample rate and brought down once, after they are summed; then the
    high-pass filter, the level VCA and the chorus.

    Sound is made in pieces of eight host samples on a fixed grid. A key, a
    patch change or a move of the bender takes effect at the start of the
    next piece, at most 0.17 ms later at 48 kHz, so the output does not
    depend on how the host cuts its blocks. */
class Engine
{
public:
    /** The instrument's six channels, and the most that POLY can be given
        (Performance::voices). UNISON always plays the six. */
    static constexpr int voiceCount = 6;
    static constexpr int maxVoices = 12;

    /** Allocates; call it outside the audio thread. */
    void prepare (double sampleRate);

    void setPatch (const Patch&) noexcept;

    /** HOLD, the arpeggio and the number of voices. */
    void setPerformance (const Performance&) noexcept;

    /** Where the host's song is at the first sample of the next call to
        process. Call it before every call while the song runs; the arpeggio
        and LFO 2 follow it when their clock is not their own. */
    void setSongClock (const SongClock&) noexcept;

    /** The pedal in the HOLD jack: the same as the HOLD button. */
    void setHoldPedal (bool down) noexcept;

    /** A key of the keyboard going down and up, 0 to 127, with how hard it
        was struck, 0 to 1. What sounds also depends on HOLD, the arpeggio
        and how the voices are assigned. */
    void noteOn (int note, double velocity) noexcept;
    void noteOff (int note) noexcept;

    /** Channel aftertouch, 0 to 1. */
    void setPressure (double pressure) noexcept;

    /** The modulation wheel, 0 to 1: vibrato from the LFO, deeper the
        further it is turned. Not on the instrument. */
    void setModWheel (double position) noexcept;

    /** Lets every note go, held and arpeggiated ones too. */
    void allNotesOff() noexcept;

    /** Silence at once: every voice stopped, releasing ones too, and nothing
        left in the filters and delay lines behind them. */
    void allSoundOff() noexcept;

    /** How long a note can still be heard after its key is let go, with
        RELEASE at this setting. */
    static double tailSeconds (double releaseSlider) noexcept;

    /** The bender lever, -1 (left) to 1 (right). */
    void setBend (double lever) noexcept;

    /** The LFO TRIG button beside the bender, for TRIG MODE at MAN. */
    void setLfoTrigger (bool held) noexcept;

    /** Writes `numSamples` to each channel. The two must not be the same
        buffer: with the chorus on they differ. */
    void process (float* left, float* right, int numSamples) noexcept;

    /** Delay of the output in host samples. */
    int latency() const noexcept { return decimator.latency(); }

    /** Which channel plays `note`, or -1. Channels count from 0; in UNISON
        the first of them. */
    int channelOf (int note) const noexcept;

    /** How many channels are held down. */
    int heldChannels() const noexcept;

private:
    static constexpr int pieceLength = 8;
    static constexpr int maxOversampling = 4;

    struct Smoothed
    {
        double value = 0.0;
        double target = 0.0;

        void jump() noexcept { value = target; }

        void step (double coefficient) noexcept
        {
            value += coefficient * (target - value);

            // Arrive, instead of creeping up on the target for ever in
            // numbers too small for the processor to handle quickly.
            if (std::abs (target - value) < 1.0e-12)
                value = target;
        }
    };

    void renderPiece() noexcept;
    void readPatch() noexcept;
    void followPerformance() noexcept;
    void followAssign() noexcept;
    void followVoices() noexcept;
    void startVoice (int note, double velocity) noexcept;
    void releaseVoice (int note) noexcept;
    void startPolyVoice (int note) noexcept;
    void startMonoNote (int note) noexcept;
    void releaseMonoNote (int note) noexcept;
    void playMono (int note, bool restartEnvelope) noexcept;
    double envelopeCoefficient (double seconds, double timeConstants) const noexcept;

    double hostRate = 48000.0;
    double voiceRate = 192000.0;
    double smoothingCoefficient = 1.0;
    Decimator decimator;

    std::array<Voice, maxVoices> voices;

    /** How many of them POLY hands out. */
    int voicesInUse = voiceCount;
    int nextChannel = 0;
    std::uint64_t noteCounter = 0;

    /** How each key was last struck, and the last key of all. */
    std::array<double, Arpeggiator::keyCount> keyVelocity {};
    double latestVelocity = 1.0;

    /** MONO and UNISON: the keys that are on, by when they came (0 for one
        that is not), and the one that sounds, or -1. */
    VoiceAssign assign = VoiceAssign::poly;
    std::array<std::uint64_t, Arpeggiator::keyCount> monoOrder {};
    int monoNote = -1;
    double pressure = 0.0;
    double modWheel = 0.0;

    /** The keys that are down, and the keys that count: those and the ones
        HOLD keeps. */
    Arpeggiator::Keys keysDown;
    Arpeggiator::Keys keysKept;

    Performance performance;
    bool holdPedal = false;

    /** HOLD and the arpeggio as the last piece had them. */
    bool holding = false;
    bool arpeggiating = false;
    Arpeggiator arpeggiator;

    /** The song as last given, how many samples have been rendered since,
        and where that puts the piece being rendered. */
    SongClock songClock;
    int samplesSinceClock = 0;
    double songBeat = 0.0;

    Patch patch;
    VoiceControl control;
    bool controlPrimed = false;

    /** The envelope sliders as they were when their coefficients were last
        worked out. */
    double attackSlider = -1.0, decaySlider = -1.0, releaseSlider = -1.0;
    double filterAttackSlider = -1.0, filterDecaySlider = -1.0, filterReleaseSlider = -1.0;

    Smoothed sawLevel, pulseLevel, subLevel, noiseLevel, pwmDepth;
    Smoothed subLoading, pulseLoading;
    Smoothed cutoffOctaves, envelopeOctaves, keyFollow, resonance, sustain;
    Smoothed lfoCents, lfoOctaves, bendCents, bendOctaves;
    Smoothed hpfCorner, outputGain;
    Smoothed unisonCents, velocityToLevel, velocityToEnvelope, pressureOctaves, wheelCents;
    Smoothed filterSustain, drift, driveMakeup;

    Lfo lfo;
    LfoDelay lfoDelay;
    bool lfoButton = false;
    double bend = 0.0;
    double pitchRatio = 1.0;
    double pwmLfo = 0.5;

    /** LFO 2: its depth on each target (all but one at 0, or on their way
        there after another was chosen), its wave with the corners taken off,
        and what it did at the end of the last piece. */
    Lfo2 lfo2;
    std::array<Smoothed, lfo2TargetCount> lfo2Depth;
    double lfo2Smoothing = 1.0;
    double lfo2Value = 0.0;
    double lfo2Narrowing = 0.0;
    double lfo2Gain = 1.0;
    double lfo2Pan = 0.0;

    Hpf hpf;
    Chorus chorus;

    Random noiseSource { 0xC0FFEEu };

    /** The noise's colour: a low-pass, and what brings its level back. */
    double noiseLowStep = 1.0, noiseScale = 1.0;
    double noiseLow = 0.0;

    /** The low-pass at the top of the instrument, on the sum of the voices. */
    double topStep = 1.0;
    double top = 0.0;
    std::array<double, pieceLength * maxOversampling> mix {};
    std::array<double, pieceLength * maxOversampling> noise {};

    /** The piece that is being handed out, and how much of it is left. */
    std::array<float, pieceLength> pieceLeft {};
    std::array<float, pieceLength> pieceRight {};
    int pending = 0;
};

} // namespace junomos
