#include "junomos/voice.h"

#include <algorithm>
#include <array>

namespace junomos
{

namespace
{
    /** The attack charges towards a level above the top, so it arrives in a
        finite time with the bowed shape of the notes' fig. 38. */
    constexpr double attackTarget = 1.25;
    constexpr double silent = 1.0e-5;
}

void Voice::prepare (int index) noexcept
{
    // PWM is accepted between 47 and 50 % (item 9-1), the sawtooth within
    // 1 V of 12 V p-p (item 4), and the cutoff and VCA trims are set by
    // counter and by scope; these values stay inside those margins.
    static constexpr std::array<Trim, 6> trims { {
        { 0.020, 1.000, 0.000, 1.000, 1.00 },
        { -0.030, 0.970, 0.012, 0.980, 1.04 },
        { 0.010, 1.020, 0.020, 1.020, 0.97 },
        { -0.015, 0.985, 0.005, 0.990, 1.02 },
        { 0.030, 1.010, 0.028, 1.015, 0.95 },
        { -0.010, 0.990, 0.015, 0.975, 1.03 },
    } };

    trim = trims[static_cast<size_t> (index) % trims.size()];
    thermal = Random (0x1234567u + 7919u * static_cast<std::uint32_t> (index));

    // The counters run free, so every channel starts somewhere else in its cycle.
    dco.setPhase (0.137 + 0.618034 * index);
    vcf.reset();

    key = 60;
    gate = false;
    startOrder = 0;
    stage = Stage::idle;
    envelope = 0.0;
    vcaControl = 0.0;
    primed = false;
    inputCoupling = 0.0;
    outputCoupling = 0.0;
}

void Voice::noteOn (int note, std::uint64_t order) noexcept
{
    key = note;
    gate = true;
    startOrder = order;
    stage = Stage::attack;
}

void Voice::noteOff() noexcept
{
    gate = false;

    if (stage != Stage::idle)
        stage = Stage::release;
}

bool Voice::sounding() const noexcept
{
    return gate || stage != Stage::idle || vcaControl > silent;
}

void Voice::render (double* mix, const double* noise, int count, const VoiceControl& c) noexcept
{
    const bool audible = sounding();

    if (! audible && ! c.keepFiltersRunning)
        return;

    const double keyOctaves = (key - vcf_panel::keyFollowPivot) / 12.0;
    const double octaves = c.cutoffOctaves + c.envelopeOctaves * envelope + c.keyFollow * keyOctaves + trim.cutoffOctaves;
    const double hz = std::clamp (vcf_panel::referenceHz * std::exp2 (octaves), 4.0, 0.42 * c.sampleRate);
    const double gTarget = Vcf::integratorGain (hz, c.sampleRate);
    const double resonanceTarget = c.resonance * trim.resonance;

    if (! primed)
    {
        g = gTarget;
        resonance = resonanceTarget;
        primed = true;
    }

    const double gStep = (gTarget - g) / count;
    const double resonanceStep = (resonanceTarget - resonance) / count;

    const double pitchHz = 440.0 * std::exp2 ((key + c.transpose - 69) / 12.0);
    const double increment = std::min (c.masterHz / (dcoDivisor (pitchHz) * c.sampleRate), 0.45);
    const double width = std::clamp (c.pulseWidth + trim.pulseWidth, 0.02, 0.98);

    const double attack = std::min (1.0, c.attackCoefficient / trim.envelopeTime);
    const double decay = std::min (1.0, c.decayCoefficient / trim.envelopeTime);
    const double release = std::min (1.0, c.releaseCoefficient / trim.envelopeTime);
    const double vcaScale = trim.gain / levels::vcaDrive;

    for (int i = 0; i < count; ++i)
    {
        g += gStep;
        resonance += resonanceStep;

        const DcoWaves waves = dco.tick (increment, width);
        double input = c.sawLevel * waves.saw + c.pulseLevel * waves.pulse + c.subLevel * waves.sub
                       + c.noiseLevel * noise[i];

        // C5, the capacitor between mixer and filter: takes the pulse's DC away.
        inputCoupling += c.inputCouplingCoefficient * (input - inputCoupling);
        input += levels::thermalNoise * thermal.bipolar() - inputCoupling;

        switch (stage)
        {
            case Stage::attack:
                envelope += attack * (attackTarget - envelope);

                if (envelope >= 1.0)
                {
                    envelope = 1.0;
                    stage = Stage::decay;
                }
                break;

            case Stage::decay:
                envelope += decay * (c.sustain - envelope);
                break;

            case Stage::release:
                envelope -= release * envelope;

                if (envelope < silent)
                {
                    envelope = 0.0;
                    stage = Stage::idle;
                }
                break;

            case Stage::idle:
                break;
        }

        double filtered = vcf.process (input, g, resonance);

        // C8, between filter and VCA.
        outputCoupling += c.outputCouplingCoefficient * (filtered - outputCoupling);
        filtered -= outputCoupling;

        // The VCA's control voltage passes 12k and 0.22 uF (R45, C9), which
        // takes the click off the fastest attack and off GATE mode.
        const double vcaTarget = c.gateVca ? (gate ? 1.0 : 0.0) : envelope;
        vcaControl += c.vcaCoefficient * (vcaTarget - vcaControl);

        if (audible)
            mix[i] += vcaScale * vcaControl * tanhFast (levels::vcaDrive * filtered);
    }
}

} // namespace junomos
