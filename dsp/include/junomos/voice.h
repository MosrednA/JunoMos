#pragma once

#include "junomos/dco.h"
#include "junomos/math.h"
#include "junomos/patch.h"
#include "junomos/vcf.h"

#include <cmath>
#include <cstdint>

namespace junomos
{

/** Signal levels at the filter input, in the filter's own unit (see vcf.h),
    worked out from the mixer on the CPU board (Service Notes p. 9).

    The 12 V p-p sawtooth reaches the mixer node through 15k + 68k against
    about 4.4k, which leaves 0.6 V p-p; 10k into the first 526 ohm node makes
    that a peak of 0.3 differential-pair units. Uncertain by about 20 %: the
    exact loading of the mixer node could not be read from the scan. */
namespace levels
{
    inline constexpr double sawPeak = 0.30;

    /** An estimate: as loud as the sawtooth. Item 5-1 trims the VCA until a
        50 % pulse reads 4 V p-p behind it, which says nothing about how hard
        the pulse drives the filter. */
    inline constexpr double pulsePeak = 0.30;

    /** The sub oscillator's transistor (TR4) chops the voltage of the SUB
        slider, which arrives through R30 (33k), and the result reaches the
        mixer through a diode (D1) and R22 (47k). How large that swing is at
        the mixer could not be worked out from the scan. On the recorded
        instrument (see panel_laws.h) SUB at 10 on its own is 0.4 dB under
        the pulse on its own, which is this. */
    inline constexpr double subPeakAtTen = 0.286;

    /** Standard deviation of the noise at 10 as it reaches the mixer, where
        it arrives through R21 (39k). Item 6 trims it to 4 V p-p on a scope,
        which does not say how wide it is. On the recorded instrument NOISE
        at 10 on its own is 7.8 dB under the pulse on its own (RMS up to
        22 kHz); this gives that. */
    inline constexpr double noiseAtTen = 0.137;

    /** The noise is not white. Third-octave levels of the recorded takes
        fall away from white as one low-pass at 4 kHz does (0.7 dB at 2 kHz,
        2.7 dB at 4 kHz, 6.9 dB at 8 kHz); below 1 kHz they are level down
        to 40 Hz. Fitted to those takes; the noise source's own circuit was
        not read from the notes. */
    inline constexpr double noiseLowPassHz = 4000.0;

    /** The VCA is the same kind of amplifier as the resonance one, behind
        56k + 10k (trimmer at its middle) across 470 ohm. */
    inline constexpr double vcaDrive = 0.87;

    /** With the switch at ENV the VCA is shut until the envelope passes this
        part of its height, so a note ends rather than fading for ever.
        Fitted to eight takes of DECAY and RELEASE on a recorded instrument:
        0.016 to 0.03, five of them at 0.018 or 0.019
        (docs/factory-deepdive.md, "The ends of the notes"). */
    inline constexpr double vcaOpens = 0.019;

    /** Noise at the filter input, 83 dB under the sawtooth: what starts
        self-oscillation. An estimate; the notes give no figure. */
    inline constexpr double thermalNoise = 2.0e-5;
}

/** The cutoff scale of the panel, from the test patches in the Service Notes
    (table 6, items 8-2, 8-4, 8-7 and 8-9). */
namespace vcf_panel
{
    /** Test program 84 is tuned to 248 Hz (item 8-2). */
    inline constexpr double referenceHz = 248.0;

    /** A test program's FREQ at 3.5 centres an LFO sweep of 40-50 Hz to
        4-5 kHz (patch 87), about 450 Hz: between 1.4 and 2.0 octaves per
        unit. On the recorded instrument (see panel_laws.h) the cutoff reads
        63 Hz, 1.30 kHz and 18.1 kHz at 2.5, 5 and 7.5: 1.63 octaves per
        unit, give or take 0.1 for sliders set by hand. With 1.6 the sweep
        of patch 87 runs from 43 Hz to 4.3 kHz. */
    inline constexpr double octavesPerUnit = 1.6;

    /** Where the 248 Hz of test program 84 lies on the panel. Table 6
        prints that program's FREQ as 3, but a test program is held in ROM
        and the panel's sliders have no relation to it (p. 22), so the notes
        do not say where the panel's own 3 is. Read from instruments: in
        recordings of the factory patches on two JUNO-60s (2026-12-21,
        docs/factory-deepdive.md) seven patches whose filter stands still
        have it 0.52 octave under a panel 3 at 248 Hz, between 0.31 and
        0.76; on all 47 patches the distance is lowest and flat from 0.55
        to 0.70. The instrument of the dry recordings is an octave under.
        With 0.55 the panel's 3 is 169 Hz. */
    inline constexpr double octavesUnderTestProgram = 0.55;
    inline constexpr double testProgramSlider = 3.0;
    inline constexpr double referenceSlider = testProgramSlider + octavesUnderTestProgram / octavesPerUnit;

    /** ENV at 10 with full sustain takes a test program's FREQ 0 to 30 kHz
        (patch 93). That FREQ is 8.9 Hz, 11.72 octaves below it. What the
        slider does under 10 is panel_laws::filterEnvelope. */
    inline constexpr double envelopeOctaves = 11.72;

    /** The envelope reaches the cutoff through an amplifier that flattens
        its top: IC23 on panel board A (PDF p. 23), a BA662 fed through 75k
        over 470 ohm with nothing to straighten it, so what comes out is the
        tanh of what goes in over twice the thermal voltage. With the
        envelope at 10 V that is 1.2 at its top. The 10 V is an estimate (the
        notes print no figure); recordings of 46 factory patches are matched
        best between 0.8 and 1.2 (docs/factory-deepdive.md). The LFO and the
        key voltage pass such an amplifier too, but are divided further and
        hardly bend. */
    inline constexpr double envelopeVolts = 10.0;
    inline constexpr double envelopeDivider = 470.0 / (75.0e3 + 470.0);
    inline constexpr double thermalVolts = 0.026;
    inline constexpr double envelopeDrive = envelopeVolts * envelopeDivider / (2.0 * thermalVolts);

    /** The part of the depth an envelope at `level` (0 to 1) gives: 0.64
        half way, all of it at the top. */
    inline const double envelopeTop = std::tanh (envelopeDrive);

    inline double bentEnvelope (double level) noexcept
    {
        return std::tanh (envelopeDrive * level) / envelopeTop;
    }

    /** KYBD at 10 moves the cutoff one octave per octave around C4: 248 Hz
        on C4, 992 Hz on C6 (patch 84 with KYBD at 10). What it follows is
        the voltage that also sets the sawtooth's charging current, so that
        the wave is as tall at every pitch (notes p. 14, figures 1 and 2:
        one CV for the waveform and the VCF). That voltage has RANGE in it:
        at 16' the same key is an octave lower for the filter, at 4' an
        octave higher. The recordings agree: without it a 4' and a 16'
        patch stand 1.6 octaves apart, with it 0.1 (docs/factory-deepdive.md). */
    inline constexpr int keyFollowPivot = 60;
}

/** The processor serves the six filters in turns. One line carries the sum of
    FREQ, ENV, LFO, KYBD and the bender for one channel after another (IC32
    and IC47, CPU board, PDF p. 3; notes p. 15, figure 4), and a capacitor
    holds each filter's share until its next turn. So a filter stands still
    and then jumps. */
namespace filter_turns
{
    /** From channel to channel: item 10's picture of TP7. */
    inline constexpr double width = 50.0e-6;

    /** From a key to the first channel's turn, and from turn to turn. The
        notes give neither. In recordings of factory patches the whistle of 72
        Percussive Sound 2 jumps 0.3 to 0.5 ms after its sound begins, and the
        clicks of the three organs agree; the round fits anywhere between
        0.75 and 1.75 ms (docs/factory-deepdive.md, "The filter is served in
        turns"). */
    inline constexpr double first = 0.3e-3;
    inline constexpr double round = 1.25e-3;
}

/** One envelope of the instrument: attack, decay to the sustain level,
    release. Its times come in as the share of the way that is covered in
    one sample. */
struct Envelope
{
    enum class Stage
    {
        idle,
        attack,
        decay,
        release
    };

    /** The charge stops at 1 (Service Notes fig. 38). Fitting the rise on
        twelve open-filter takes gives a target of 1.73 to 1.77 times that
        level, including the VCA. See docs/against-the-instrument.md. */
    static constexpr double attackTarget = 1.75;
    static constexpr double silent = 1.0e-5;

    /** Far below anything audible, far above the numbers a processor slows
        down on. */
    static constexpr double tiny = 1.0e-12;

    Stage stage = Stage::idle;
    double level = 0.0;

    void start() noexcept { stage = Stage::attack; }

    void release() noexcept
    {
        if (stage != Stage::idle)
            stage = Stage::release;
    }

    void stop() noexcept
    {
        stage = Stage::idle;
        level = 0.0;
    }

    void step (double attack, double decay, double releaseRate, double sustain) noexcept
    {
        switch (stage)
        {
            case Stage::attack:
                level += attack * (attackTarget - level);

                if (level >= 1.0)
                {
                    level = 1.0;
                    stage = Stage::decay;
                }
                break;

            case Stage::decay:
                level += decay * (sustain - level);

                // With SUSTAIN at 0: arrive, rather than halve for ever.
                if (level < tiny)
                    level = 0.0;
                break;

            case Stage::release:
                level -= releaseRate * level;

                if (level < silent)
                {
                    level = 0.0;
                    stage = Stage::idle;
                }
                break;

            case Stage::idle:
                break;
        }
    }
};

/** What a voice needs for one stretch of samples: the panel, smoothed and
    converted to the units the voice works in. Shared by the six voices. */
struct VoiceControl
{
    double sampleRate = 192000.0;
    double masterHz = masterOscillatorHz;
    int transpose = 0;

    double sawLevel = 0.0;
    double pulseLevel = 0.0;
    double subLevel = 0.0;
    double noiseLevel = 0.0;
    double subLoad = 0.0;
    double pulseLoad = 0.0;

    /** The master oscillator against its nominal pitch, at the start and the
        end of the stretch: the LFO and the bender move all six voices. */
    double pitchRatioStart = 1.0;
    double pitchRatioEnd = 1.0;

    /** How far PWM at its present setting narrows the pulse (0 to 0.45 of
        the cycle), and what it is multiplied by: the LFO as 0 to 1, the
        envelope, or 1 in manual. */
    double pwmDepth = 0.0;
    PwmMode pwmMode = PwmMode::manual;
    double pwmLfoStart = 0.5;
    double pwmLfoEnd = 0.5;

    /** How much further LFO 2 narrows the pulse, in the same part of the
        cycle. */
    double narrowingStart = 0.0;
    double narrowingEnd = 0.0;

    double cutoffOctaves = 0.0;

    /** Both LFOs, bender and aftertouch on the cutoff, in octaves. */
    double modulationOctaves = 0.0;
    double envelopeOctaves = 0.0;
    double keyFollow = 0.0;
    double resonance = 0.0;

    double attackCoefficient = 1.0;
    double decayCoefficient = 1.0;
    double releaseCoefficient = 1.0;
    double sustain = 1.0;

    /** ENV 2: whether the filter has an envelope of its own, and its times
        and sustain in the same units as the first one's. */
    bool filterEnvelope = false;
    double filterAttackCoefficient = 1.0;
    double filterDecayCoefficient = 1.0;
    double filterReleaseCoefficient = 1.0;
    double filterSustain = 1.0;

    /** GATE: how fast the VCA opens with the key and closes after it
        (Voice::render says where the two come from). */
    bool gateVca = false;
    double gateOpenCoefficient = 1.0;
    double gateCloseCoefficient = 1.0;
    double inputCouplingCoefficient = 0.0;
    double outputCouplingCoefficient = 0.0;

    /** With resonance near self-oscillation the filters keep running between
        notes, as they do in the instrument, so a note starts with the
        oscillation already at full level. */
    bool keepFiltersRunning = false;

    /** The extras. How far a voice's pitch moves towards its key in one
        stretch (1 jumps there); how far the voices of UNISON are spread, the
        outer two this many cents either way (0 outside UNISON); and how much
        a key's velocity sets its level and its filter envelope's amount, 0
        to 1. */
    double glideCoefficient = 1.0;
    double unisonCents = 0.0;
    double velocityToLevel = 0.0;
    double velocityToEnvelope = 0.0;

    /** DRIFT, 0 to 1. The wander is low-passed noise: `driftCoefficient` is
        the low-pass's step for one stretch and `driftNormal` brings what it
        gives back to a standard deviation of 1. */
    double drift = 0.0;
    double driftCoefficient = 0.0;
    double driftNormal = 0.0;

    /** DRIVE: what the filter's output is multiplied by, to win back part
        of the level that DRIVE takes from or adds to its input. */
    double driveMakeup = 1.0;
};

/** One of the six channels: oscillator, filter, envelope and VCA. */
class Voice
{
public:
    void prepare (int index) noexcept;

    /** Starts the envelope for a key, from where it is. `velocity` is 0 to 1. */
    void noteOn (int note, std::uint64_t order, double velocity) noexcept;

    /** Moves a held voice to another key without starting its envelope
        again: LEGATO. */
    void changeNote (int note) noexcept;

    void noteOff() noexcept;

    /** Stops the voice at once, whatever it was doing. */
    void silence() noexcept;

    /** Takes the channel out of use: silent, and its filter starts afresh
        with its next key. */
    void rest() noexcept;

    bool held() const noexcept { return gate; }
    bool sounding() const noexcept;
    int note() const noexcept { return key; }
    std::uint64_t order() const noexcept { return startOrder; }

    /** Adds `count` oversampled samples to `mix`. `noise` is the one noise
        source all voices share. */
    void render (double* mix, const double* noise, int count, const VoiceControl&) noexcept;

private:
    /** Where the trimmers of this channel ended up: each stays inside the
        tolerance the adjustment procedure allows. */
    struct Trim
    {
        double cutoffOctaves;
        double resonance;
        double pulseWidth;
        double gain;
        double envelopeTime;
    };

    /** The offsets of this channel's chips, in millivolts between the two
        inputs of a differential pair: the filter's five, then the VCA. */
    struct ChipOffsets
    {
        Vcf::Offsets filter;
        double vca;
    };

    /** How this channel differs from the others with DRIFT at 10, each -1 to
        1 of the full spread. Our choice: the instrument's channels differ
        only within the trims and the offsets above. */
    struct Spread
    {
        double cutoff;
        double envelopeTime;
        double level;
    };

    /** ENV 2 when the filter has it, and so for PWM in its ENV position:
        the envelope that shapes the tone. */
    const Envelope& toneEnvelope (const VoiceControl& c) const noexcept { return c.filterEnvelope ? filterEnvelope : envelope; }

    /** Where the panel, the key and the envelope put the cutoff at this
        moment, in octaves from vcf_panel::referenceHz. */
    double cutoffPlace (const VoiceControl&) const noexcept;

    Dco dco;
    Vcf vcf;
    Random thermal;
    Trim trim {};
    Spread spread {};

    /** The VCA's offset in units of its differential pair, and what it alone
        gives, which the trimmer of item 5-2 takes away. */
    double vcaOffset = 0.0;
    double vcaOffsetTrim = 0.0;

    int key = 60;
    double velocity = 1.0;
    bool gate = false;

    /** Where PORTAMENTO has the pitch, in keys; `pitched` once a key has
        been played. */
    double pitchNote = 60.0;
    bool pitched = false;

    /** Where this channel sits in UNISON, -1 to 1. */
    double unisonSpread = 0.0;
    std::uint64_t startOrder = 0;

    /** ENV, and ENV 2, which runs along with it whether the filter uses it
        or not. */
    Envelope envelope;
    Envelope filterEnvelope;
    double vcaControl = 0.0;

    /** DRIFT's wander of pitch and cutoff, standard deviation 1. */
    Random driftSource;
    double pitchWander = 0.0;
    double cutoffWander = 0.0;

    /** The cutoff this channel's filter was given in its last turn, the time
        from a key to its turn and the time left until the next one. */
    double heldCutoff = 0.0;
    double firstTurn = 0.0;
    double toNextTurn = 0.0;

    double resonance = 0.0;
    bool primed = false;

    /** The filter and coupling capacitors slept in the last stretch.
        After the first key the counter keeps running. */
    bool dormant = true;

    double inputCoupling = 0.0;
    double outputCoupling = 0.0;
};

} // namespace junomos
