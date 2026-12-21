// Renders the panel to a PNG without a host, so its look can be checked from
// the command line, and works the presets the way a user would on the way
// there (docs/panel.md).
//
//   JunoMos_snapshot <out.png> [scale] [--presets <folder>] [--window <size>] [step ...]
//
// The steps are carried out in the order given, a moment apart, and the
// picture is taken after the last one:
//
//   parameterId=value   sets a control. Values are in the parameter's own
//                       unit: 0 to 10 for a slider, 0 or 1 for a button, the
//                       index of the choice for a switch.
//   --load <name>       loads a preset behind the editor's back, as a host
//                       restoring its state does
//   --click <id>        clicks the button with this component id; it has to
//                       be visible and switched on
//   --hover <id>        holds the mouse over the "?" of a section, which
//                       shows its explanation (help:dco, help:vcfExtras, ...)
//   --play <keys>       holds keys (48,55,60) down from here on, so that the
//                       wave and the meter have something to show
//   --wheels <p>,<m>    turns the pitch wheel (-1 to 1) and the modulation
//                       wheel (0 to 1) over MIDI
//   --list <id>         opens the list of a drop-down (lfo2Target, ...); the
//                       picture is then of the list alone, as the last step
//   --type <text>       writes into the name field
//   --key <name>        presses up, down, return or escape
//   --ids               prints the preset in use and what can be clicked now
//
// The user's presets are kept in the folder given with --presets. Without it
// they are in a folder that is thrown away afterwards, so the tool never
// touches the real one in Documents.
//
// The window opens at the panel's own size, or at the size given with
// --window (0.7 to 2) as if the user had left it there: the size remembered
// on this computer is neither read nor changed.

#include <juce_audio_utils/juce_audio_utils.h>

#include <cstdio>
#include <vector>

#include "../../Processor.h"
#include "../Help.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
    constexpr int playRate = 48000;
    constexpr int playBlock = 512;
    constexpr int stepMilliseconds = 150; // longer than the editor takes to notice a change and a click takes to show

    struct Step
    {
        juce::String kind; // "set" or the option without its dashes
        juce::String argument;
    };

    bool setParameter (juce::AudioProcessor& processor, const juce::String& id, float value)
    {
        for (auto* parameter : processor.getParameters())
        {
            if (auto* ranged = dynamic_cast<juce::RangedAudioParameter*> (parameter); ranged != nullptr && ranged->getParameterID() == id)
            {
                ranged->setValueNotifyingHost (ranged->convertTo0to1 (value));
                return true;
            }
        }

        return false;
    }

    bool writePng (const juce::Image& image, const juce::File& file)
    {
        file.deleteFile();
        juce::FileOutputStream stream (file);
        return stream.openedOk() && juce::PNGImageFormat().writeImageToStream (image, stream);
    }

    /** Everything in the picture that has a component id, parents before
        children. The component asked about counts as shown: the editor is in
        no window here. */
    void collectShown (juce::Component& component, std::vector<juce::Component*>& found)
    {
        if (component.getComponentID().isNotEmpty())
            found.push_back (&component);

        for (auto* child : component.getChildren())
            if (child->isVisible())
                collectShown (*child, found);
    }

    juce::Component* findShown (juce::Component& root, const juce::String& id)
    {
        std::vector<juce::Component*> shown;
        collectShown (root, shown);

        for (auto* component : shown)
            if (component->getComponentID() == id)
                return component;

        return nullptr;
    }

    /** Carries the steps out one by one on the message thread, with time in
        between for timers and clicks to do their work, then stops the loop. */
    class Script : private juce::Timer
    {
    public:
        Script (JunoMosProcessor& processorToUse, juce::Component& editorToUse, std::vector<Step> stepsToRun)
            : processor (processorToUse),
              editor (editorToUse),
              steps (std::move (stepsToRun))
        {
            startTimer (stepMilliseconds);
        }

        bool succeeded() const { return problem.isEmpty(); }
        const juce::String& whatWentWrong() const { return problem; }

    private:
        void timerCallback() override
        {
            if (playing)
                sound (juce::MidiBuffer());

            if (next < steps.size())
                problem = run (steps[next++]);

            if (next == steps.size() || problem.isNotEmpty())
            {
                // Once more round the clock, so that the last step has shown.
                if (! lastWait && problem.isEmpty())
                {
                    lastWait = true;
                    return;
                }

                stopTimer();
                juce::MessageManager::getInstance()->stopDispatchLoop();
            }
        }

        /** Returns what went wrong, or nothing. */
        juce::String run (const Step& step)
        {
            if (step.kind == "set")
            {
                const auto id = step.argument.upToFirstOccurrenceOf ("=", false, false);
                const auto value = step.argument.fromFirstOccurrenceOf ("=", false, false).getFloatValue();
                return setParameter (processor, id, value) ? juce::String() : "unknown parameter: " + id;
            }

            if (step.kind == "load")
            {
                const auto* own = processor.presets.find (step.argument, false);
                const auto* preset = own != nullptr ? own : processor.presets.find (step.argument, true);

                if (preset == nullptr)
                    return "no preset called " + step.argument;

                processor.loadPreset (*preset);
                return {};
            }

            if (step.kind == "click")
            {
                auto* button = dynamic_cast<juce::Button*> (findShown (editor, step.argument));

                if (button == nullptr)
                    return "nothing to click with the id " + step.argument;

                if (! button->isEnabled())
                    return step.argument + " is switched off";

                button->triggerClick();
                return {};
            }

            if (step.kind == "hover")
            {
                auto* mark = dynamic_cast<panel::HelpMark*> (findShown (editor, step.argument));

                if (mark == nullptr)
                    return "no help mark with the id " + step.argument;

                mark->hover (true);
                return {};
            }

            if (step.kind == "play")
            {
                juce::MidiBuffer keys;

                for (const auto& key : juce::StringArray::fromTokens (step.argument, ",", {}))
                    keys.addEvent (juce::MidiMessage::noteOn (1, key.getIntValue(), 1.0f), 0);

                sound (keys);
                return {};
            }

            if (step.kind == "wheels")
            {
                const auto positions = juce::StringArray::fromTokens (step.argument, ",", {});

                if (positions.size() != 2)
                    return "--wheels needs the pitch wheel and the modulation wheel, as in 0.5,0.7";

                juce::MidiBuffer wheels;
                wheels.addEvent (juce::MidiMessage::pitchWheel (1, juce::jlimit (0, 16383, 8192 + juce::roundToInt (8192.0f * positions[0].getFloatValue()))), 0);
                wheels.addEvent (juce::MidiMessage::controllerEvent (1, 1, juce::jlimit (0, 127, juce::roundToInt (127.0f * positions[1].getFloatValue()))), 0);
                sound (wheels);
                return {};
            }

            if (step.kind == "list")
            {
                auto* box = dynamic_cast<juce::ComboBox*> (findShown (editor, step.argument));

                if (box == nullptr)
                    return "no drop-down with the id " + step.argument;

                box->showPopup();
                return {};
            }

            if (step.kind == "type")
            {
                auto* field = dynamic_cast<juce::TextEditor*> (findShown (editor, "presetName"));

                if (field == nullptr)
                    return "no name is being asked for";

                field->setText (step.argument, true);
                return {};
            }

            if (step.kind == "key")
            {
                const int code = step.argument == "up"       ? juce::KeyPress::upKey
                                 : step.argument == "down"   ? juce::KeyPress::downKey
                                 : step.argument == "return" ? juce::KeyPress::returnKey
                                 : step.argument == "escape" ? juce::KeyPress::escapeKey
                                                             : 0;

                if (code == 0)
                    return "unknown key: " + step.argument;

                // To the name field when one is open, else to the editor, and
                // on to the parents until one of them takes it.
                juce::Component* target = findShown (editor, "presetName");

                for (target = target != nullptr ? target : &editor; target != nullptr; target = target->getParentComponent())
                    if (target->keyPressed (juce::KeyPress (code)))
                        break;

                return {};
            }

            if (step.kind == "ids")
            {
                printState();
                return {};
            }

            return "unknown step: --" + step.kind;
        }

        /** The sound of one step's time, with this MIDI at its start; the
            first call sets the instrument going. */
        void sound (juce::MidiBuffer midi)
        {
            if (! playing)
            {
                processor.setRateAndBufferSizeDetails (playRate, playBlock);
                processor.prepareToPlay (playRate, playBlock);
                playing = true;
            }

            juce::AudioBuffer<float> buffer (2, playBlock);

            for (int done = 0; done < playRate * stepMilliseconds / 1000; done += playBlock)
            {
                processor.processBlock (buffer, midi);
                midi.clear();
            }
        }

        void printState() const
        {
            const auto* preset = processor.currentPreset();

            std::printf ("in use: %s (%s%s)\n", processor.presetName().toRawUTF8(),
                         preset == nullptr ? "not a preset" : preset->isFactory() ? "factory" : "user",
                         processor.presetModified() ? ", edited" : "");

            std::vector<juce::Component*> shown;
            collectShown (editor, shown);

            for (const auto* component : shown)
            {
                const auto* button = dynamic_cast<const juce::Button*> (component);

                std::printf ("  %s%s%s\n", component->getComponentID().toRawUTF8(),
                             button != nullptr && button->getToggleState() ? "  [on]" : "",
                             component->isEnabled() ? "" : "  [off]");
            }
        }

        JunoMosProcessor& processor;
        juce::Component& editor;
        std::vector<Step> steps;
        size_t next = 0;
        bool lastWait = false;
        bool playing = false;
        juce::String problem;
    };
}

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        std::fputs ("usage: JunoMos_snapshot <out.png> [scale] [--presets <folder>] [--window <size>] [parameterId=value] [--load <name>]\n"
                    "                        [--click <id>] [--hover <id>] [--play <keys>] [--wheels <pitch>,<mod>] [--list <id>] [--type <text>] [--key up|down|return|escape] [--ids]\n",
                    stderr);
        return 2;
    }

    const auto workingDirectory = juce::File::getCurrentWorkingDirectory();
    juce::File presetFolder;
    std::vector<Step> steps;
    float scale = 1.0f;
    double windowSize = 1.0;

    for (int i = 2; i < argc; ++i)
    {
        const auto argument = juce::String::fromUTF8 (argv[i]);

        if (argument == "--ids")
        {
            steps.push_back ({ "ids", {} });
        }
        else if (argument.startsWith ("--"))
        {
            if (++i == argc)
            {
                std::fprintf (stderr, "%s needs a value\n", argument.toRawUTF8());
                return 2;
            }

            const auto value = juce::String::fromUTF8 (argv[i]);

            if (argument == "--presets")
                presetFolder = workingDirectory.getChildFile (value);
            else if (argument == "--window")
                windowSize = value.getDoubleValue();
            else
                steps.push_back ({ argument.substring (2), value });
        }
        else if (argument.containsChar ('='))
        {
            steps.push_back ({ "set", argument });
        }
        else
        {
            scale = argument.getFloatValue();
        }
    }

    juce::ScopedJuceInitialiser_GUI gui;

    const bool throwAway = presetFolder == juce::File();

    if (throwAway)
        presetFolder = juce::File::getSpecialLocation (juce::File::tempDirectory)
                           .getChildFile ("JunoMos_snapshot_" + juce::String::toHexString (juce::Random::getSystemRandom().nextInt64()));

    const auto windowFile = juce::File::createTempFile ("JunoMos_snapshot_window.xml");
    int status = 0;

    {
        std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
        auto& synth = dynamic_cast<JunoMosProcessor&> (*processor);
        synth.presets.setFolder (presetFolder);
        synth.windowScale.setFile (windowFile);
        synth.windowScale.write (windowSize);

        std::unique_ptr<juce::AudioProcessorEditor> editor (processor->createEditorIfNeeded());
        Script script (synth, *editor, std::move (steps));
        juce::MessageManager::getInstance()->runDispatchLoop();

        const auto file = workingDirectory.getChildFile (juce::String::fromUTF8 (argv[1]));

        // The editor is in no window here, so the only one is an open list.
        auto& desktop = juce::Desktop::getInstance();
        juce::Component& shown = desktop.getNumComponents() > 0 ? *desktop.getComponent (0) : *editor;
        const auto image = shown.createComponentSnapshot (shown.getLocalBounds(), false, scale);

        if (! script.succeeded())
        {
            std::fprintf (stderr, "%s\n", script.whatWentWrong().toRawUTF8());
            status = 2;
        }
        else if (! writePng (image, file))
        {
            std::fprintf (stderr, "could not write %s\n", file.getFullPathName().toRawUTF8());
            status = 1;
        }
        else
        {
            std::printf ("%s  %d x %d\n", file.getFullPathName().toRawUTF8(), image.getWidth(), image.getHeight());
        }
    }

    if (throwAway)
        presetFolder.deleteRecursively();

    windowFile.deleteFile();

    return status;
}
