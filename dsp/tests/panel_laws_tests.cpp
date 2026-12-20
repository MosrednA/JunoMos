#include "junomos/earlier_laws.h"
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

    // The laws of the builds up to 2026-12-20, written out again here so
    // that the conversion is checked against something it does not use.
    double firstAttack (double slider) { return 0.001 * std::pow (3000.0, slider / 10.0); }
    double firstDecay (double slider) { return 0.002 * std::pow (6000.0, slider / 10.0); }
    double firstLfoHz (double slider) { return 0.3 + 21.7 * slider / 10.0; }
    double firstDelaySpeed (double slider) { return std::pow (1000.0, (10.0 - slider) / 10.0); }

    double firstLevel (double slider)
    {
        return 1.0 / (1.0 + std::exp ((15.0 * 39.0 / 150.0 - 1.3 * slider) * 22.0 / 2222.0 / 0.02585));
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

TEST_CASE ("RES starts slowly and ends where it did", "[laws]")
{
    CHECK (panel_laws::resonance.straight (0.0) == 0.0);
    CHECK (panel_laws::resonance.straight (2.5) < 1.0);
    CHECK (panel_laws::resonance.straight (7.5) == 7.5);
    CHECK (panel_laws::resonance.straight (10.0) == 10.0);
}

TEST_CASE ("a patch of the first laws is moved to where it sounds the same", "[laws]")
{
    for (double slider = 0.0; slider <= 10.0; slider += 0.5)
    {
        INFO ("slider at " << slider);
        Patch first;
        first.attack = first.filterAttack = slider;
        first.decay = first.filterDecay = slider;
        first.release = first.filterRelease = slider;
        first.lfoRate = first.lfoDelay = slider;
        first.vcaLevel = slider;
        first.vcfFreq = first.vcfEnv = first.vcfRes = slider;
        first.pwm = first.sub = slider;
        first.bendDco = slider;
        first.noise = slider;

        const Patch now = fromFirstLaws (first);

        // The attack's first millisecond and the last stretch of the
        // slowest LFO have no place on the new sliders; everything else has.
        CHECK (within (panel_laws::attackSeconds (now.attack), firstAttack (slider), 1.0e-6));
        CHECK (now.filterAttack == now.attack);
        CHECK (within (panel_laws::decaySeconds (now.decay), firstDecay (slider), 1.0e-6));
        CHECK (now.release == now.decay);
        CHECK (now.filterDecay == now.decay);
        CHECK (now.filterRelease == now.decay);
        CHECK (within (Lfo::rateHz (now.lfoRate), firstLfoHz (slider), 1.0e-6));
        CHECK (within (lfo_circuit::delaySpeed.geometric (now.lfoDelay), firstDelaySpeed (slider), 1.0e-6));
        CHECK (within (output_circuit::levelGain (now.vcaLevel), firstLevel (slider), 1.0e-6));

        CHECK (std::abs ((now.vcfFreq - 3.0) * vcf_panel::octavesPerUnit - (slider - 3.0) * 1.4) < 1.0e-9);
        CHECK (std::abs (now.vcfEnv * vcf_panel::envelopeOctavesPerUnit - slider * 1.112) < 1.0e-9);
        CHECK (std::abs (panel_laws::resonance.straight (now.vcfRes) - slider) < 1.0e-6);
        CHECK (std::abs (panel_laws::pulseNarrowing.straight (now.pwm) - 0.045 * slider) < 1.0e-6);
        CHECK (std::abs (now.sub * levels::subPeakAtTen - slider * 0.25) < 1.0e-9);
        CHECK (std::abs (panel_laws::bendCents (now.bendDco) - 70.0 * slider) < 1.0e-4);

        // The noise changed colour; its slider stays.
        CHECK (now.noise == slider);
    }
}

TEST_CASE ("the panel a new instance starts with sounds as it did", "[laws]")
{
    // What Patch held before the laws changed.
    Patch first;
    first.lfoRate = 5.0;
    first.vcfFreq = 5.5;
    first.vcfRes = 2.0;
    first.vcfEnv = 4.0;
    first.decay = first.filterDecay = 5.0;
    first.release = first.filterRelease = 3.0;
    first.bendDco = 2.86;

    const Patch moved = fromFirstLaws (first);
    const Patch now;

    CHECK (std::abs (moved.lfoRate - now.lfoRate) < 0.05);
    CHECK (std::abs (moved.vcfFreq - now.vcfFreq) < 0.05);
    CHECK (std::abs (moved.vcfRes - now.vcfRes) < 0.05);
    CHECK (std::abs (moved.vcfEnv - now.vcfEnv) < 0.05);
    CHECK (std::abs (moved.decay - now.decay) < 0.05);
    CHECK (std::abs (moved.release - now.release) < 0.05);
    CHECK (std::abs (moved.filterDecay - now.filterDecay) < 0.05);
    CHECK (std::abs (moved.filterRelease - now.filterRelease) < 0.05);
    CHECK (std::abs (moved.bendDco - now.bendDco) < 0.05);
    CHECK (moved.vcaLevel == Catch::Approx (now.vcaLevel).margin (0.001));
    CHECK (moved.attack == Catch::Approx (0.0).margin (1.0e-6));
    CHECK (moved.lfoDelay == Catch::Approx (0.0).margin (1.0e-6));
}
