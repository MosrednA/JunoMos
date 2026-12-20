// Renders the panel to a PNG without a host, so its look can be checked from
// the command line (docs/panel.md).
//
//   JunoMos_snapshot <out.png> [scale] [parameterId=value ...]
//
// Values are in the parameter's own unit: 0 to 10 for a slider, 0 or 1 for a
// button, the index of the choice for a switch.

#include <juce_audio_utils/juce_audio_utils.h>

#include <cstdio>

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter();

namespace
{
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
}

int main (int argc, char* argv[])
{
    if (argc < 2)
    {
        std::fputs ("usage: JunoMos_snapshot <out.png> [scale] [parameterId=value ...]\n", stderr);
        return 2;
    }

    juce::ScopedJuceInitialiser_GUI gui;
    std::unique_ptr<juce::AudioProcessor> processor (createPluginFilter());
    float scale = 1.0f;

    for (int i = 2; i < argc; ++i)
    {
        const juce::String argument (argv[i]);

        if (! argument.containsChar ('='))
        {
            scale = argument.getFloatValue();
            continue;
        }

        const auto id = argument.upToFirstOccurrenceOf ("=", false, false);

        if (! setParameter (*processor, id, argument.fromFirstOccurrenceOf ("=", false, false).getFloatValue()))
        {
            std::fprintf (stderr, "unknown parameter: %s\n", id.toRawUTF8());
            return 2;
        }
    }

    std::unique_ptr<juce::AudioProcessorEditor> editor (processor->createEditorIfNeeded());
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (juce::String (argv[1]));
    const auto image = editor->createComponentSnapshot (editor->getLocalBounds(), false, scale);

    if (! writePng (image, file))
    {
        std::fprintf (stderr, "could not write %s\n", file.getFullPathName().toRawUTF8());
        return 1;
    }

    std::printf ("%s  %d x %d\n", file.getFullPathName().toRawUTF8(), image.getWidth(), image.getHeight());
    return 0;
}
