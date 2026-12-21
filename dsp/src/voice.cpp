#include "junomos/voice.h"

#include <algorithm>
#include <array>
#include <cmath>

namespace junomos
{

namespace
{
    constexpr double tiny = Envelope::tiny;

    // DRIFT at 10. Our own numbers: the instrument's channels differ only
    // within their trims, and its DCO keeps every channel on the master
    // clock's pitch. Players ask for differences that are heard rather than
    // noticed, mostly in the filter, the envelopes and the level.

    /** The spread of the channels' cutoffs, a sixth of an octave either way. */
    constexpr double driftCutoffOctaves = 0.15;

    /** Envelope times up to 12 % apart either way. */
    constexpr double driftEnvelopeTime = 0.12;

    /** Levels up to 0.7 dB apart either way. */
    constexpr double driftLevel = 0.08;

    /** The wander, as one standard deviation: of the pitch in cents, and of
        the cutoff in octaves. */
    constexpr double driftPitchCents = 1.5;
    constexpr double driftWanderOctaves = 0.04;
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

    // Three orders, so that no channel is the brightest, slowest and
    // loudest at once.
    static constexpr std::array<Spread, 6> spreads { {
        { 0.55, -0.4, 0.3 },
        { -0.9, 0.8, -0.6 },
        { 0.2, -1.0, 0.9 },
        { 1.0, 0.1, -0.1 },
        { -0.35, 0.6, -1.0 },
        { -0.6, -0.2, 0.5 },
    } };

    spread = spreads[static_cast<size_t> (index) % spreads.size()];
    driftSource = Random (0x5EED0u + 104729u * static_cast<std::uint32_t> (index));
    pitchWander = 0.0;
    cutoffWander = 0.0;

    // Even steps from one side to the other. Our choice, not the
    // instrument's, which has no UNISON.
    static constexpr std::array<double, 6> unisonSteps { -1.0, 1.0, -0.6, 0.6, -0.2, 0.2 };
    unisonSpread = unisonSteps[static_cast<size_t> (index) % unisonSteps.size()];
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
    envelope.stop();
    filterEnvelope.stop();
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
    envelope.start();
    filterEnvelope.start();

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
    envelope.release();
    filterEnvelope.release();
}

void Voice::silence() noexcept
{
    gate = false;
    envelope.stop();
    filterEnvelope.stop();
    vcaControl = 0.0;
}

bool Voice::sounding() const noexcept
{
    return gate || envelope.stage != Envelope::Stage::idle || vcaControl > Envelope::silent;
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

    // The filter follows ENV 2 when it has one, and so does PWM in its ENV
    // position: the envelope that shapes the tone.
    const Envelope& toneEnvelope = c.filterEnvelope ? filterEnvelope : envelope;

    if (dormant)
    {
        // Start again as the channel would be had it kept running: the
        // capacitor before the filter charged to the mean of what the mixer
        // gives now (only the pulse has one), and nothing left over from the
        // last note in the filter.
        const double source = c.pwmMode == PwmMode::manual ? 1.0
                              : (c.pwmMode == PwmMode::lfo ? c.pwmLfoStart : toneEnvelope.level);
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

    // DRIFT's wander: noise through a slow low-pass, once per stretch.
    pitchWander += c.driftCoefficient * (c.driftNormal * driftSource.gaussian() - pitchWander);
    cutoffWander += c.driftCoefficient * (c.driftNormal * driftSource.gaussian() - cutoffWander);
    const double driftOctaves = c.drift * (driftCutoffOctaves * spread.cutoff + driftWanderOctaves * cutoffWander);
    const double driftCents = c.drift * driftPitchCents * pitchWander;
    const double driftGain = 1.0 + c.drift * driftLevel * spread.level;
    const double envelopeTime = trim.envelopeTime * (1.0 + c.drift * driftEnvelopeTime * spread.envelopeTime);

    const double velocityGain = 1.0 - c.velocityToLevel * (1.0 - velocity);
    const double envelopeOctaves = c.envelopeOctaves * (1.0 - c.velocityToEnvelope * (1.0 - velocity));

    // The key voltage is the sounding pitch: RANGE is in it (vcf_panel::keyFollowPivot).
    const double keyOctaves = (pitchNote + c.transpose - vcf_panel::keyFollowPivot) / 12.0;
    const double octaves = c.cutoffOctaves + envelopeOctaves * vcf_panel::bentEnvelope (toneEnvelope.level)
                           + c.keyFollow * keyOctaves
                           + c.modulationOctaves + trim.cutoffOctaves + driftOctaves;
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
    const double cents = c.unisonCents * unisonSpread + driftCents;
    const double offsetStart = std::exp2 ((pitchNoteStart - key) / 12.0 + cents / 1200.0);
    const double offsetEnd = std::exp2 ((pitchNote - key) / 12.0 + cents / 1200.0);
    double pitchRatio = c.pitchRatioStart * offsetStart;
    const double pitchRatioStep = (c.pitchRatioEnd * offsetEnd - pitchRatio) / count;
    double pwmLfo = c.pwmLfoStart;
    const double pwmLfoStep = (c.pwmLfoEnd - c.pwmLfoStart) / count;

    const double attack = std::min (1.0, c.attackCoefficient / envelopeTime);
    const double decay = std::min (1.0, c.decayCoefficient / envelopeTime);
    const double release = std::min (1.0, c.releaseCoefficient / envelopeTime);
    const double filterAttack = std::min (1.0, c.filterAttackCoefficient / envelopeTime);
    const double filterDecay = std::min (1.0, c.filterDecayCoefficient / envelopeTime);
    const double filterRelease = std::min (1.0, c.filterReleaseCoefficient / envelopeTime);
    const double vcaScale = velocityGain * trim.gain * driftGain / levels::vcaDrive;

    for (int i = 0; i < count; ++i)
    {
        g += gStep;
        resonance += resonanceStep;

        pitchRatio += pitchRatioStep;
        pwmLfo += pwmLfoStep;

        // The PWM slider scales whatever the mode switch selects (IC18, IC19
        // on panel board A): a fixed voltage, the LFO or this voice's envelope.
        const double pwmSource = c.pwmMode == PwmMode::manual ? 1.0
                                 : (c.pwmMode == PwmMode::lfo ? pwmLfo : toneEnvelope.level);
        const double width = std::clamp (0.5 - c.pwmDepth * pwmSource + trim.pulseWidth, 0.02, 0.98);
        const double increment = std::min (nominalIncrement * pitchRatio, 0.45);

        const DcoWaves waves = dco.tick (increment, width);
        double input = c.sawLevel * waves.saw + c.pulseLevel * waves.pulse + c.subLevel * waves.sub
                       + c.noiseLevel * noise[i];

        // C5, the capacitor between mixer and filter: takes the pulse's DC away.
        inputCoupling += c.inputCouplingCoefficient * (input - inputCoupling);
        input += levels::thermalNoise * thermal.bipolar() - inputCoupling;

        envelope.step (attack, decay, release, c.sustain);
        filterEnvelope.step (filterAttack, filterDecay, filterRelease, c.filterSustain);

        double filtered = c.driveMakeup * vcf.process (input, g, resonance);

        // C8, between filter and VCA.
        outputCoupling += c.outputCouplingCoefficient * (filtered - outputCoupling);
        filtered -= outputCoupling;

        // The VCA's control is a current into TR6's emitter (CPU board, PDF
        // p. 3). With the switch at ENV the envelope sends it there through
        // R44 and R43, with nothing to slow it: the fastest attack is at
        // half its height in 0.4 ms on a recorded instrument, as here. At
        // GATE, TR8 takes the envelope away and the key charges C9, which
        // sends its own current through R45: 0.84 ms to open, 2.64 ms to
        // close (the figures are in Engine::prepare).
        if (c.gateVca)
            vcaControl += gate ? c.gateOpenCoefficient * (1.0 - vcaControl) : -c.gateCloseCoefficient * vcaControl;
        else
            vcaControl = envelope.level;

        if (vcaControl < tiny)
            vcaControl = 0.0;

        if (audible)
            mix[i] += vcaScale * vcaControl * tanhFast (levels::vcaDrive * filtered);
    }
}

} // namespace junomos
