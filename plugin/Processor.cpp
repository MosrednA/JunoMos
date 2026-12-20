#include "Processor.h"

#include "Editor.h"

namespace
{
    // Parameter ids are permanent once a build has been used in a DAW project.
    namespace id
    {
        constexpr auto dcoRange = "dcoRange";
        constexpr auto dcoPwm = "dcoPwm";
        constexpr auto dcoPulse = "dcoPulse";
        constexpr auto dcoSaw = "dcoSaw";
        constexpr auto dcoSub = "dcoSub";
        constexpr auto dcoNoise = "dcoNoise";
        constexpr auto vcfFreq = "vcfFreq";
        constexpr auto vcfRes = "vcfRes";
        constexpr auto vcfPolarity = "vcfPolarity";
        constexpr auto vcfEnv = "vcfEnv";
        constexpr auto vcfKybd = "vcfKybd";
        constexpr auto vcaMode = "vcaMode";
        constexpr auto vcaLevel = "vcaLevel";
        constexpr auto envAttack = "envAttack";
        constexpr auto envDecay = "envDecay";
        constexpr auto envSustain = "envSustain";
        constexpr auto envRelease = "envRelease";
        constexpr auto dcoLfo = "dcoLfo";
        constexpr auto dcoPwmMode = "dcoPwmMode";
        constexpr auto hpfFreq = "hpfFreq";
        constexpr auto vcfLfo = "vcfLfo";
        constexpr auto lfoRate = "lfoRate";
        constexpr auto lfoDelay = "lfoDelay";
        constexpr auto lfoTrigMode = "lfoTrigMode";
        constexpr auto chorusI = "chorusI";
        constexpr auto chorusII = "chorusII";
        constexpr auto bendDco = "bendDco";
        constexpr auto bendVcf = "bendVcf";
    }

    std::unique_ptr<juce::RangedAudioParameter> slider (const char* parameterId, const char* name, float defaultValue)
    {
        return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { parameterId, 1 }, name,
                                                             juce::NormalisableRange<float> (0.0f, 10.0f, 0.01f),
                                                             defaultValue);
    }

    std::unique_ptr<juce::RangedAudioParameter> toggle (const char* parameterId, const char* name, bool defaultValue)
    {
        return std::make_unique<juce::AudioParameterBool> (juce::ParameterID { parameterId, 1 }, name, defaultValue);
    }

    std::unique_ptr<juce::RangedAudioParameter> choice (const char* parameterId, const char* name,
                                                        juce::StringArray choices, int defaultIndex)
    {
        return std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { parameterId, 1 }, name,
                                                              std::move (choices), defaultIndex);
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout JunoMosProcessor::createLayout()
{
    const junomos::Patch defaults;
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add (choice (id::dcoRange, "DCO Range", { "16'", "8'", "4'" }, 1));
    layout.add (slider (id::dcoPwm, "DCO PWM", static_cast<float> (defaults.pwm)));
    layout.add (toggle (id::dcoPulse, "DCO Pulse", defaults.pulse));
    layout.add (toggle (id::dcoSaw, "DCO Saw", defaults.saw));
    layout.add (slider (id::dcoSub, "DCO Sub", static_cast<float> (defaults.sub)));
    layout.add (slider (id::dcoNoise, "DCO Noise", static_cast<float> (defaults.noise)));

    layout.add (slider (id::vcfFreq, "VCF Freq", static_cast<float> (defaults.vcfFreq)));
    layout.add (slider (id::vcfRes, "VCF Res", static_cast<float> (defaults.vcfRes)));
    layout.add (choice (id::vcfPolarity, "VCF Env Polarity", { "Normal", "Inverted" }, 0));
    layout.add (slider (id::vcfEnv, "VCF Env", static_cast<float> (defaults.vcfEnv)));
    layout.add (slider (id::vcfKybd, "VCF Kybd", static_cast<float> (defaults.vcfKybd)));

    layout.add (choice (id::vcaMode, "VCA Mode", { "Env", "Gate" }, 0));
    layout.add (slider (id::vcaLevel, "VCA Level", static_cast<float> (defaults.vcaLevel)));

    layout.add (slider (id::envAttack, "ENV Attack", static_cast<float> (defaults.attack)));
    layout.add (slider (id::envDecay, "ENV Decay", static_cast<float> (defaults.decay)));
    layout.add (slider (id::envSustain, "ENV Sustain", static_cast<float> (defaults.sustain)));
    layout.add (slider (id::envRelease, "ENV Release", static_cast<float> (defaults.release)));

    // Added after the first build; new parameters always go at the end.
    layout.add (slider (id::dcoLfo, "DCO LFO", static_cast<float> (defaults.dcoLfo)));
    layout.add (choice (id::dcoPwmMode, "DCO PWM Mode", { "LFO", "Man", "Env" }, 1));
    layout.add (choice (id::hpfFreq, "HPF Freq", { "0", "1", "2", "3" }, defaults.hpf));
    layout.add (slider (id::vcfLfo, "VCF LFO", static_cast<float> (defaults.vcfLfo)));
    layout.add (slider (id::lfoRate, "LFO Rate", static_cast<float> (defaults.lfoRate)));
    layout.add (slider (id::lfoDelay, "LFO Delay Time", static_cast<float> (defaults.lfoDelay)));
    layout.add (choice (id::lfoTrigMode, "LFO Trig Mode", { "Auto", "Man" }, 0));
    // A new instance opens with chorus I in, the sound the instrument is known for.
    layout.add (toggle (id::chorusI, "Chorus I", true));
    layout.add (toggle (id::chorusII, "Chorus II", defaults.chorusII));
    layout.add (slider (id::bendDco, "Bender DCO", static_cast<float> (defaults.bendDco)));
    layout.add (slider (id::bendVcf, "Bender VCF", static_cast<float> (defaults.bendVcf)));

    return layout;
}

JunoMosProcessor::JunoMosProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "state", createLayout())
{
}

bool JunoMosProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void JunoMosProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    engine.setPatch (readPatch());
    setLatencySamples (engine.latency());
    keyboard.reset();
    wheelBend = 0.0f;
    wheelLfoTrigger = false;
}

float JunoMosProcessor::value (const char* parameterId) const noexcept
{
    return state.getRawParameterValue (parameterId)->load (std::memory_order_relaxed);
}

junomos::Patch JunoMosProcessor::readPatch() const noexcept
{
    using namespace junomos;
    Patch patch;

    const int range = static_cast<int> (value (id::dcoRange));
    patch.range = range == 0 ? Range::sixteenFoot : (range == 1 ? Range::eightFoot : Range::fourFoot);
    patch.pwm = value (id::dcoPwm);
    patch.pulse = value (id::dcoPulse) >= 0.5f;
    patch.saw = value (id::dcoSaw) >= 0.5f;
    patch.sub = value (id::dcoSub);
    patch.noise = value (id::dcoNoise);

    patch.vcfFreq = value (id::vcfFreq);
    patch.vcfRes = value (id::vcfRes);
    patch.vcfPolarity = value (id::vcfPolarity) >= 0.5f ? EnvelopePolarity::inverted : EnvelopePolarity::normal;
    patch.vcfEnv = value (id::vcfEnv);
    patch.vcfKybd = value (id::vcfKybd);

    patch.vcaMode = value (id::vcaMode) >= 0.5f ? VcaMode::gate : VcaMode::envelope;
    patch.vcaLevel = value (id::vcaLevel);

    patch.attack = value (id::envAttack);
    patch.decay = value (id::envDecay);
    patch.sustain = value (id::envSustain);
    patch.release = value (id::envRelease);

    patch.dcoLfo = value (id::dcoLfo);
    const int pwmMode = static_cast<int> (value (id::dcoPwmMode));
    patch.pwmMode = pwmMode == 0 ? PwmMode::lfo : (pwmMode == 1 ? PwmMode::manual : PwmMode::envelope);
    patch.hpf = static_cast<int> (value (id::hpfFreq));
    patch.vcfLfo = value (id::vcfLfo);
    patch.lfoRate = value (id::lfoRate);
    patch.lfoDelay = value (id::lfoDelay);
    patch.lfoTrigger = value (id::lfoTrigMode) >= 0.5f ? LfoTrigger::manual : LfoTrigger::automatic;
    patch.chorusI = value (id::chorusI) >= 0.5f;
    patch.chorusII = value (id::chorusII) >= 0.5f;
    patch.bendDco = value (id::bendDco);
    patch.bendVcf = value (id::bendVcf);
    return patch;
}

void JunoMosProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    keyboard.processNextMidiBuffer (midi, 0, numSamples, true);
    engine.setPatch (readPatch());

    const float panelLever = panelBend.load (std::memory_order_relaxed);
    const bool panelButton = panelLfoTrigger.load (std::memory_order_relaxed);
    engine.setBend (static_cast<double> (wheelBend + panelLever));
    engine.setLfoTrigger (wheelLfoTrigger || panelButton);

    int position = 0;

    // The block is rendered in stretches between the events, so each one
    // reaches the engine at its own sample.
    for (const auto metadata : midi)
    {
        const int at = juce::jlimit (position, numSamples, metadata.samplePosition);
        render (buffer, position, at - position);
        position = at;

        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            engine.noteOn (message.getNoteNumber());
        }
        else if (message.isNoteOff())
        {
            engine.noteOff (message.getNoteNumber());
        }
        else if (message.isAllNotesOff() || message.isAllSoundOff())
        {
            engine.allNotesOff();
        }
        else if (message.isPitchWheel())
        {
            // The pitch wheel is the bender lever.
            wheelBend = static_cast<float> (message.getPitchWheelValue() - 8192) / 8192.0f;
            engine.setBend (static_cast<double> (wheelBend + panelLever));
        }
        else if (message.isControllerOfType (1))
        {
            // The modulation wheel, past half way, holds the LFO TRIG button.
            wheelLfoTrigger = message.getControllerValue() >= 64;
            engine.setLfoTrigger (wheelLfoTrigger || panelButton);
        }
    }

    render (buffer, position, numSamples - position);

    for (int channel = 2; channel < buffer.getNumChannels(); ++channel)
        buffer.clear (channel, 0, numSamples);
}

void JunoMosProcessor::render (juce::AudioBuffer<float>& buffer, int start, int count) noexcept
{
    auto* left = buffer.getWritePointer (0) + start;

    if (buffer.getNumChannels() > 1)
    {
        engine.process (left, buffer.getWritePointer (1) + start, count);
        return;
    }

    // One output channel: the mean of the two sides, as a mono jack gives.
    std::array<float, 256> right;

    while (count > 0)
    {
        const int piece = juce::jmin (count, static_cast<int> (right.size()));
        engine.process (left, right.data(), piece);

        for (int i = 0; i < piece; ++i)
            left[i] = 0.5f * (left[i] + right[static_cast<size_t> (i)]);

        left += piece;
        count -= piece;
    }
}

juce::AudioProcessorEditor* JunoMosProcessor::createEditor()
{
    return new JunoMosEditor (*this);
}

void JunoMosProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    if (const auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destination);
}

void JunoMosProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const auto xml = getXmlFromBinary (data, sizeInBytes);

    if (xml != nullptr && xml->hasTagName (state.state.getType()))
        state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JunoMosProcessor();
}
