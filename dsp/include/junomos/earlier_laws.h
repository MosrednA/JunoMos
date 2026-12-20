#pragma once

#include "junomos/patch.h"

namespace junomos
{

/** The builds up to 2026-12-20 took most sliders as straight or evenly
    exponential between the ends the Service Notes give. Since the comparison
    with recordings of an instrument (docs/against-the-instrument.md) they
    follow what was measured: see panel_laws.h, lfo.h, output.h and voice.h.

    This turns a patch made with the first laws into the patch that sounds
    the same now: every slider whose law changed is moved to where it gives
    what it gave before. NOISE is left where it was: its colour changed, and
    no setting brings the old one back. */
Patch fromFirstLaws (const Patch& first) noexcept;

} // namespace junomos
