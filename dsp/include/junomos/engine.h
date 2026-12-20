#pragma once

#include "junomos/decimator.h"
#include "junomos/math.h"
#include "junomos/patch.h"
#include "junomos/voice.h"

#include <array>
#include <cstdint>

namespace junomos
{

/** The instrument without its plugin shell: six voices, run above the host's
    sample rate and brought down once, after they are summed. */
class Engine
{
public:
    static constexpr int voiceCount = 6;

    /** Allocates; call it outside the audio thread. */
    void prepare (double sampleRate);

    void setPatch (const Patch&) noexcept;

    void noteOn (int note) noexcept;
    void noteOff (int note) noexcept;
    void allNotesOff() noexcept;

    /** Writes `numSamples` to both channels (they may be the same buffer). */
    void process (float* left, float* right, int numSamples) noexcept;

    /** Delay of the output in host samples. */
    int latency() const noexcept { return decimator.latency(); }

    /** Which channel plays `note`, or -1. Channels are 0 to 5. */
    int channelOf (int note) const noexcept;

private:
    static constexpr int pieceLength = 8;
    static constexpr int maxOversampling = 4;

    struct Smoothed
    {
        double value = 0.0;
        double target = 0.0;

        void jump() noexcept { value = target; }
        void step (double coefficient) noexcept { value += coefficient * (target - value); }
    };

    void renderPiece (float* left, float* right, int numSamples) noexcept;
    void readPatch() noexcept;
    double envelopeCoefficient (double seconds, double timeConstants) const noexcept;

    double hostRate = 48000.0;
    double voiceRate = 192000.0;
    Decimator decimator;

    std::array<Voice, voiceCount> voices;
    int nextChannel = 0;
    std::uint64_t noteCounter = 0;

    Patch patch;
    VoiceControl control;
    bool controlPrimed = false;

    Smoothed sawLevel, pulseLevel, subLevel, noiseLevel, pulseWidth;
    Smoothed cutoffOctaves, envelopeOctaves, keyFollow, resonance, sustain, outputGain;

    Random noiseSource { 0xC0FFEEu };
    std::array<double, pieceLength * maxOversampling> mix {};
    std::array<double, pieceLength * maxOversampling> noise {};
};

} // namespace junomos
