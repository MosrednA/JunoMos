#pragma once

namespace junomos
{

enum class Range
{
    sixteenFoot,
    eightFoot,
    fourFoot
};

enum class EnvelopePolarity
{
    normal,
    inverted
};

enum class VcaMode
{
    envelope,
    gate
};

/** The front panel. Sliders run from 0 to 10 as they are printed. */
struct Patch
{
    Range range = Range::eightFoot;
    double pwm = 0.0;
    bool pulse = false;
    bool saw = true;
    double sub = 0.0;
    double noise = 0.0;

    double vcfFreq = 5.5;
    double vcfRes = 2.0;
    EnvelopePolarity vcfPolarity = EnvelopePolarity::normal;
    double vcfEnv = 4.0;
    double vcfKybd = 5.0;

    VcaMode vcaMode = VcaMode::envelope;
    double vcaLevel = 7.0;

    double attack = 0.0;
    double decay = 5.0;
    double sustain = 5.0;
    double release = 3.0;
};

} // namespace junomos
