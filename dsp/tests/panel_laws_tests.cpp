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
    // Fit to the rising part of the recording, before the decay lowers
    // the measured peak. Check the actual curve as well as its duration.
    const double target = Envelope::attackTarget;
    const double riseOfAttack = std::log ((target - 0.1) / (target - 0.9)) / std::log (target / (target - 1.0));

    CHECK (within (panel_laws::attackSeconds (2.5) * riseOfAttack, 0.024, 0.02));
    CHECK (within (panel_laws::attackSeconds (5.0) * riseOfAttack, 0.168, 0.02));
    CHECK (within (panel_laws::attackSeconds (7.5) * riseOfAttack, 0.509, 0.02));
    CHECK (within (panel_laws::attackSeconds (10.0) * riseOfAttack, 2.546, 0.02));

    // Fall to 10 % on the separate dry D and R takes.
    CHECK (within (panel_laws::decaySeconds (5.0) / 2.0, 0.65, 0.01));
    CHECK (within (panel_laws::releaseSeconds (5.0) / 2.0, 0.64, 0.01));
    CHECK (within (panel_laws::decaySeconds (7.5) / 2.0, 2.91, 0.01));
    CHECK (within (panel_laws::releaseSeconds (7.5) / 2.0, 2.12, 0.01));
    CHECK (within (panel_laws::decaySeconds (10.0) / 2.0, 11.4, 0.01));
    CHECK (within (panel_laws::releaseSeconds (10.0) / 2.0, 11.3, 0.01));

    CHECK (panel_laws::attackSeconds (0.0) == 0.0007);
    CHECK (panel_laws::decaySeconds (0.0) == 0.0027);
    CHECK (panel_laws::releaseSeconds (0.0) == 0.0030);

    for (double slider = 0.0; slider < 10.0; slider += 0.25)
    {
        CHECK (panel_laws::attackSeconds (slider + 0.25) > panel_laws::attackSeconds (slider));
        CHECK (panel_laws::decaySeconds (slider + 0.25) > panel_laws::decaySeconds (slider));
        CHECK (panel_laws::releaseSeconds (slider + 0.25) > panel_laws::releaseSeconds (slider));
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

TEST_CASE ("the LFO's depth sliders start late and end at the notes' depth", "[laws]")
{
    CHECK (panel_laws::lfoDepth (0.0) == 0.0);
    CHECK (panel_laws::lfoDepth (1.2) == 0.0);
    CHECK (panel_laws::lfoDepth (10.0) == Catch::Approx (1.0));
    CHECK (panel_laws::lfoDepth (12.0) == Catch::Approx (1.0));

    // The dry instrument, as a part of the full depth: the pitch and the
    // cutoff at 5.
    CHECK (within (panel_laws::lfoDepth (5.0), 0.425, 0.05));
    CHECK (within (panel_laws::lfoDepth (5.0), 0.39, 0.06));

    // The cutoff at 2.5 and 7.5 on the same instrument, read by hand: 0.7
    // to 0.9 and 4.5 of the 6.6 octaves from end to end.
    CHECK (panel_laws::lfoDepth (2.5) > 0.10);
    CHECK (panel_laws::lfoDepth (2.5) < 0.14);
    CHECK (within (panel_laws::lfoDepth (7.5), 0.69, 0.08));

    // The instrument of the factory patches, at the cassette's counts.
    const auto atCount = [] (double count) { return panel_laws::lfoDepth (5.0 + (count - 127.5) / 28.6); };
    CHECK (within (atCount (25.0), 0.020, 0.10));
    CHECK (within (atCount (31.0), 0.044, 0.10));
    CHECK (within (atCount (39.0), 0.078, 0.10));
    CHECK (atCount (23.0) < 0.012);
    CHECK (atCount (22.0) < 0.009);

    // No step and no bend the wrong way where the two parts meet.
    for (double slider = 1.3; slider < 9.4; slider += 0.05)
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

TEST_CASE ("the filter's sliders reach the ends of the memory before their stops", "[laws]")
{
    CHECK (panel_laws::memory (0.0) == 0.0);
    CHECK (panel_laws::memory (0.5) == 0.0);
    CHECK (panel_laws::memory (9.5) == 1.0);
    CHECK (panel_laws::memory (10.0) == 1.0);
    CHECK (std::abs (panel_laws::memory (5.0) - 0.5) < 1.0e-12);

    // 28.6 of the 255 counts for each unit.
    CHECK (within (255.0 * (panel_laws::memory (6.0) - panel_laws::memory (5.0)), 28.6, 0.002));

    CHECK (panel_laws::filterFrequency (0.0) == panel_laws::memoryEmptyAt);
    CHECK (panel_laws::filterFrequency (10.0) == panel_laws::memoryFullAt);
    CHECK (panel_laws::filterFrequency (4.2) == 4.2);

    CHECK (panel_laws::keyFollow (0.0) == 0.0);
    CHECK (panel_laws::keyFollow (10.0) == 1.0);
    CHECK (std::abs (panel_laws::keyFollow (5.0) - 0.5) < 1.0e-12);
}

TEST_CASE ("VCF ENV starts where the LFO's depths do and is straight from there", "[laws]")
{
    CHECK (panel_laws::filterEnvelope (0.0) == 0.0);
    CHECK (panel_laws::filterEnvelope (1.2) == 0.0);
    CHECK (panel_laws::lfoDepth (1.2) == 0.0);
    CHECK (panel_laws::filterEnvelope (1.3) > 0.0);
    CHECK (panel_laws::lfoDepth (1.3) > 0.0);
    CHECK (panel_laws::filterEnvelope (10.0) == 1.0);

    // Half way from the first count that does something to the last.
    const double middle = 5.0 + ((20.0 + 255.0) / 2.0 - 127.5) / 28.6;
    CHECK (within (panel_laws::filterEnvelope (middle), 0.5, 0.002));
}
