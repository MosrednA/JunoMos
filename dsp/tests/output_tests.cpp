#include "junomos/chorus.h"
#include "junomos/lfo.h"
#include "junomos/output.h"

#include <catch2/catch_approx.hpp>
#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace junomos;

namespace
{
    constexpr double rate = 48000.0;

    /** Level of a sine through the high-pass filter, in dB. */
    double hpfGain (double hz, double corner)
    {
        Hpf hpf;
        const double coefficient = Hpf::coefficient (corner, rate);
        double squares = 0.0;
        int counted = 0;

        for (int n = 0; n < 48000; ++n)
        {
            const double out = hpf.process (std::sin (2.0 * pi * hz * n / rate), coefficient);

            if (n > 24000)
            {
                squares += out * out;
                ++counted;
            }
        }

        return 10.0 * std::log10 (2.0 * squares / counted);
    }

    /** Sends a click through the chorus every 20 ms and reports how long
        after each one the delay line's copy peaks, per channel, in ms. */
    struct Echoes
    {
        std::vector<double> left, right;
    };

    Echoes echoes (bool one, bool two, double depth, double seconds)
    {
        Chorus chorus;
        chorus.prepare (rate);
        chorus.setButtons (one, two);
        chorus.setDepth (depth);
        chorus.reset();

        // Let the lines be switched in first.
        double l = 0.0, r = 0.0;

        for (int n = 0; n < 24000; ++n)
            chorus.process (0.0, l, r);

        const int spacing = 960;
        Echoes result;
        double bestLeft = 0.0, bestRight = 0.0;
        int atLeft = 0, atRight = 0;

        for (int n = 0; n < static_cast<int> (seconds * rate); ++n)
        {
            const int since = n % spacing;
            const double input = since == 0 ? 1.0 : 0.0;

            if (since == 0 && n > 0)
            {
                result.left.push_back (1000.0 * atLeft / rate);
                result.right.push_back (1000.0 * atRight / rate);
                bestLeft = bestRight = 0.0;
            }

            chorus.process (input, l, r);

            // The click itself passes straight through; what follows it is the line.
            if (since > 0 && std::abs (l) > bestLeft) { bestLeft = std::abs (l); atLeft = since; }
            if (since > 0 && std::abs (r) > bestRight) { bestRight = std::abs (r); atRight = since; }
        }

        return result;
    }

    struct Span
    {
        double shortest = 1.0e9, longest = 0.0;
    };

    Span spanOf (const std::vector<double>& values)
    {
        Span span;

        for (double value : values)
        {
            span.shortest = std::min (span.shortest, value);
            span.longest = std::max (span.longest, value);
        }

        return span;
    }
}

TEST_CASE ("the HPF switch gives the corners its three capacitors set", "[output]")
{
    using namespace output_circuit;

    // The capacitors' ratios, at the height the recorded instrument has
    // them: it reads 250, 555 and 1173 Hz.
    CHECK (std::abs (corners[1] - 250.0) < 2.0);
    CHECK (std::abs (corners[2] - 555.0) < 6.0);
    CHECK (std::abs (corners[3] - 1173.0) < 6.0);
    CHECK (std::abs (corners[2] / corners[1] - 2.2) < 0.001);
    CHECK (std::abs (corners[3] / corners[1] - 22.0 / 4.7) < 0.001);

    for (int position = 1; position <= 3; ++position)
    {
        const double corner = corners[position];
        CHECK (std::abs (hpfGain (corner, corner) + 3.01) < 0.1);

        // One capacitor: 6 dB per octave below the corner.
        CHECK (std::abs (hpfGain (corner / 8.0, corner) - hpfGain (corner / 16.0, corner) - 6.0) < 0.2);
        CHECK (std::abs (hpfGain (corner * 16.0, corner)) < 0.05);
    }

    // Position 0 leaves the notes alone and takes what the recorded
    // instrument loses under them.
    CHECK (std::abs (hpfGain (100.0, corners[0])) < 0.1);
    CHECK (hpfGain (10.0, corners[0]) < -2.5);
}

TEST_CASE ("VCA LEVEL never closes and gives the same number of dB for every unit", "[output]")
{
    using namespace output_circuit;

    // The recorded instrument: 9.2 dB down at 0 and 10.3 dB up at 10,
    // against the middle; 19.5 dB between the stops.
    const auto decibels = [] (double slider) { return 20.0 * std::log10 (levelGain (slider) / levelGain (5.0)); };
    CHECK (std::abs (decibels (10.0) - decibels (0.0) - 19.5) < 0.01);
    CHECK (std::abs (decibels (0.0) + 9.2) < 0.6);
    CHECK (std::abs (decibels (10.0) - 10.3) < 0.6);
    CHECK (levelGain (0.0) > 0.15);

    // LEVEL 7 is where it was with the first law.
    CHECK (std::abs (levelGain (7.0) - 0.88) < 1.0e-9);

    for (double slider = 0.0; slider < 10.0; slider += 0.5)
        CHECK (levelGain (slider + 0.5) > levelGain (slider));
}

TEST_CASE ("item 7-1: the LFO at 10 has a period of 45 ms and round tips", "[lfo]")
{
    CHECK (std::abs (1.0 / Lfo::rateHz (10.0) - 0.045) < 0.001);

    // Lower down, what the recorded instrument does.
    CHECK (std::abs (Lfo::rateHz (2.5) - 0.84) < 1.0e-9);
    CHECK (std::abs (Lfo::rateHz (5.0) - 3.42) < 1.0e-9);
    CHECK (std::abs (Lfo::rateHz (7.5) - 11.6) < 1.0e-9);
    CHECK (Lfo::rateHz (0.0) < 0.05);

    for (double slider = 0.0; slider < 10.0; slider += 0.25)
        CHECK (Lfo::rateHz (slider + 0.25) > Lfo::rateHz (slider));

    Lfo lfo;
    const double step = 1.0 / 6000.0;
    double top = 0.0, bottom = 0.0, squares = 0.0;
    int crossings = 0;
    double triangleSquares = 0.0;
    double before = lfo.advance (step, 22.0).rounded;

    for (int n = 0; n < 6000; ++n)
    {
        const LfoWave wave = lfo.advance (step, 22.0);
        const double value = wave.rounded;
        top = std::max (top, value);
        bottom = std::min (bottom, value);
        squares += value * value;
        triangleSquares += wave.triangle * wave.triangle;

        if (before < 0.0 && value >= 0.0)
            ++crossings;

        before = value;
    }

    CHECK (crossings == 22);
    CHECK (std::abs (top - 1.0) < 0.001);
    CHECK (std::abs (bottom + 1.0) < 0.001);

    // A triangle has an RMS of 0.577, a sine 0.707; the notes draw a sine.
    const double level = std::sqrt (squares / 6000.0);
    CHECK (level > 0.66);
    CHECK (level < 0.74);

    // The PWM switch gets the oscillator before it is rounded.
    CHECK (std::abs (std::sqrt (triangleSquares / 6000.0) - 0.577) < 0.005);
}

TEST_CASE ("item 7-4: with DELAY TIME at 10 the LFO comes back two seconds after a key", "[lfo]")
{
    LfoDelay delay;
    const double step = 0.001;
    CHECK (delay.advance (step, 10.0, false, false) == 1.0);

    delay.keyDown();
    double at = 0.0, opens = -1.0, full = -1.0;

    for (int n = 0; n < 5000; ++n)
    {
        at += step;
        const double open = delay.advance (step, 10.0, false, false);

        if (opens < 0.0 && open > 0.0)
            opens = at;

        if (full < 0.0 && open >= 1.0)
            full = at;
    }

    CHECK (std::abs (opens - 2.0) < 0.01);

    // The whole ramp, -12 V to 7 V, takes about the 3 s of the schematic's legend.
    CHECK (std::abs (full - 2.92) < 0.02);

    // At 0 there is no delay to speak of.
    delay.keyDown();
    delay.advance (0.004, 0.0, false, false);
    CHECK (delay.advance (0.001, 0.0, false, false) == 1.0);
}

TEST_CASE ("DELAY TIME half way is a sixth of the delay at 10", "[lfo]")
{
    // The recorded instrument: the vibrato is half way in after 0.51 s at 5
    // and 3.16 s at 10, a factor 6.2.
    auto opensAfter = [] (double slider)
    {
        LfoDelay delay;
        delay.keyDown();
        const double step = 0.0005;
        double at = 0.0;

        while (at < 5.0 && delay.advance (step, slider, false, false) <= 0.0)
            at += step;

        return at;
    };

    CHECK (std::abs (opensAfter (10.0) / opensAfter (5.0) - 6.2) < 0.05);
    CHECK (std::abs (opensAfter (10.0) / opensAfter (7.5) - 2.4) < 0.02);
    CHECK (std::abs (opensAfter (10.0) / opensAfter (2.5) - 40.0) < 1.0);
}

TEST_CASE ("with TRIG MODE at MAN the LFO waits for its button", "[lfo]")
{
    LfoDelay delay;
    const double step = 0.001;

    for (int n = 0; n < 1000; ++n)
        CHECK (delay.advance (step, 10.0, true, false) == 0.0);

    double open = 0.0;

    for (int n = 0; n < 3400; ++n)
        open = delay.advance (step, 10.0, true, true);

    CHECK (open > 0.9);
    CHECK (open < 1.0);
    CHECK (delay.advance (0.2, 10.0, true, true) == 1.0);
    CHECK (delay.advance (step, 10.0, true, false) == 0.0);
}

TEST_CASE ("with TRIG MODE at MAN a key does not start the delay over", "[lfo]")
{
    // The button held from the very start: the fade begins where the button
    // went down, not fully open.
    LfoDelay delay;
    const double step = 0.001;
    CHECK (delay.advance (step, 10.0, true, true) == 0.0);

    double open = 0.0;

    for (int n = 0; n < 3000; ++n)
        open = delay.advance (step, 10.0, true, true);

    const double beforeKey = open;
    CHECK (beforeKey > 0.8);

    // A key while the button is held leaves the LFO where it is. Before, it
    // sent the ramp back to where AUTO starts, and the LFO was gone for 6.5 s.
    delay.keyDown();
    CHECK (delay.advance (step, 10.0, true, true) >= beforeKey);

    // Letting go and pressing again fades in from the start.
    delay.advance (step, 10.0, true, false);
    CHECK (delay.advance (step, 10.0, true, true) == 0.0);

    // A key that went down in MAN is forgotten: back at AUTO the LFO is not
    // held off by it.
    delay.keyDown();
    delay.advance (step, 10.0, true, true);
    CHECK (delay.advance (1.0, 10.0, false, false) > 0.0);
}

TEST_CASE ("the chorus oscillator's parts give the schematic's legend", "[chorus]")
{
    using namespace chorus_circuit;

    CHECK (std::abs (partsPeriodI - 2.0) < 0.1);
    CHECK (std::abs (partsPeriodII - 1.2) < 0.06);
    CHECK (std::abs (partsPeriodBoth - 0.104) < 0.005);
}

TEST_CASE ("the chorus runs at the rates measured on an instrument, near its parts", "[chorus]")
{
    using namespace chorus_circuit;

    // Within the tolerance of the capacitors (10 %) of what the parts give.
    CHECK (std::abs (periodI / partsPeriodI - 1.0) < 0.1);
    CHECK (std::abs (periodII / partsPeriodII - 1.0) < 0.1);
    CHECK (std::abs (periodBoth / partsPeriodBoth - 1.0) < 0.1);
}

TEST_CASE ("the chorus hisses only when asked, and only with a line in", "[chorus]")
{
    auto hissOf = [] (bool on, double noise)
    {
        Chorus chorus;
        chorus.prepare (rate);
        chorus.setButtons (on, false);
        chorus.setNoise (noise);
        double squares = 0.0;

        for (int n = 0; n < 48000; ++n)
        {
            double left = 0.0, right = 0.0;
            chorus.process (0.0, left, right);

            if (n >= 24000)
                squares += left * left;
        }

        return std::sqrt (squares / 24000.0);
    };

    CHECK (hissOf (true, 0.0) == 0.0);
    CHECK (hissOf (false, 1.0) == 0.0);

    // The instrument's at 0.5: about 90 dB under full scale, through the
    // lines' filters and the output mix (a sawtooth on A2 at LEVEL 7 is
    // 61 dB above it between 2 and 8 kHz, see docs/chorus-and-lfo.md).
    const double estimate = 20.0 * std::log10 (hissOf (true, 0.5));
    INFO (estimate << " dB");
    CHECK (estimate > -93.0);
    CHECK (estimate < -87.0);
    CHECK (20.0 * std::log10 (hissOf (true, 1.0)) - estimate == Catch::Approx (12.0).margin (0.5));
}

TEST_CASE ("a delay line clips evenly when driven hard", "[chorus]")
{
    Chorus chorus;
    chorus.prepare (rate);
    chorus.setButtons (true, false);
    double highest = 0.0, lowest = 0.0;

    // A slow, loud sine: the delayed copy is the output minus the input.
    for (int n = 0; n < 96000; ++n)
    {
        const double input = 3.0 * std::sin (2.0 * pi * 100.0 * n / rate);
        double left = 0.0, right = 0.0;
        chorus.process (input, left, right);

        if (n > 48000)
        {
            highest = std::max (highest, left - input);
            lowest = std::min (lowest, left - input);
        }
    }

    INFO (highest << " " << lowest);
    CHECK (highest < 1.3 * chorus_circuit::clipLevel * chorus_circuit::wetLevel);
    CHECK (std::abs (highest + lowest) < 0.15 * highest);
}

TEST_CASE ("with the chorus off both outputs are the input", "[chorus]")
{
    Chorus chorus;
    chorus.prepare (rate);
    Random random (5);

    for (int n = 0; n < 4800; ++n)
    {
        const double input = random.bipolar();
        double left = 0.0, right = 0.0;
        chorus.process (input, left, right);
        REQUIRE (left == input);
        REQUIRE (right == input);
    }
}

TEST_CASE ("mode I sweeps the two delay lines against each other", "[chorus]")
{
    using namespace chorus_circuit;

    const auto measured = echoes (true, false, 1.0, 4.5);
    const Span left = spanOf (measured.left), right = spanOf (measured.right);

    // The lines' spans, plus about 0.2 ms in the filters around them.
    INFO ("left " << left.shortest << " to " << left.longest << " ms, right " << right.shortest << " to " << right.longest);
    CHECK (std::abs (left.shortest - 1000.0 * (centreSeconds[0] - depthSeconds[0]) - 0.2) < 0.15);
    CHECK (std::abs (left.longest - 1000.0 * (centreSeconds[0] + depthSeconds[0]) - 0.2) < 0.15);
    CHECK (std::abs (right.shortest - 1000.0 * (centreSeconds[1] - depthSeconds[1]) - 0.2) < 0.15);
    CHECK (std::abs (right.longest - 1000.0 * (centreSeconds[1] + depthSeconds[1]) - 0.2) < 0.15);

    // On opposite sides of their middles, each in proportion to its depth.
    const double steady = depthSeconds[1] * (left.shortest + left.longest) + depthSeconds[0] * (right.shortest + right.longest);

    for (size_t n = 0; n < measured.left.size(); ++n)
        REQUIRE (std::abs (2.0 * (depthSeconds[1] * measured.left[n] + depthSeconds[0] * measured.right[n]) - steady)
                 / (depthSeconds[0] + depthSeconds[1]) < 0.3);
}

TEST_CASE ("the delayed copy loses its top as the delay grows", "[chorus]")
{
    using namespace chorus_circuit;

    // The level of the first line's copy of a sine over 4 ms, around the
    // shortest and the longest delay of a sweep in I.
    const auto copyAt = [] (double hz, double turnsOfSweep)
    {
        Chorus chorus;
        chorus.prepare (rate);
        chorus.setButtons (true, false);
        const int middle = static_cast<int> ((1.0 + turnsOfSweep) * periodI * rate);
        const int half = 96;
        double re = 0.0, im = 0.0;

        for (int n = 0; n < middle + half; ++n)
        {
            const double angle = 2.0 * pi * hz * n / rate;
            const double input = 0.1 * std::sin (angle);
            double left = 0.0, right = 0.0;
            chorus.process (input, left, right);

            if (n >= middle - half)
            {
                re += (left - input) * std::sin (angle);
                im += (left - input) * std::cos (angle);
            }
        }

        return 20.0 * std::log10 (std::hypot (re, im) / (0.1 * half));
    };

    // The sweep starts at its lowest and is at its highest half a turn on.
    // The steps of the line's clock take sinc (f / clock): at 8 kHz that is
    // 0.1 dB at 85 kHz and 1.5 dB at 25 kHz, and nothing at 500 Hz.
    const double low = copyAt (500.0, 0.5) - copyAt (500.0, 0.0);
    const double high = copyAt (8000.0, 0.5) - copyAt (8000.0, 0.0);
    INFO ("500 Hz " << low << " dB, 8 kHz " << high << " dB");
    CHECK (std::abs (low) < 0.05);
    CHECK (high == Catch::Approx (-1.4).margin (0.3));
}

TEST_CASE ("chorus DEPTH at 0 holds the lines still", "[chorus]")
{
    const auto measured = echoes (true, false, 0.0, 3.0);
    const Span left = spanOf (measured.left), right = spanOf (measured.right);

    CHECK (left.longest - left.shortest < 0.05);
    CHECK (right.longest - right.shortest < 0.05);
}

TEST_CASE ("with both buttons in the sweep is fast and shallow", "[chorus]")
{
    const auto measured = echoes (true, true, 1.0, 3.0);

    // Skip the second it takes the smoothing capacitor to settle.
    const std::vector<double> settled (measured.left.begin() + 50, measured.left.end());
    const std::vector<double> settledRight (measured.right.begin() + 50, measured.right.end());
    const Span span = spanOf (settled);

    // The recordings: 3.3 to 3.6 ms on the left, the right 0.08 ms later.
    INFO (span.shortest << " to " << span.longest << " ms");
    CHECK (span.longest - span.shortest > 0.2);
    CHECK (span.longest - span.shortest < 0.5);
    CHECK (std::abs (0.5 * (span.longest + span.shortest) - 3.5) < 0.2);

    // Both lines move together.
    double meanLeft = 0.0, meanRight = 0.0;

    for (size_t n = 0; n < settled.size(); ++n)
    {
        meanLeft += settled[n] / static_cast<double> (settled.size());
        meanRight += settledRight[n] / static_cast<double> (settled.size());
    }

    double together = 0.0, apart = 0.0;

    for (size_t n = 0; n < settled.size(); ++n)
    {
        const double product = (settled[n] - meanLeft) * (settledRight[n] - meanRight);
        (product > 0.0 ? together : apart) += std::abs (product);
    }

    CHECK (together > 4.0 * apart);
}
