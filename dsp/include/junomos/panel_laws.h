#pragma once

#include "junomos/math.h"

#include <cmath>

namespace junomos
{

/** What the sliders of the panel do along their travel, where that was read
    from an instrument and not from the Service Notes.

    The instrument is the JUNO-60 of the recordings by Andy Harman
    (github.com/pendragon-andyh/Juno60, read 2026-12-20): one take for each
    slider at 0, 2.5, 5, 7.5 and 10, the other controls at a plain setting.
    Every take and the model's render of the same panel were measured the
    same way (tools/against_instrument.py, docs/against-the-instrument.md).
    The sliders were set by hand, so each place is good to a few tenths of a
    unit; the ends are the slider's stops. */
namespace panel_laws
{
    /** Time to the top. A fit to the recorded rise gives 214 ms, 650 ms
        and 3.25 s at 5, 7.5 and 10. At 2.5 only the 10 to 90 % rise is
        reliable (24 ms, about 78 % of the time to the top). At 0 the take
        rises faster than it can be measured (under 2 ms). The specification
        says 1 ms there (Service Notes p. 1, 3 s at the other end); the 0.7 ms
        is read from the first waves of factory patch 72 on a recorded
        instrument (docs/factory-deepdive.md, "The filter is served in
        turns"). */
    inline constexpr SliderLaw attack { { 0.0007, 0.031, 0.214, 0.650, 3.25 } };

    inline double attackSeconds (double slider) noexcept { return attack.geometric (slider); }

    /** Twice the measured times to 10 % of the level, as the VCA gives it
        (levels::vcaOpens). D and R reach separate inputs on the IR3R01
        (p. 9, R52 and R53). The fast ends come from the slopes of the dry
        pulse above 2.5 kHz (docs/against-the-instrument.md). */
    inline constexpr SliderLaw decay { { 0.0027, 0.128, 1.3, 5.82, 22.8 } };
    inline constexpr SliderLaw release { { 0.0030, 0.124, 1.28, 4.24, 22.6 } };

    inline double decaySeconds (double slider) noexcept { return decay.geometric (slider); }
    inline double releaseSeconds (double slider) noexcept { return release.geometric (slider); }

    /** How far PWM narrows the pulse, as a part of the cycle. Items 9-1 and
        9-2 of the notes give the ends: a square at 0, 95 % one way at 10.
        In between the takes read 45.0 %, 30.7 % and 17.4 % at 2.5, 5 and
        7.5 (and 5.3 % at 10), as the part of the time the pulse spends
        above its middle: the slider does little at first. */
    inline constexpr SliderLaw pulseNarrowing { { 0.0, 0.05, 0.193, 0.326, 0.45 } };

    /** RES, as the slider's place on a straight scale of the resonance
        amplifier's current. At 7.5 and 10 the takes are the model's at the
        same setting to within 0.3 dB; at 2.5 and 5 they are the model's at
        0.9 and 4.05: the slider starts slowly. The least certain of these laws:
        the peak's height also depends on where the cutoff sat, which had to
        be found from the same takes. */
    inline constexpr SliderLaw resonance { { 0.0, 0.9, 4.05, 7.5, 10.0 } };

    /** Where a slider stands in the instrument's memory, as a part of its
        full scale. A slider reaches both ends of the memory before its
        stops. On the cassette of the factory patches (decoded 2026-12-21,
        docs/factory-deepdive.md) FREQ, RES, ENV, KYBD, SUSTAIN and the LFO's
        depths hold 28 to 30 of the 255 counts for each unit of the chart in
        the Owner's Manual, FREQ 28.6, with 5 in the middle: empty at 0.54,
        full at 9.46. The envelope's times and the LFO's RATE and DELAY run
        another course and are not meant here. */
    inline constexpr double memoryEmptyAt = 0.54;
    inline constexpr double memoryFullAt = 9.46;

    inline constexpr double memory (double slider) noexcept
    {
        const double held = (slider - memoryEmptyAt) / (memoryFullAt - memoryEmptyAt);
        return held < 0.0 ? 0.0 : (held > 1.0 ? 1.0 : held);
    }

    /** FREQ does nothing more beyond the ends of the memory. In between it
        is straight (vcf_panel in voice.h). */
    inline constexpr double filterFrequency (double slider) noexcept
    {
        return slider < memoryEmptyAt ? memoryEmptyAt : (slider > memoryFullAt ? memoryFullAt : slider);
    }

    /** KYBD: the part of the key voltage that reaches the filter, straight
        in the memory. On the dry takes (see the top of this file) the
        cutoff under A4 rises 0.20, 0.33, 0.55 and 0.72 octave at 2.5, 5,
        7.5 and 10; this gives 0.16, 0.38, 0.59 and 0.75. */
    inline constexpr double keyFollow (double slider) noexcept { return memory (slider); }

    /** The place in the memory where the depths of ENV and LFO begin. Both
        are the control current of an amplifier behind a transistor with its
        base at ground (panel board A, PDF p. 23: TR36 for ENV, TR34 for the
        LFO on the cutoff), which passes nothing until the slider's voltage
        has opened it. Where that is was measured, see lfoDepth. */
    inline constexpr double depthStart = 20.0 / 255.0;

    /** ENV in the VCF section: the part of its full depth the envelope has.
        Nothing up to depthStart (1.24 on the panel) and straight from there
        to the top. Read from recordings of the factory patches on two
        instruments (2026-12-21, docs/factory-deepdive.md), with the
        envelope bent as in vcf_panel::bentEnvelope: over the 36 patches
        with ENV up that are more than a click, a line that starts at 19 to
        23 counts fits best, and one with a knee in it no better. */
    inline constexpr double filterEnvelope (double slider) noexcept
    {
        const double held = memory (slider);
        return held <= depthStart ? 0.0 : (held - depthStart) / (1.0 - depthStart);
    }

    /** DCO on the bender panel: how far the lever at full moves the pitch.
        Item 3 of the notes trims 700 cents at 10. With the slider at 5 the
        takes read 124 cents down and 152 up where 10 gave 749 and 758: 0.18
        of the full bend half way, which a power of 2.45 gives. One place
        measured, so the shape in between is a guess. */
    inline constexpr double bendCentsAtTen = 700.0;
    inline constexpr double bendPower = 2.45;

    inline double bendCents (double slider) noexcept
    {
        return bendCentsAtTen * std::pow ((slider < 0.0 ? 0.0 : slider) / 10.0, bendPower);
    }

    /** LFO in the DCO and in the VCF section: how much of its full depth
        the LFO has along the slider. Nothing at first, then straight to the
        middle, and straight from there to the full depth.

        The middle and the top are the dry takes (see the top of this file):
        on the pitch 97 cents each way at 5 and 228 at 10, 0.43 half way; on
        the cutoff, read by hand from how far it moves, 2.6 octaves from end
        to end at 5 where a straight slider gave 3.3, which is 0.39.

        The bottom is another instrument, in recordings of the factory
        patches whose places are known from the cassette (2026-12-21,
        docs/factory-deepdive.md): late in long notes the pitch swings 1.8
        cents each way with DCO LFO at 23 counts of the memory, 4.4 to 4.9
        at 25, 10 at 31 and 17.7 to 20 at 39, and the singing filter of
        patch 74 moves 22 cents each way with VCF LFO at 22 counts. As parts
        of the full depth: 0.008, 0.02, 0.044, 0.08 and 0.006. A straight
        line from nothing at 20 counts (1.24 on the panel) to the 0.41 of
        the middle gives 0.011, 0.019, 0.042, 0.072 and 0.008. The square
        that stood here before had 0.030 and 0.033 at 23 and 25 counts: two
        to four times too deep for a gentle vibrato. The full depths are in
        engine.cpp. */
    inline constexpr double lfoDepthHalfWay = 0.41;

    inline constexpr double lfoDepth (double slider) noexcept
    {
        const double held = memory (slider);

        if (held >= 0.5)
            return lfoDepthHalfWay + (1.0 - lfoDepthHalfWay) * (held - 0.5) / 0.5;

        return held <= depthStart ? 0.0 : lfoDepthHalfWay * (held - depthStart) / (0.5 - depthStart);
    }
}

} // namespace junomos
