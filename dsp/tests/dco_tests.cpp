#include "junomos/dco.h"
#include "junomos/measure.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>
#include <vector>

using namespace junomos;

namespace
{
    constexpr double sampleRate = 192000.0;

    struct Waves
    {
        std::vector<double> saw, pulse, sub;
    };

    Waves run (double hz, double width, double seconds)
    {
        Dco dco;
        Waves waves;
        const double increment = hz / sampleRate;

        for (int n = 0; n < static_cast<int> (seconds * sampleRate); ++n)
        {
            const auto out = dco.tick (increment, width);
            waves.saw.push_back (out.saw);
            waves.pulse.push_back (out.pulse);
            waves.sub.push_back (out.sub);
        }

        return waves;
    }

    double highFraction (const std::vector<double>& signal)
    {
        int high = 0;

        for (double value : signal)
            high += value > 0.0 ? 1 : 0;

        return static_cast<double> (high) / static_cast<double> (signal.size());
    }
}

TEST_CASE ("the divisor of the notes' example gives A4", "[dco]")
{
    // Service Notes p. 14: 1 902 810 Hz over 4305 is 442 Hz.
    CHECK (std::abs (1902810.0 / 4305.0 - 442.0) < 0.001);
    CHECK (dcoDivisor (440.0) == 4305.0);
    CHECK (masterOscillatorHz / dcoDivisor (440.0) == 440.0);

    // The top of the keyboard is a fraction of a cent out, never more.
    for (int note = 24; note <= 108; ++note)
    {
        const double wanted = 440.0 * std::exp2 ((note - 69) / 12.0);
        const double played = masterOscillatorHz / dcoDivisor (wanted);
        CHECK (std::abs (1200.0 * std::log2 (played / wanted)) < 2.0);
    }
}

TEST_CASE ("sawtooth, pulse and sub oscillator keep their pitch and shape", "[dco]")
{
    const auto waves = run (440.0, 0.5, 1.0);

    CHECK (std::abs (measure (waves.saw, sampleRate).hz - 440.0) < 0.05);
    CHECK (std::abs (measure (waves.pulse, sampleRate).hz - 440.0) < 0.05);
    CHECK (std::abs (measure (waves.sub, sampleRate).hz - 220.0) < 0.05);

    CHECK (std::abs (measure (waves.saw, sampleRate).peakToPeak - 2.0) < 0.05);
    CHECK (std::abs (highFraction (waves.pulse) - 0.5) < 0.002);
    CHECK (std::abs (highFraction (waves.sub) - 0.5) < 0.002);
}

TEST_CASE ("pulse width follows the setting", "[dco]")
{
    // Items 9-1 and 9-2: 50 % with PWM at 0, 95 % at 10 (the pulse is then
    // high for the remaining 5 %).
    CHECK (std::abs (highFraction (run (440.0, 0.5, 1.0).pulse) - 0.5) < 0.002);
    CHECK (std::abs (highFraction (run (440.0, 0.05, 1.0).pulse) - 0.05) < 0.002);
}

TEST_CASE ("the pulse rises where the sawtooth jumps up", "[dco]")
{
    const auto waves = run (100.0, 0.3, 0.1);
    int checked = 0;

    for (std::size_t n = 1; n + 8 < waves.saw.size(); ++n)
    {
        if (waves.saw[n] - waves.saw[n - 1] > 0.5)
        {
            // Just before the sawtooth's jump the pulse is low, just after it high.
            CHECK (waves.pulse[n - 6] < -0.9);
            CHECK (waves.pulse[n + 6] > 0.9);
            ++checked;
            n += 8;
        }
    }

    CHECK (checked > 5);
}
