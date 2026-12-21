#pragma once

#include <optional>

#include <juce_core/juce_core.h>

/** How large the user last made the window, as a factor of the panel's own
    size. One number for every instance on this computer, kept in a file: a
    screen belongs to the computer and not to a song. Use it on the message
    thread. */
class WindowScale
{
public:
    /** Our own choice: under 0.7 the lettering of 10.5 pixels can no longer
        be read, and twice the size fills a 4K screen at 100 %. */
    static constexpr double smallest = 0.7;
    static constexpr double largest = 2.0;

    /** The file is only created when a size is remembered. */
    explicit WindowScale (juce::File file);

    /** JunoMos/Window.xml in the user's application data, beside the
        settings of the standalone. */
    static juce::File defaultFile();

    /** Keeps the size in another file from now on. */
    void setFile (juce::File newFile);

    /** The size remembered, held to smallest and largest, or nothing when
        there is no file or it does not hold a number. */
    std::optional<double> read() const;

    /** False when the file could not be written. */
    bool write (double scale) const;

private:
    juce::File file;
};
