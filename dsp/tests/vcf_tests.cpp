#include "junomos/measure.h"
#include "junomos/vcf.h"
#include "junomos/voice.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace junomos;

namespace
{
    /** Swing of the filter's output for a sine of `amplitude`, once settled. */
    double sineSwing (double sineHz, double amplitude, double setHz, double resonance, double sampleRate = 192000.0)
    {
        Vcf vcf;
        const double g = Vcf::integratorGain (setHz, sampleRate);
        const int settle = static_cast<int> (0.5 * sampleRate);
        const int window = static_cast<int> (0.5 * sampleRate);
        std::vector<double> signal;

        for (int n = 0; n < settle + window; ++n)
        {
            const double out = vcf.process (amplitude * std::sin (2.0 * pi * sineHz * n / sampleRate), g, resonance);

            if (n >= settle)
                signal.push_back (out);
        }

        return measure (signal, sampleRate).peakToPeak;
    }

    /** The filter left to itself, as items 8-1 and 8-2 measure it. Growing
        out of the noise takes a few hundred cycles, however long those are. */
    Reading selfOscillation (double setHz, double resonance, double sampleRate = 192000.0, double cycles = 600.0)
    {
        Vcf vcf;
        Random noise (42);
        const double g = Vcf::integratorGain (setHz, sampleRate);
        const int settle = static_cast<int> (cycles * sampleRate / setHz);
        const int window = static_cast<int> (50.0 * sampleRate / setHz);
        std::vector<double> signal;

        for (int n = 0; n < settle + window; ++n)
        {
            const double out = vcf.process (levels::thermalNoise * noise.bipolar(), g, resonance);

            if (n >= settle)
                signal.push_back (out);
        }

        return measure (signal, sampleRate);
    }

    double decibels (double ratio) { return 20.0 * std::log10 (ratio); }
}

TEST_CASE ("circuit constants follow from the parts", "[vcf]")
{
    CHECK (std::abs (vcf_circuit::firstStageFeedback - 0.955) < 0.002);
    CHECK (std::abs (vcf_circuit::feedback - 1.824) < 0.003);
    CHECK (std::abs (vcf_circuit::feedForward - 0.588) < 0.002);

    // Four equal poles would resonate at their corner and need a loop gain of 4.
    CHECK (std::abs (vcfLoop().resonantRatio - 0.9885) < 0.001);
    CHECK (std::abs (vcfLoop().criticalResonance * vcf_circuit::feedback / vcf_circuit::firstStageFeedback - 4.0) < 0.2);
}

TEST_CASE ("without resonance it is a four-pole low-pass", "[vcf]")
{
    const double small = 1.0e-3;
    const double passband = sineSwing (20.0, small, 1000.0, 0.0) / (2.0 * small);
    CHECK (std::abs (passband - 1.0 / vcf_circuit::firstStageFeedback) < 0.01);

    const double octaveApart = decibels (sineSwing (4000.0, small, 500.0, 0.0) / sineSwing (8000.0, small, 500.0, 0.0));
    CHECK (octaveApart > 23.5);
    CHECK (octaveApart < 24.5);
}

TEST_CASE ("resonance adds input, so the low end stays", "[vcf]")
{
    const double small = 1.0e-3;
    const double rho = vcf_circuit::firstStageFeedback;
    const double open = sineSwing (20.0, small, 1000.0, 0.0);

    for (double fraction : { 0.25, 0.5, 0.75, 0.95 })
    {
        const double resonance = fraction * vcfLoop().criticalResonance;
        const double expected = (1.0 + resonance * vcf_circuit::feedForward) / (rho + resonance * vcf_circuit::feedback);
        const double gain = sineSwing (20.0, small, 1000.0, resonance) / (2.0 * small);
        CHECK (std::abs (gain / expected - 1.0) < 0.01);
    }

    // Just under self-oscillation the passband is about 7 dB down; a loop
    // without the 47k path would be 14 dB down.
    const double nearCritical = sineSwing (20.0, small, 1000.0, 0.98 * vcfLoop().criticalResonance);
    const double drop = decibels (open / nearCritical);
    CHECK (drop > 6.0);
    CHECK (drop < 8.0);
}

TEST_CASE ("items 8-1 and 8-2: self-oscillation level and pitch", "[vcf][calibration]")
{
    // 8-1: RESO at 10, oscillators off, trimmed to the level a 50 % pulse
    // has through the open filter (5-1). 8-2: FREQ tuned to 248 Hz.
    const auto reading = selfOscillation (248.0, vcf_calibration::resonanceAtTen);
    const double pulseSwing = 2.0 * levels::pulsePeak / vcf_circuit::firstStageFeedback;

    CHECK (std::abs (reading.peakToPeak / pulseSwing - 1.0) < 0.05);
    CHECK (std::abs (1200.0 * std::log2 (reading.hz / 248.0)) < 3.0);
}

TEST_CASE ("the resonance stays in tune over the range", "[vcf]")
{
    for (double hz : { 31.0, 124.0, 248.0, 992.0, 3968.0 })
    {
        const auto reading = selfOscillation (hz, vcf_calibration::resonanceAtTen);
        INFO ("set " << hz << " Hz, reads " << reading.hz);
        CHECK (std::abs (1200.0 * std::log2 (reading.hz / hz)) < 5.0);
    }

    // Item 8-9 reads 30 kHz; that high the pitch may be a quarter tone out.
    const auto top = selfOscillation (30000.0, vcf_calibration::resonanceAtTen);
    CHECK (std::abs (1200.0 * std::log2 (top.hz / 30000.0)) < 50.0);
}

TEST_CASE ("the pitch of the resonance does not depend on the sample rate", "[vcf]")
{
    const double reference = selfOscillation (2000.0, vcf_calibration::resonanceAtTen, 192000.0).hz;

    for (double sampleRate : { 96000.0, 176400.0, 384000.0 })
    {
        const double hz = selfOscillation (2000.0, vcf_calibration::resonanceAtTen, sampleRate).hz;
        INFO ("at " << sampleRate << " Hz: " << hz);
        CHECK (std::abs (1200.0 * std::log2 (hz / reference)) < 4.0);
    }
}

TEST_CASE ("below the critical resonance it does not oscillate", "[vcf]")
{
    const auto reading = selfOscillation (248.0, 0.9 * vcfLoop().criticalResonance);
    CHECK (reading.peakToPeak < 1.0e-3);
}

TEST_CASE ("a loud input is rounded more than a quiet one", "[vcf]")
{
    // The stages bend the difference between input and output, so the same
    // sine above the cutoff comes out relatively smaller when it is large.
    const double quiet = sineSwing (2000.0, 0.05, 500.0, 0.0) / 0.05;
    const double loud = sineSwing (2000.0, 2.0, 500.0, 0.0) / 2.0;
    CHECK (loud < 0.8 * quiet);

    // Well below the cutoff the filter follows and both pass alike.
    const double quietLow = sineSwing (50.0, 0.05, 5000.0, 0.0) / 0.05;
    const double loudLow = sineSwing (50.0, 2.0, 5000.0, 0.0) / 2.0;
    CHECK (std::abs (loudLow / quietLow - 1.0) < 0.01);
}

TEST_CASE ("it survives anything thrown at it", "[vcf]")
{
    Vcf vcf;
    Random random (99);
    double largest = 0.0;
    long totalIterations = 0;
    int worst = 0;
    const int count = 400000;

    for (int n = 0; n < count; ++n)
    {
        // New cutoff and resonance every 64 samples, jumps included.
        static double g = 0.01;
        static double resonance = 0.0;

        if (n % 64 == 0)
        {
            g = Vcf::integratorGain (20.0 * std::pow (4000.0, 0.5 * (random.bipolar() + 1.0)), 192000.0);
            resonance = 3.0 * vcf_calibration::resonanceAtTen * 0.5 * (random.bipolar() + 1.0);
        }

        // Now and then, against the slow solver that cannot go wrong.
        const double input = 10.0 * random.bipolar();
        const bool compare = n % 53 == 0;
        const double certain = compare ? vcf.solveByBisection (input, g, resonance)[3] : 0.0;

        const double out = vcf.process (input, g, resonance);
        REQUIRE (std::isfinite (out));

        if (compare)
            REQUIRE (std::abs (out - certain) < 1.0e-6);

        largest = std::max (largest, std::abs (out));
        totalIterations += vcf.lastIterations();
        worst = std::max (worst, vcf.lastIterations());
    }

    INFO ("mean " << static_cast<double> (totalIterations) / count << ", worst " << worst);
    CHECK (largest < 100.0);
    CHECK (static_cast<double> (totalIterations) / count < 8.0);
}

TEST_CASE ("the solver holds with the cutoff at the top and RES at 10", "[vcf]")
{
    // Found in review: from rest, a full Newton step swings between two
    // wrong answers here. The reference value was worked out independently.
    const double g = Vcf::integratorGain (80000.0, 192000.0);
    Vcf vcf;
    CHECK (std::abs (vcf.solveByBisection (0.5, g, 2.278)[3] - 0.19907740606144) < 1.0e-7);
    CHECK (std::abs (vcf.process (0.5, g, 2.278) - 0.19907740606144) < 1.0e-6);

    // And it keeps holding while the filter sings up there with a sawtooth in.
    int worst = 0;
    long total = 0;
    const int count = 96000;

    for (int n = 0; n < count; ++n)
    {
        const double phase = std::fmod (n * 440.0 / 192000.0, 1.0);
        const double input = levels::sawPeak * (1.0 - 2.0 * phase);
        const bool compare = n % 101 == 0;
        const double certain = compare ? vcf.solveByBisection (input, g, 2.278)[3] : 0.0;
        const double out = vcf.process (input, g, 2.278);

        if (compare)
            REQUIRE (std::abs (out - certain) < 1.0e-6);

        worst = std::max (worst, vcf.lastIterations());
        total += vcf.lastIterations();
    }

    INFO ("mean " << static_cast<double> (total) / count << ", worst " << worst);
    CHECK (worst < Vcf::maxIterations);
}

TEST_CASE ("ordinary signals need few Newton steps", "[vcf]")
{
    Vcf vcf;
    const double g = Vcf::integratorGain (2000.0, 192000.0);
    long total = 0;
    const int count = 192000;

    for (int n = 0; n < count; ++n)
    {
        const double phase = std::fmod (n * 110.0 / 192000.0, 1.0);
        vcf.process (levels::sawPeak * (1.0 - 2.0 * phase), g, 0.7 * vcf_calibration::resonanceAtTen);
        total += vcf.lastIterations();
    }

    CHECK (static_cast<double> (total) / count < 4.0);
}

TEST_CASE ("chip offsets give the filter's oscillation a second harmonic", "[vcf]")
{
    // Harmonic 2 against harmonic 1 of the oscillation at RESO 10, in dB.
    const auto secondHarmonic = [] (const Vcf::Offsets& offsets)
    {
        const double sampleRate = 192000.0;
        const double hz = 1000.0;
        const double g = Vcf::integratorGain (hz, sampleRate);
        Vcf vcf;
        vcf.setOffsets (offsets);
        vcf.reset();
        std::vector<double> tail;

        for (int n = 0; n < 192000; ++n)
        {
            const double out = vcf.process (n == 0 ? 0.1 : 0.0, g, vcf_calibration::resonanceAtTen);

            if (n >= 96000)
                tail.push_back (out);
        }

        // The pitch as it is, counted, so that the harmonics are read on it.
        double mean = 0.0;

        for (double value : tail)
            mean += value / static_cast<double> (tail.size());

        double firstCrossing = -1.0, lastCrossing = 0.0;
        int periods = -1;

        for (size_t n = 1; n < tail.size(); ++n)
        {
            const double before = tail[n - 1] - mean, after = tail[n] - mean;

            if (before < 0.0 && after >= 0.0)
            {
                lastCrossing = static_cast<double> (n) - after / (after - before);
                firstCrossing = firstCrossing < 0.0 ? lastCrossing : firstCrossing;
                ++periods;
            }
        }

        const double turns = periods / (lastCrossing - firstCrossing);

        const auto amplitude = [&] (int harmonic)
        {
            double re = 0.0, im = 0.0;

            for (size_t n = 0; n < tail.size(); ++n)
            {
                const double angle = 2.0 * pi * harmonic * turns * static_cast<double> (n);
                const double window = 0.5 - 0.5 * std::cos (2.0 * pi * static_cast<double> (n) / static_cast<double> (tail.size()));
                re += window * (tail[n] - mean) * std::cos (angle);
                im += window * (tail[n] - mean) * std::sin (angle);
            }

            return std::hypot (re, im);
        };

        return 20.0 * std::log10 (amplitude (2) / amplitude (1));
    };

    CHECK (secondHarmonic ({}) < -90.0);

    // 2 mV on each pair, the signs mixed.
    const double offset = 2.0e-3 / 0.052;
    const double level = secondHarmonic ({ offset, -offset, offset, offset, -offset });
    INFO (level << " dB");
    CHECK (level > -60.0);
    CHECK (level < -35.0);
}

TEST_CASE ("a filter with offsets starts from where it rests", "[vcf]")
{
    const Vcf::Offsets offsets { 0.05, 0.09, -0.06, -0.04, 0.05 };

    for (double resonance : { 0.0, 1.0, 1.9 })
    {
        Vcf vcf;
        vcf.setOffsets (offsets);
        const double rest = vcf.settle (resonance);
        const double g = Vcf::integratorGain (500.0, 192000.0);

        for (int n = 0; n < 2000; ++n)
            REQUIRE (std::abs (vcf.process (0.0, g, resonance) - rest) < 1.0e-6);

        // And the certain way agrees with Newton with the offsets in.
        const double certain = vcf.solveByBisection (0.4, g, resonance)[3];
        CHECK (std::abs (vcf.process (0.4, g, resonance) - certain) < 1.0e-6);
    }
}
