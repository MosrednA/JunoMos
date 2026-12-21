#include "Processor.h"

#include "Editor.h"
#include "PanelParameters.h"

namespace
{
    namespace id = parameterId;

    constexpr auto presetNameProperty = "presetName";
    constexpr auto presetFactoryProperty = "presetFactory";

    /** How often a slider that travels is set again, in samples: shorter
        than the 5 ms the engine takes to follow it. */
    constexpr int travelStep = 32;

    /** The most a slider travels in a block, in its own units of 0 to 10. */
    constexpr float longestTravel = 1.0f;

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
    // A new instance opens with the first factory preset on the panel.
    const junomos::Patch defaults = junomos::factoryPresets().front().patch;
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
    layout.add (toggle (id::chorusI, "Chorus I", defaults.chorusI));
    layout.add (toggle (id::chorusII, "Chorus II", defaults.chorusII));
    layout.add (slider (id::bendDco, "Bender DCO", static_cast<float> (defaults.bendDco)));
    layout.add (slider (id::bendVcf, "Bender VCF", static_cast<float> (defaults.bendVcf)));

    const junomos::Performance playing;
    layout.add (toggle (id::hold, "Hold", playing.hold));
    layout.add (toggle (id::arpOn, "Arpeggio", playing.arpeggio));
    layout.add (choice (id::arpMode, "Arpeggio Mode", { "Up", "Up & Down", "Down", "Random" }, 0));
    layout.add (choice (id::arpRange, "Arpeggio Range", { "1", "2", "3" }, playing.arpRange - 1));
    layout.add (slider (id::arpRate, "Arpeggio Rate", static_cast<float> (playing.arpRate)));
    layout.add (choice (id::arpClock, "Arpeggio Clock", { "Internal", "1/4", "1/8", "1/8 Triplet", "1/16", "1/32" }, 0));
    layout.add (slider (id::arpGate, "Arpeggio Gate", static_cast<float> (playing.arpGate)));

    // The extras, after the arpeggio. With these defaults the instrument
    // plays as it does without them.
    layout.add (choice (id::voiceAssign, "Voice Assign", { "Poly", "Mono", "Unison" }, static_cast<int> (defaults.assign)));
    layout.add (toggle (id::legato, "Legato", defaults.legato));
    layout.add (slider (id::portamento, "Portamento", static_cast<float> (defaults.portamento)));
    layout.add (slider (id::unisonDetune, "Unison Detune", static_cast<float> (defaults.unisonDetune)));
    layout.add (slider (id::velocityVca, "Velocity VCA", static_cast<float> (defaults.velocityVca)));
    layout.add (slider (id::velocityVcf, "Velocity VCF Env", static_cast<float> (defaults.velocityVcf)));
    layout.add (slider (id::aftertouchVcf, "Aftertouch VCF", static_cast<float> (defaults.aftertouchVcf)));

    // The second set of extras: ENV 2, DRIVE, DRIFT and the chorus's DEPTH
    // and NOISE.
    layout.add (toggle (id::env2On, "ENV 2", defaults.filterEnvelope));
    layout.add (slider (id::env2Attack, "ENV 2 Attack", static_cast<float> (defaults.filterAttack)));
    layout.add (slider (id::env2Decay, "ENV 2 Decay", static_cast<float> (defaults.filterDecay)));
    layout.add (slider (id::env2Sustain, "ENV 2 Sustain", static_cast<float> (defaults.filterSustain)));
    layout.add (slider (id::env2Release, "ENV 2 Release", static_cast<float> (defaults.filterRelease)));
    layout.add (slider (id::vcfDrive, "VCF Drive", static_cast<float> (defaults.drive)));
    layout.add (slider (id::drift, "Drift", static_cast<float> (defaults.drift)));
    layout.add (slider (id::chorusDepth, "Chorus Depth", static_cast<float> (defaults.chorusDepth)));
    layout.add (slider (id::chorusNoise, "Chorus Noise", static_cast<float> (defaults.chorusNoise)));

    // LFO 2, and the number of voices, which belongs to the playing.
    layout.add (choice (id::lfo2Target, "LFO 2 Target",
                        { "Cutoff", "Resonance", "Pitch", "Pulse Width", "Volume", "Pan", "LFO Rate" },
                        static_cast<int> (defaults.lfo2Target)));
    layout.add (slider (id::lfo2Depth, "LFO 2 Depth", static_cast<float> (defaults.lfo2Depth)));
    layout.add (choice (id::lfo2Wave, "LFO 2 Wave", { "Sine", "Saw Up", "Saw Down", "Square", "Random" },
                        static_cast<int> (defaults.lfo2Wave)));
    layout.add (choice (id::lfo2Clock, "LFO 2 Clock",
                        { "Internal", "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4 Dotted", "1/4", "1/4 Triplet", "1/8 Dotted",
                          "1/8", "1/8 Triplet", "1/16", "1/32" },
                        static_cast<int> (defaults.lfo2Clock)));
    layout.add (slider (id::lfo2Rate, "LFO 2 Rate", static_cast<float> (defaults.lfo2Rate)));
    layout.add (choice (id::voices, "Voices", { "6", "8", "10", "12" }, 0));

    return layout;
}

JunoMosProcessor::JunoMosProcessor()
    : juce::AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "state", createLayout()),
      presets (PresetLibrary::defaultFolder())
{
    for (const auto& parameter : panelParameters())
        panelValues.push_back (state.getRawParameterValue (parameter.id));

    travels.resize (panelValues.size());

    playingValues = { state.getRawParameterValue (id::hold), state.getRawParameterValue (id::arpOn),
                      state.getRawParameterValue (id::arpMode), state.getRawParameterValue (id::arpRange),
                      state.getRawParameterValue (id::arpRate), state.getRawParameterValue (id::arpClock),
                      state.getRawParameterValue (id::arpGate), state.getRawParameterValue (id::voices) };

    rememberPreset (junomos::factoryPresets().front().name, true);
}

bool JunoMosProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    return output == juce::AudioChannelSet::mono() || output == juce::AudioChannelSet::stereo();
}

void JunoMosProcessor::prepareToPlay (double sampleRate, int)
{
    engine.prepare (sampleRate);
    readTravel();
    engine.setPatch (travellingPatch (1.0f));
    engine.setPerformance (readPerformance());
    setLatencySamples (engine.latency());
    pitchWheel.store (0.0f);
    modWheel.store (0.0f);
}

double JunoMosProcessor::getTailLengthSeconds() const
{
    return junomos::Engine::tailSeconds (static_cast<double> (state.getRawParameterValue (id::envRelease)->load()));
}

junomos::Patch JunoMosProcessor::readPatch() const noexcept
{
    junomos::Patch patch;
    const auto parameters = panelParameters();

    for (size_t i = 0; i < parameters.size(); ++i)
        parameters[i].set (patch, panelValues[i]->load (std::memory_order_relaxed));

    return patch;
}

bool JunoMosProcessor::readTravel() noexcept
{
    const auto parameters = panelParameters();
    bool travelling = false;

    for (size_t i = 0; i < parameters.size(); ++i)
    {
        auto& travel = travels[i];
        travel.from = travel.to;
        travel.to = panelValues[i]->load (std::memory_order_relaxed);

        // More than this in one block is a step, such as another preset or a
        // sequence of steps in the song: it has to be there for the first note.
        if (! parameters[i].slides || std::abs (travel.to - travel.from) > longestTravel)
            travel.from = travel.to;

        travelling = travelling || ! juce::exactlyEqual (travel.from, travel.to);
    }

    return travelling;
}

junomos::Patch JunoMosProcessor::travellingPatch (float progress) const noexcept
{
    junomos::Patch patch;
    const auto parameters = panelParameters();

    for (size_t i = 0; i < parameters.size(); ++i)
        parameters[i].set (patch, std::lerp (travels[i].from, travels[i].to, progress));

    return patch;
}

junomos::Performance JunoMosProcessor::readPerformance() const noexcept
{
    auto value = [this] (size_t index) { return playingValues[index]->load (std::memory_order_relaxed); };

    junomos::Performance playing;
    playing.hold = value (0) >= 0.5f;
    playing.arpeggio = value (1) >= 0.5f;

    // The choices are in the order of the enum.
    playing.arpMode = static_cast<junomos::ArpMode> (juce::roundToInt (value (2)));
    playing.arpRange = juce::roundToInt (value (3)) + 1;
    playing.arpRate = static_cast<double> (value (4));
    playing.arpGate = static_cast<double> (value (6));
    playing.voices = 6 + 2 * juce::roundToInt (value (7));

    // In the order of the parameter's choices.
    constexpr std::array clocks { junomos::ArpClock::internal, junomos::ArpClock::quarter, junomos::ArpClock::eighth,
                                  junomos::ArpClock::eighthTriplet, junomos::ArpClock::sixteenth,
                                  junomos::ArpClock::thirtySecond };
    playing.arpClock = clocks[static_cast<size_t> (juce::jlimit (0, static_cast<int> (clocks.size()) - 1,
                                                                 juce::roundToInt (value (5))))];
    return playing;
}

junomos::SongClock JunoMosProcessor::readSongClock() const
{
    junomos::SongClock clock;

    if (const auto* head = getPlayHead())
    {
        if (const auto position = head->getPosition())
        {
            if (const auto tempo = position->getBpm())
                clock.beatsPerMinute = *tempo;

            if (const auto beats = position->getPpqPosition(); beats.hasValue() && position->getIsPlaying())
            {
                clock.running = true;
                clock.beats = *beats;
            }
        }
    }

    return clock;
}

void JunoMosProcessor::rememberPreset (const juce::String& name, bool factory)
{
    state.state.setProperty (presetNameProperty, name, nullptr);
    state.state.setProperty (presetFactoryProperty, factory, nullptr);
}

void JunoMosProcessor::loadPreset (const Preset& preset)
{
    for (const auto& parameter : panelParameters())
        if (auto* ranged = state.getParameter (parameter.id))
            ranged->setValueNotifyingHost (ranged->convertTo0to1 (parameter.get (preset.patch)));

    rememberPreset (preset.name, preset.isFactory());
}

juce::Result JunoMosProcessor::savePreset (const juce::String& name, junomos::TagSet tags)
{
    const auto result = presets.save (name, tags, readPatch());

    if (result.wasOk())
        rememberPreset (name.trim(), false);

    return result;
}

juce::Result JunoMosProcessor::editPreset (const Preset& preset, const juce::String& name, junomos::TagSet tags)
{
    const auto* current = currentPreset();
    const bool inUse = current != nullptr && ! current->isFactory() && current->file == preset.file;
    const auto result = presets.update (preset, name, tags);

    if (result.wasOk() && inUse)
        rememberPreset (name.trim(), false);

    return result;
}

juce::Result JunoMosProcessor::deletePreset (const Preset& preset)
{
    return presets.remove (preset);
}

juce::String JunoMosProcessor::presetName() const
{
    return state.state.getProperty (presetNameProperty).toString();
}

const Preset* JunoMosProcessor::currentPreset() const
{
    return presets.find (presetName(), static_cast<bool> (state.state.getProperty (presetFactoryProperty, false)));
}

bool JunoMosProcessor::presetModified() const
{
    const auto* preset = currentPreset();

    if (preset == nullptr)
        return false;

    // Sliders move in steps of 0.01, and that is how a preset is written.
    const auto panel = readPatch();

    for (const auto& parameter : panelParameters())
        if (std::abs (parameter.get (panel) - parameter.get (preset->patch)) > 0.006f)
            return true;

    return false;
}

void JunoMosProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const bool travelling = readTravel();

    // A block without sound, or one in which nothing moves, has only the end.
    if (! travelling || numSamples == 0)
        engine.setPatch (travellingPatch (1.0f));

    engine.setPerformance (readPerformance());
    engine.setSongClock (readSongClock());

    const float panelLever = panelBend.load (std::memory_order_relaxed);
    const bool panelButton = panelLfoTrigger.load (std::memory_order_relaxed);
    engine.setBend (static_cast<double> (pitchWheel.load (std::memory_order_relaxed) + panelLever));
    engine.setModWheel (static_cast<double> (modWheel.load (std::memory_order_relaxed)));
    engine.setLfoTrigger (panelButton);

    int position = 0;

    // Up to a place in the block, with the sliders where they are by then.
    const auto renderUntil = [&] (int end)
    {
        while (position < end)
        {
            int next = end;

            if (travelling)
            {
                next = juce::jmin (end, (position / travelStep + 1) * travelStep);
                engine.setPatch (travellingPatch (static_cast<float> (next) / static_cast<float> (numSamples)));
            }

            render (buffer, position, next - position);
            position = next;
        }
    };

    // The block is rendered in stretches between the events, so each one
    // reaches the engine at its own sample.
    for (const auto metadata : midi)
    {
        renderUntil (juce::jmin (metadata.samplePosition, numSamples));

        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            engine.noteOn (message.getNoteNumber(), static_cast<double> (message.getFloatVelocity()));
        }
        else if (message.isNoteOff())
        {
            engine.noteOff (message.getNoteNumber());
        }
        else if (message.isAllSoundOff())
        {
            engine.allSoundOff();
        }
        else if (message.isAllNotesOff())
        {
            engine.allNotesOff();
        }
        else if (message.isSustainPedalOn() || message.isSustainPedalOff())
        {
            // The sustain pedal is the pedal in the instrument's HOLD jack.
            engine.setHoldPedal (message.isSustainPedalOn());
        }
        else if (message.isResetAllControllers())
        {
            // The wheels and the pedal go back to rest; the lever and the
            // buttons on the panel are the user's hand and stay as they are.
            engine.setHoldPedal (false);
            engine.setPressure (0.0);
            modWheel.store (0.0f, std::memory_order_relaxed);
            engine.setModWheel (0.0);
            pitchWheel.store (0.0f, std::memory_order_relaxed);
            engine.setBend (static_cast<double> (panelLever));
        }
        else if (message.isPitchWheel())
        {
            // The pitch wheel is the bender lever.
            const float bend = static_cast<float> (message.getPitchWheelValue() - 8192) / 8192.0f;
            pitchWheel.store (bend, std::memory_order_relaxed);
            engine.setBend (static_cast<double> (bend + panelLever));
        }
        else if (message.isChannelPressure())
        {
            engine.setPressure (message.getChannelPressureValue() / 127.0);
        }
        else if (message.isControllerOfType (1))
        {
            // The modulation wheel: vibrato, as deep as it is turned.
            const float turned = static_cast<float> (message.getControllerValue()) / 127.0f;
            modWheel.store (turned, std::memory_order_relaxed);
            engine.setModWheel (static_cast<double> (turned));
        }
    }

    renderUntil (numSamples);

    for (int channel = 2; channel < buffer.getNumChannels(); ++channel)
        buffer.clear (channel, 0, numSamples);
}

void JunoMosProcessor::render (juce::AudioBuffer<float>& buffer, int start, int count) noexcept
{
    auto* left = buffer.getWritePointer (0) + start;

    if (buffer.getNumChannels() > 1)
    {
        auto* right = buffer.getWritePointer (1) + start;
        engine.process (left, right, count);
        outputView.write (left, right, count);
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

        outputView.write (left, left, piece);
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

    if (xml == nullptr || ! xml->hasTagName (state.state.getType()))
        return;

    state.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new JunoMosProcessor();
}
