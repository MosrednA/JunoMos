#include "junomos/lfo.h"
#include "junomos/math.h"
#include "junomos/output.h"
#include "junomos/panel_laws.h"
#include "junomos/voice.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>

using namespace junomos;

namespace
{
    bool within (double value, double wanted, double part)
    {
        return std::abs (value / wanted - 1.0) < part;
    }
}

TEST_CASE ("a slider's law passes through its five places", "[laws]")
{
    constexpr SliderLaw law { { 1.0, 2.0, 8.0, 16.0, 64.0 } };

    for (int place = 0; place < 5; ++place)
    {
        CHECK (std::abs (law.straight (2.5 * place) - law.at[place]) < 1.0e-12);
        CHECK (std::abs (law.geometric (2.5 * place) - law.at[place]) < 1.0e-9);
    }

    // Half way between two places: the mean, or the geometric mean.
    CHECK (std::abs (law.straight (3.75) - 5.0) < 1.0e-12);
    CHECK (std::abs (law.geometric (3.75) - 4.0) < 1.0e-9);

    // Past the stops it stays at the stop.
    CHECK (law.straight (-1.0) == 1.0);
    CHECK (law.geometric (12.0) == 64.0);
}

TEST_CASE ("the envelope's sliders give the times of the recorded instrument", "[laws]")
{
    // The attack covers 10 % to 90 % in ln (1.15 / 0.35) of its 1.609 time
    // constants; decay and release reach 10 % in half the time to 1 %.
    const double riseOfAttack = std::log (1.15 / 0.35) / std::log (5.0);

    CHECK (within (panel_laws::attackSeconds (2.5) * riseOfAttack, 0.024, 0.02));
    CHECK (within (panel_laws::attackSeconds (5.0) * riseOfAttack, 0.156, 0.02));
    CHECK (within (panel_laws::attackSeconds (7.5) * riseOfAttack, 0.487, 0.02));
    CHECK (within (panel_laws::attackSeconds (10.0) * riseOfAttack, 2.49, 0.02));

    // Between what the decay and what the release measured.
    CHECK (panel_laws::decaySeconds (5.0) / 2.0 > 0.635);
    CHECK (panel_laws::decaySeconds (5.0) / 2.0 < 0.647);
    CHECK (panel_laws::decaySeconds (10.0) / 2.0 > 10.7);
    CHECK (panel_laws::decaySeconds (10.0) / 2.0 < 11.5);

    // The fast ends are the specification's.
    CHECK (panel_laws::attackSeconds (0.0) == 0.001);
    CHECK (panel_laws::decaySeconds (0.0) == 0.002);

    for (double slider = 0.0; slider < 10.0; slider += 0.25)
    {
        CHECK (panel_laws::attackSeconds (slider + 0.25) > panel_laws::attackSeconds (slider));
        CHECK (panel_laws::decaySeconds (slider + 0.25) > panel_laws::decaySeconds (slider));
    }
}

TEST_CASE ("items 9-1, 9-2 and 3 still hold at the ends of PWM and BEND", "[laws]")
{
    CHECK (panel_laws::pulseNarrowing.straight (0.0) == 0.0);
    CHECK (panel_laws::pulseNarrowing.straight (10.0) == 0.45);
    CHECK (std::abs (0.5 - panel_laws::pulseNarrowing.straight (5.0) - 0.307) < 0.001);

    CHECK (panel_laws::bendCents (0.0) == 0.0);
    CHECK (std::abs (panel_laws::bendCents (10.0) - 700.0) < 1.0e-9);
    CHECK (within (panel_laws::bendCents (5.0) / 700.0, 0.18, 0.03));
}

TEST_CASE ("the LFO's depth sliders start slowly and end at the notes' depth", "[laws]")
{
    CHECK (panel_laws::lfoDepth (0.0) == 0.0);
    CHECK (panel_laws::lfoDepth (10.0) == Catch::Approx (1.0));
    CHECK (panel_laws::lfoDepth (12.0) == Catch::Approx (1.0));

    // What two instruments read, as a part of the full depth: the pitch at
    // 1.5, 2 and 5, the cutoff at 2.5, 5 and 7.5.
    CHECK (within (panel_laws::lfoDepth (5.0), 0.425, 0.05));
    CHECK (within (panel_laws::lfoDepth (5.0), 0.39, 0.06));
    CHECK (within (panel_laws::lfoDepth (2.5), 0.10, 0.05));
    CHECK (within (panel_laws::lfoDepth (7.5), 0.69, 0.05));
    CHECK (panel_laws::lfoDepth (2.0) < 0.5 * 0.2);
    CHECK (panel_laws::lfoDepth (1.5) < 0.3 * 0.15);

    // No step and no bend the wrong way where the two parts meet.
    for (double slider = 0.0; slider < 10.0; slider += 0.05)
        CHECK (panel_laws::lfoDepth (slider + 0.05) > panel_laws::lfoDepth (slider));

    CHECK (panel_laws::lfoDepth (5.001) - panel_laws::lfoDepth (4.999) < 0.001);
}

TEST_CASE ("RES starts slowly and ends where it did", "[laws]")
{
    CHECK (panel_laws::resonance.straight (0.0) == 0.0);
    CHECK (panel_laws::resonance.straight (2.5) < 1.0);
    CHECK (panel_laws::resonance.straight (7.5) == 7.5);
    CHECK (panel_laws::resonance.straight (10.0) == 10.0);
}
