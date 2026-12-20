#include "junomos/voice.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace junomos
{

namespace
{
    /** The attack charges towards a level above the top, so it arrives in a
        finite time with the bowed shape of the notes' fig. 38. */
    constexpr double attackTarget = 1.25;
    constexpr double silent = 1.0e-5;

    /** Far below anything audible, far above the numbers a processor slows
        down on. */
    constexpr double tiny = 1.0e-12;
}

void Voice::prepare (int index) noexcept
{
    // PWM is accepted between 47 and 50 % (item 9-1), the sawtooth within
    // 1 V of 12 V p-p (item 4), and the cutoff and VCA trims are set by
    // counter and by scope; these values stay inside those margins.
    static constexpr std::array<Trim, 6> trims { {
        { 0.000, 1.000, 0.000, 1.000, 1.00 },
        { -0.003, 1.000, 0.012, 0.980, 1.02 },
        { 0.002, 1.000, 0.020, 1.020, 0.98 },
        { -0.002, 1.000, 0.005, 0.990, 1.01 },
        { 0.004, 1.000, 0.028, 1.015, 0.97 },
        { -0.001, 1.000, 0.015, 0.975, 1.03 },
    } };

    trim = trims[static_cast<size_t> (index) % trims.size()];

    // Even steps from one side to the other. Our choice, not the
    // instrument's, which has no UNISON.
    static constexpr std::array<double, 6> spreads { -1.0, 1.0, -0.6, 0.6, -0.2, 0.2 };
    unisonSpread = spreads[static_cast<size_t> (index) % spreads.size()];
    thermal = Random (0x1234567u + 7919u * static_cast<std::uint32_t> (index));

    // The counters are not restarted by a key, so every channel is somewhere
    // else in its cycle.
    dco.setPhase (0.137 + 0.618034 * index);
    vcf.reset();
    dormant = true;

    key = 60;
    velocity = 1.0;
    gate = false;
    pitchNote = 60.0;
    pitched = false;
    startOrder = 0;
    stage = Stage::idle;
    envelope = 0.0;
    vcaControl = 0.0;
    primed = false;
    inputCoupling = 0.0;
    outputCoupling = 0.0;
}

void Voice::noteOn (int note, std::uint64_t order, double newVelocity) noexcept
{
    key = note;
    velocity = newVelocity;
    gate = true;
    startOrder = order;
    stage = Stage::attack;

    // The first key a channel plays has nothing to glide from.
    if (! pitched)
    {
        pitchNote = note;
        pitched = true;
    }
}

void Voice::changeNote (int note) noexcept
{
    key = note;
}

void Voice::noteOff() noexcept
{
    gate = false;

    if (stage != Stage::idle)
        stage = Stage::release;
}

void Voice::silence() noexcept
{
    gate = false;
    stage = Stage::idle;
    envelope = 0.0;
    vcaControl = 0.0;
}

bool Voice::sounding() const noexcept
{
    return gate || stage != Stage::idle || vcaControl > silent;
}

void Voice::render (double* mix, const double* noise, int count, const VoiceControl& c) noexcept
{
    const bool audible = sounding();

    // In the instrument a channel never stops; here one that cannot be heard
    // is left alone to save the work.
    if (! audible && ! c.keepFiltersRunning)
    {
        dormant = true;
        return;
    }

    if (dormant)
    {
        // Start again as the channel would be had it kept running: the
        // capacitor before the filter charged to the mean of what the mixer
        // gives now (only the pulse has one), and nothing left over from the
        // last note in the filter.
        const double source = c.pwmMode == PwmMode::manual ? 1.0
                              : (c.pwmMode == PwmMode::lfo ? c.pwmLfoStart : envelope);
        const double width = std::clamp (0.5 - c.pwmDepth * source + trim.pulseWidth, 0.02, 0.98);
        inputCoupling = c.pulseLevel * (2.0 * width - 1.0);
        outputCoupling = 0.0;
        vcf.reset();
        primed = false;
        dormant = false;
    }

    // PORTAMENTO: the pitch moves towards the key once per stretch. Without
    // it the pitch is on the key at once, as on the instrument.
    const double pitchNoteStart = c.glideCoefficient >= 1.0 ? key : pitchNote;
    pitchNote = c.glideCoefficient >= 1.0 ? key : pitchNote + c.glideCoefficient * (key - pitchNote);

    if (std::abs (key - pitchNote) < 1.0e-4)
        pitchNote = key;

    const double velocityGain = 1.0 - c.velocityToLevel * (1.0 - velocity);
    const double envelopeOctaves = c.envelopeOctaves * (1.0 - c.velocityToEnvelope * (1.0 - velocity));

    const double keyOctaves = (pitchNote - vcf_panel::keyFollowPivot) / 12.0;
    const double octaves = c.cutoffOctaves + envelopeOctaves * envelope + c.keyFollow * keyOctaves
                           + c.modulationOctaves + trim.cutoffOctaves;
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

    // The counter holds 16 bits, so the instrument cannot go under 29 Hz;
    // its lowest key in the 16' range is 32.7 Hz. A MIDI note below that
    // plays in the lowest octave that fits, which keeps it in tune.
    double pitchHz = 440.0 * std::exp2 ((key + c.transpose - 69) / 12.0);

    while (pitchHz < masterOscillatorHz / 65535.0)
        pitchHz *= 2.0;

    const double nominalIncrement = c.masterHz / (dcoDivisor (pitchHz) * c.sampleRate);
    // The divider stays on the key's own divisor; PORTAMENTO and UNISON
    // move the pitch from there, so with neither the key is exactly the
    // divide-down pitch it always was.
    const double cents = c.unisonCents * unisonSpread;
    const double offsetStart = std::exp2 ((pitchNoteStart - key) / 12.0 + cents / 1200.0);
    const double offsetEnd = std::exp2 ((pitchNote - key) / 12.0 + cents / 1200.0);
    double pitchRatio = c.pitchRatioStart * offsetStart;
    const double pitchRatioStep = (c.pitchRatioEnd * offsetEnd - pitchRatio) / count;
    double pwmLfo = c.pwmLfoStart;
    const double pwmLfoStep = (c.pwmLfoEnd - c.pwmLfoStart) / count;

    const double attack = std::min (1.0, c.attackCoefficient / trim.envelopeTime);
    const double decay = std::min (1.0, c.decayCoefficient / trim.envelopeTime);
    const double release = std::min (1.0, c.releaseCoefficient / trim.envelopeTime);
    const double vcaScale = velocityGain * trim.gain / levels::vcaDrive;

    for (int i = 0; i < count; ++i)
    {
        g += gStep;
        resonance += resonanceStep;

        pitchRatio += pitchRatioStep;
        pwmLfo += pwmLfoStep;

        // The PWM slider scales whatever the mode switch selects (IC18, IC19
        // on panel board A): a fixed voltage, the LFO or this voice's envelope.
        const double pwmSource = c.pwmMode == PwmMode::manual ? 1.0
                                 : (c.pwmMode == PwmMode::lfo ? pwmLfo : envelope);
        const double width = std::clamp (0.5 - c.pwmDepth * pwmSource + trim.pulseWidth, 0.02, 0.98);
        const double increment = std::min (nominalIncrement * pitchRatio, 0.45);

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

                // With SUSTAIN at 0: arrive, rather than halve for ever.
                if (envelope < tiny)
                    envelope = 0.0;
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

        if (vcaControl < tiny)
            vcaControl = 0.0;

        if (audible)
            mix[i] += vcaScale * vcaControl * tanhFast (levels::vcaDrive * filtered);
    }
}

} // namespace junomos
