#include "junomos/engine.h"

#include <algorithm>

namespace junomos
{

namespace
{
    constexpr double smoothingSeconds = 0.005;

    /** One voice with a sawtooth peaks near -19 dBFS at LEVEL 7; a six-note
        chord with sawtooth, pulse and sub oscillator then stays under full scale. */
    constexpr double voiceGain = 0.35;

    /** Envelope times of the specification (Service Notes p. 1): attack 1 ms
        to 3 s, decay and release 2 ms to 12 s. The sliders are taken as
        exponential between those ends. */
    double attackSeconds (double slider) noexcept { return 0.001 * std::pow (3000.0, slider / 10.0); }
    double decaySeconds (double slider) noexcept { return 0.002 * std::pow (6000.0, slider / 10.0); }

    /** The attack reaches the top after ln(1.25 / 0.25) time constants; decay
        and release are counted to 1 % of where they started. */
    constexpr double attackTimeConstants = 1.609;
    constexpr double decayTimeConstants = 4.605;

    double onePole (double hz, double sampleRate) noexcept
    {
        return 1.0 - std::exp (-2.0 * pi * hz / sampleRate);
    }
}

void Engine::prepare (double sampleRate)
{
    hostRate = sampleRate;
    const int oversampling = sampleRate <= 50000.0 ? 4 : (sampleRate <= 100000.0 ? 2 : 1);
    voiceRate = sampleRate * oversampling;
    decimator.prepare (oversampling);

    for (int i = 0; i < voiceCount; ++i)
        voices[static_cast<size_t> (i)].prepare (i);

    nextChannel = 0;
    noteCounter = 0;
    noiseSource = Random (0xC0FFEEu);

    control = {};
    control.sampleRate = voiceRate;
    control.vcaCoefficient = 1.0 - std::exp (-1.0 / (12.0e3 * 0.22e-6 * voiceRate));

    // 10 uF into about 15k before the filter, 1 uF into 66k after it.
    control.inputCouplingCoefficient = onePole (1.0, voiceRate);
    control.outputCouplingCoefficient = onePole (2.4, voiceRate);

    controlPrimed = false;
}

void Engine::setPatch (const Patch& newPatch) noexcept
{
    patch = newPatch;
}

double Engine::envelopeCoefficient (double seconds, double timeConstants) const noexcept
{
    return 1.0 - std::exp (-timeConstants / (seconds * voiceRate));
}

void Engine::readPatch() noexcept
{
    sawLevel.target = patch.saw ? levels::sawPeak : 0.0;
    pulseLevel.target = patch.pulse ? levels::pulsePeak : 0.0;
    subLevel.target = levels::subPeakAtTen * patch.sub / 10.0;
    noiseLevel.target = levels::noiseAtTen * patch.noise / 10.0;

    // PWM at 0 is a square, at 10 the pulse is 95 % one way (items 9-1, 9-2).
    pulseWidth.target = 0.5 - 0.45 * patch.pwm / 10.0;

    cutoffOctaves.target = (patch.vcfFreq - vcf_panel::referenceSlider) * vcf_panel::octavesPerUnit;
    envelopeOctaves.target = (patch.vcfPolarity == EnvelopePolarity::normal ? 1.0 : -1.0)
                             * patch.vcfEnv * vcf_panel::envelopeOctavesPerUnit;
    keyFollow.target = patch.vcfKybd / 10.0;
    resonance.target = vcf_calibration::resonanceAtTen * patch.vcfRes / 10.0;
    sustain.target = patch.sustain / 10.0;

    // Placeholder law until the level VCA on the chorus board is modelled:
    // 7 is unity, 10 is 6 dB more.
    const double level = patch.vcaLevel / 10.0;
    outputGain.target = voiceGain * 2.0 * level * level;

    control.transpose = patch.range == Range::sixteenFoot ? -12 : (patch.range == Range::fourFoot ? 12 : 0);
    control.gateVca = patch.vcaMode == VcaMode::gate;
    control.attackCoefficient = envelopeCoefficient (attackSeconds (patch.attack), attackTimeConstants);
    control.decayCoefficient = envelopeCoefficient (decaySeconds (patch.decay), decayTimeConstants);
    control.releaseCoefficient = envelopeCoefficient (decaySeconds (patch.release), decayTimeConstants);
}

void Engine::noteOn (int note) noexcept
{
    ++noteCounter;

    // A key that is already down keeps its channel.
    for (auto& voice : voices)
    {
        if (voice.held() && voice.note() == note)
        {
            voice.noteOn (note, noteCounter);
            return;
        }
    }

    // Channels are handed out in turn (Service Notes p. 14, "Key assignment").
    for (int offset = 0; offset < voiceCount; ++offset)
    {
        const int channel = (nextChannel + offset) % voiceCount;
        auto& voice = voices[static_cast<size_t> (channel)];

        if (! voice.held())
        {
            voice.noteOn (note, noteCounter);
            nextChannel = (channel + 1) % voiceCount;
            return;
        }
    }

    // All six are down: the seventh key takes the one played first.
    auto oldest = std::min_element (voices.begin(), voices.end(),
                                    [] (const Voice& a, const Voice& b) { return a.order() < b.order(); });
    oldest->noteOn (note, noteCounter);
}

void Engine::noteOff (int note) noexcept
{
    for (auto& voice : voices)
        if (voice.held() && voice.note() == note)
            voice.noteOff();
}

void Engine::allNotesOff() noexcept
{
    for (auto& voice : voices)
        if (voice.held())
            voice.noteOff();
}

int Engine::channelOf (int note) const noexcept
{
    for (int i = 0; i < voiceCount; ++i)
        if (voices[static_cast<size_t> (i)].held() && voices[static_cast<size_t> (i)].note() == note)
            return i;

    return -1;
}

void Engine::process (float* left, float* right, int numSamples) noexcept
{
    for (int start = 0; start < numSamples; start += pieceLength)
    {
        const int count = std::min (pieceLength, numSamples - start);
        renderPiece (left + start, right + start, count);
    }
}

void Engine::renderPiece (float* left, float* right, int numSamples) noexcept
{
    readPatch();

    const std::array<Smoothed*, 11> smoothed { &sawLevel, &pulseLevel, &subLevel, &noiseLevel, &pulseWidth,
                                                &cutoffOctaves, &envelopeOctaves, &keyFollow, &resonance,
                                                &sustain, &outputGain };

    if (! controlPrimed)
    {
        for (auto* value : smoothed)
            value->jump();

        controlPrimed = true;
    }
    else
    {
        const double coefficient = 1.0 - std::exp (-numSamples / (smoothingSeconds * hostRate));

        for (auto* value : smoothed)
            value->step (coefficient);
    }

    control.sawLevel = sawLevel.value;
    control.pulseLevel = pulseLevel.value;
    control.subLevel = subLevel.value;
    control.noiseLevel = noiseLevel.value;
    control.pulseWidth = pulseWidth.value;
    control.cutoffOctaves = cutoffOctaves.value;
    control.envelopeOctaves = envelopeOctaves.value;
    control.keyFollow = keyFollow.value;
    control.resonance = resonance.value;
    control.sustain = sustain.value;
    control.keepFiltersRunning = resonance.value > 0.85 * vcfLoop().criticalResonance;

    const int oversampling = decimator.oversampling();
    const int count = numSamples * oversampling;

    for (int i = 0; i < count; ++i)
    {
        mix[static_cast<size_t> (i)] = 0.0;
        noise[static_cast<size_t> (i)] = noiseSource.gaussian();
    }

    for (auto& voice : voices)
        voice.render (mix.data(), noise.data(), count, control);

    for (int i = 0; i < numSamples; ++i)
    {
        const auto sample = static_cast<float> (outputGain.value * decimator.process (mix.data() + i * oversampling));
        left[i] = sample;
        right[i] = sample;
    }
}

} // namespace junomos
