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
    /** How long the attack takes to reach the top. Measured as the rise from
        10 % to 90 % of the level: 24 ms, 156 ms, 487 ms and 2.49 s at 2.5,
        5, 7.5 and 10. The envelope here covers that stretch in 0.74 of its
        attack (see Envelope::attackTarget), which gives these. At 0 the take
        rises faster than it can be measured (under 2 ms); the 1 ms is the
        specification's (Service Notes p. 1), whose other end says 3 s. */
    inline constexpr SliderLaw attack { { 0.001, 0.0325, 0.211, 0.659, 3.37 } };

    inline double attackSeconds (double slider) noexcept { return attack.geometric (slider); }

    /** How long decay and release take to come down to 1 % of where they
        started: twice the time to 10 %, which measured 64 ms, 0.65 s, 2.9 s
        and 11.4 s for the decay and 62 ms, 0.64 s, 2.1 s and 10.7 s for the
        release at 2.5, 5, 7.5 and 10. The two share a law here, so each
        place is the mean of both. The specification's 2 ms to 12 s (p. 1)
        gives the 2 ms at 0, which is too fast to measure, and its 12 s fits
        the time to 10 %. */
    inline constexpr SliderLaw decay { { 0.002, 0.126, 1.28, 4.91, 22.1 } };

    inline double decaySeconds (double slider) noexcept { return decay.geometric (slider); }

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
        the LFO has along the slider. Both sliders start slowly and are
        straight from the middle on.

        On the pitch the takes read 97 cents each way at 5 and 228 at 10:
        0.43 half way. On the cutoff, read by hand from how far it moves:
        0.7, 2.6 and 4.5 octaves from end to end at 2.5, 5 and 7.5 where
        straight sliders gave 1.7, 3.3 and 4.9, which is 0.10, 0.39 and
        0.69 of the full depth. Under the middle a second instrument, in
        recordings of the factory patches (synthmania.com, read
        2026-12-21), swings 12 cents each way with DCO LFO at 2 and about
        6 at 1.5, where a straight slider would give 46 and 34 of the 228.

        A square up to the middle and a straight line from there passes
        all of these within what a slider set by hand allows: 0.04, 0.07,
        0.10, 0.41, 0.71 at 1.5, 2, 2.5, 5 and 7.5. The full depths are in
        engine.cpp. */
    inline constexpr double lfoDepthHalfWay = 0.41;

    inline constexpr double lfoDepth (double slider) noexcept
    {
        const double halves = (slider < 0.0 ? 0.0 : (slider > 10.0 ? 10.0 : slider)) / 5.0;
        return halves <= 1.0 ? lfoDepthHalfWay * halves * halves
                             : lfoDepthHalfWay + (1.0 - lfoDepthHalfWay) * (halves - 1.0);
    }
}

} // namespace junomos
