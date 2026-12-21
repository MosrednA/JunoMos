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

    // Solve the mixer node before C5 (p. 9). The isolated levels already
    // include each branch's own loading. Only subtract the drop across
    // the other branches. The waves swing from zero downwards (fig. 2),
    // so use that reference for the drop and keep the sum centred.
    double mixer (const VoiceControl& c, DcoWaves waves, double noise) noexcept
    {
        const double s = c.subLoad * 0.5 * (1.0 - waves.sub);
        const double p = c.pulseLoad * 0.5 * (1.0 - waves.pulse);
        const double unswitched = c.sawLevel * (waves.saw - 1.0) + c.noiseLevel * noise;
        const double pulse = c.pulseLevel * (waves.pulse - 1.0);
        const double sub = c.subLevel * (waves.sub - 1.0);
        const double correction = ((s + p) * unswitched + p * sub + s * pulse) / (1.0 + s + p);
        return c.sawLevel * waves.saw + c.pulseLevel * waves.pulse + c.subLevel * waves.sub
               + c.noiseLevel * noise - correction;
    }
}

void Voice::prepare (int index) noexcept
{
    // The sawtooth is accepted within 1 V of 12 V p-p (item 4), and the
    // cutoff and VCA trims are set by counter and by scope; these values
    // stay inside those margins. Item 9-1 sets channel 1's pulse to 50 %
    // and accepts 47 to 50 % on the others. The recordings sit closer to
    // a square than that allows, so the widths are within 0.3 % of 50 %
    // on either side (docs/factory-deepdive.md, "Waveform converter").
    // The second six are for POLY with more voices than the instrument has.
    static constexpr std::array<Trim, 12> trims { {
        { 0.000, 1.000, -0.0027, 1.000, 1.00 },
        { -0.003, 1.000, -0.0003, 0.980, 1.02 },
        { 0.002, 1.000, 0.0013, 1.020, 0.98 },
        { -0.002, 1.000, -0.0017, 0.990, 1.01 },
        { 0.004, 1.000, 0.0029, 1.015, 0.97 },
        { -0.001, 1.000, 0.0003, 0.975, 1.03 },
        { 0.003, 1.000, -0.0012, 1.010, 0.99 },
        { -0.004, 1.000, 0.0021, 0.985, 1.00 },
        { 0.001, 1.000, -0.0022, 1.005, 1.03 },
        { -0.002, 1.000, 0.0008, 1.018, 0.97 },
        { 0.003, 1.000, 0.0017, 0.978, 1.01 },
        { 0.000, 1.000, -0.0009, 0.995, 0.98 },
    } };

    trim = trims[static_cast<size_t> (index) % trims.size()];

    firstTurn = filter_turns::first + filter_turns::width * index;
    toNextTurn = firstTurn;
    heldCutoff = 0.0;

    // The filter's stages and the VCA are differential pairs whose halves are
    // never quite equal, which gives them even harmonics. Drawn once, by
    // chance, with a standard deviation of 2 mV: with that the whistles of
    // three factory patches have their second harmonic at -47 to -50 dB, as
    // on a recorded instrument; without it at -59 to -73 dB
    // (docs/factory-deepdive.md, "The chips have offsets").
    static constexpr std::array<ChipOffsets, 12> chips { {
        { { 2.2, -0.2, 0.4, -2.0, -0.7 }, 2.1 },
        { { 2.3, 2.3, -2.9, -0.4, -0.6 }, -1.3 },
        { { 2.1, 0.5, 1.0, -2.0, -0.9 }, -1.0 },
        { { -0.6, 4.9, -0.2, -0.4, -2.7 }, -0.5 },
        { { -3.6, 0.8, 2.4, 0.9, -0.3 }, 1.9 },
        { { 1.9, -0.3, -1.7, 0.7, 0.0 }, 1.9 },
        { { -1.4, 1.6, 0.9, -2.6, 1.1 }, -1.7 },
        { { 0.7, -2.2, 1.8, 2.4, -1.2 }, 0.8 },
        { { -2.5, 0.3, -1.1, 1.5, 2.0 }, -2.3 },
        { { 1.2, 2.9, 0.1, -1.3, 0.6 }, 1.4 },
        { { -0.9, -1.8, 3.1, 0.2, -2.1 }, -0.6 },
        { { 3.0, -0.7, -0.5, -1.9, 1.7 }, 2.2 },
    } };

    constexpr double perMillivolt = 1.0e-3 / (2.0 * vcf_panel::thermalVolts);
    const ChipOffsets& chip = chips[static_cast<size_t> (index) % chips.size()];
    Vcf::Offsets filterOffsets = chip.filter;

    for (double& offset : filterOffsets)
        offset *= perMillivolt;

    vcf.setOffsets (filterOffsets);
    vcaOffset = perMillivolt * chip.vca;
    vcaOffsetTrim = tanhFast (vcaOffset);

    // Three orders, so that no channel is the brightest, slowest and
    // loudest at once.
    static constexpr std::array<Spread, 12> spreads { {
        { 0.55, -0.4, 0.3 },
        { -0.9, 0.8, -0.6 },
        { 0.2, -1.0, 0.9 },
        { 1.0, 0.1, -0.1 },
        { -0.35, 0.6, -1.0 },
        { -0.6, -0.2, 0.5 },
        { 0.4, 0.9, -0.3 },
        { -0.75, -0.6, 0.75 },
        { 0.8, 0.3, -0.8 },
        { -0.15, -0.85, 0.15 },
        { 0.7, 0.45, 1.0 },
        { -1.0, -0.1, -0.45 },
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
    toNextTurn = firstTurn;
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

void Voice::rest() noexcept
{
    silence();
    dormant = true;
}

bool Voice::sounding() const noexcept
{
    return gate || envelope.stage != Envelope::Stage::idle || vcaControl > Envelope::silent;
}

double Voice::cutoffPlace (const VoiceControl& c) const noexcept
{
    const double envelopeOctaves = c.envelopeOctaves * (1.0 - c.velocityToEnvelope * (1.0 - velocity));

    // The key voltage is the sounding pitch: RANGE is in it (vcf_panel::keyFollowPivot).
    const double keyOctaves = (pitchNote + c.transpose - vcf_panel::keyFollowPivot) / 12.0;
    const double driftOctaves = c.drift * (driftCutoffOctaves * spread.cutoff + driftWanderOctaves * cutoffWander);
    return c.cutoffOctaves + envelopeOctaves * vcf_panel::bentEnvelope (toneEnvelope (c).level)
           + c.keyFollow * keyOctaves
           + c.modulationOctaves + trim.cutoffOctaves + driftOctaves;
}

void Voice::render (double* mix, const double* noise, int count, const VoiceControl& c) noexcept
{
    const bool audible = sounding();
    const bool sleep = ! audible && ! c.keepFiltersRunning;
    if (sleep)
    {
        dormant = true;

        // The turns go on in silence: a key finds the filter where the panel
        // and the last key left it.
        heldCutoff = cutoffPlace (c);

        if (! pitched)
            return;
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
    const double driftCents = c.drift * driftPitchCents * pitchWander;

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

    auto nextIncrement = [&]() noexcept
    {
        pitchRatio += pitchRatioStep;
        return std::min (nominalIncrement * pitchRatio, 0.45);
    };

    // The 8253 gates are tied high (CPU board p. 9, IC54/55). Once a
    // channel has a key, keep counting at its last pitch in silence.
    // Use the same steps so RELEASE cannot shift the next note's phase.
    if (sleep)
    {
        for (int i = 0; i < count; ++i)
            dco.advance (nextIncrement());

        return;
    }

    const Envelope& tone = toneEnvelope (c);

    if (dormant)
    {
        // Start again as the channel would be had it kept running: the
        // capacitor before the filter charged to the mean of what the mixer
        // gives now, and nothing left over from the last note in the filter,
        // which sits where its offsets hold it, with C8 charged to that. A
        // channel woken without a key is woken by RES: its filter was at rest
        // without resonance, and the step from there to its new place is what
        // starts the oscillation, sooner than the noise alone would.
        // Average the linear ramp over each pulse segment for both sub states.
        const double source = c.pwmMode == PwmMode::manual ? 1.0
                              : (c.pwmMode == PwmMode::lfo ? c.pwmLfoStart : tone.level);
        const double width = std::clamp (0.5 - c.pwmDepth * source - c.narrowingStart + trim.pulseWidth, 0.02, 0.98);
        inputCoupling = 0.0;
        for (double sub : { -1.0, 1.0 })
            inputCoupling += 0.5 * (width * mixer (c, { 1.0 - width, 1.0, sub }, 0.0)
                                   + (1.0 - width) * mixer (c, { -width, -1.0, sub }, 0.0));
        outputCoupling = c.driveMakeup * vcf.settle (audible ? c.resonance * trim.resonance : 0.0);
        primed = false;
        dormant = false;
    }

    const double driftGain = 1.0 + c.drift * driftLevel * spread.level;
    const double envelopeTime = trim.envelopeTime * (1.0 + c.drift * driftEnvelopeTime * spread.envelopeTime);

    const double velocityGain = 1.0 - c.velocityToLevel * (1.0 - velocity);

    const auto gainAt = [&c] (double octaves) noexcept
    {
        const double hz = std::clamp (vcf_panel::referenceHz * std::exp2 (octaves), 4.0, 0.42 * c.sampleRate);
        return Vcf::integratorGain (hz, c.sampleRate);
    };

    double g = gainAt (heldCutoff);
    const double samplePeriod = 1.0 / c.sampleRate;
    const double resonanceTarget = c.resonance * trim.resonance;

    if (! primed)
    {
        resonance = resonanceTarget;
        primed = true;
    }

    const double resonanceStep = (resonanceTarget - resonance) / count;

    double pwmLfo = c.pwmLfoStart;
    const double pwmLfoStep = (c.pwmLfoEnd - c.pwmLfoStart) / count;
    double narrowing = c.narrowingStart;
    const double narrowingStep = (c.narrowingEnd - c.narrowingStart) / count;

    const double attack = std::min (1.0, c.attackCoefficient / envelopeTime);
    const double decay = std::min (1.0, c.decayCoefficient / envelopeTime);
    const double release = std::min (1.0, c.releaseCoefficient / envelopeTime);
    const double filterAttack = std::min (1.0, c.filterAttackCoefficient / envelopeTime);
    const double filterDecay = std::min (1.0, c.filterDecayCoefficient / envelopeTime);
    const double filterRelease = std::min (1.0, c.filterReleaseCoefficient / envelopeTime);
    const double vcaScale = velocityGain * trim.gain * driftGain / levels::vcaDrive;

    for (int i = 0; i < count; ++i)
    {
        resonance += resonanceStep;

        pwmLfo += pwmLfoStep;
        narrowing += narrowingStep;

        // The PWM slider scales whatever the mode switch selects (IC18, IC19
        // on panel board A): a fixed voltage, the LFO or this voice's envelope.
        const double pwmSource = c.pwmMode == PwmMode::manual ? 1.0
                                 : (c.pwmMode == PwmMode::lfo ? pwmLfo : tone.level);
        const double width = std::clamp (0.5 - c.pwmDepth * pwmSource - narrowing + trim.pulseWidth, 0.02, 0.98);
        const DcoWaves waves = dco.tick (nextIncrement(), width);
        double input = mixer (c, waves, noise[i]);

        // C5, the capacitor between mixer and filter: takes the pulse's DC away.
        inputCoupling += c.inputCouplingCoefficient * (input - inputCoupling);
        input += levels::thermalNoise * thermal.bipolar() - inputCoupling;

        envelope.step (attack, decay, release, c.sustain);
        filterEnvelope.step (filterAttack, filterDecay, filterRelease, c.filterSustain);

        toNextTurn -= samplePeriod;

        if (toNextTurn <= 0.0)
        {
            toNextTurn += filter_turns::round;
            heldCutoff = cutoffPlace (c);
            g = gainAt (heldCutoff);
        }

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
            vcaControl = std::max (0.0, (envelope.level - levels::vcaOpens) / (1.0 - levels::vcaOpens));

        if (vcaControl < tiny)
            vcaControl = 0.0;

        // Item 5-2 trims the VCA until its control alone gives no output.
        if (audible)
            mix[i] += vcaScale * vcaControl * (tanhFast (levels::vcaDrive * filtered + vcaOffset) - vcaOffsetTrim);
    }
}

} // namespace junomos
