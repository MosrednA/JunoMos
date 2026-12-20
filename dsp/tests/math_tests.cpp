#include "junomos/math.h"

#include <catch2/catch_test_macros.hpp>

#include <cmath>

using namespace junomos;

TEST_CASE ("tanhFast follows tanh", "[math]")
{
    double worst = 0.0;
    double worstInside = 0.0;

    for (double x = -8.0; x <= 8.0; x += 0.001)
    {
        const double error = std::abs (tanhFast (x) - std::tanh (x));
        worst = std::max (worst, error);

        if (std::abs (x) < 3.0)
            worstInside = std::max (worstInside, error);
    }

    CHECK (worstInside < 2.0e-6);
    CHECK (worst < 1.2e-4);
    CHECK (tanhFast (0.0) == 0.0);
    CHECK (tanhFast (100.0) == 1.0);
    CHECK (tanhFast (-100.0) == -1.0);
    CHECK (tanhFast (1.0e200) == 1.0);
}

TEST_CASE ("tanhFast has no step where it reaches 1", "[math]")
{
    // A solver that brackets a root cannot close in on one across a step.
    double before = tanhFast (4.9);

    for (double x = 4.9; x <= 5.1; x += 1.0e-6)
    {
        const double value = tanhFast (x);
        REQUIRE (value >= before);
        REQUIRE (value - before < 1.0e-9);
        REQUIRE (value <= 1.0);
        before = value;
    }
}

TEST_CASE ("Random gaussian has unit variance", "[math]")
{
    Random random (7);
    double sum = 0.0;
    double squares = 0.0;
    const int count = 200000;

    for (int i = 0; i < count; ++i)
    {
        const double value = random.gaussian();
        sum += value;
        squares += value * value;
    }

    CHECK (std::abs (sum / count) < 0.01);
    CHECK (std::abs (squares / count - 1.0) < 0.02);
}
