#pragma once

#include "junomos/dco.h"
#include "junomos/math.h"
#include "junomos/patch.h"
#include "junomos/vcf.h"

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

    /** An estimate. The sub oscillator's transistor (TR4) chops the voltage
        of the SUB slider, which arrives through R30 (33k), and the result
        reaches the mixer through a diode (D1) and R22 (47k). How large that
        swing is at the mixer could not be worked out from the scan. */
    inline constexpr double subPeakAtTen = 0.25;

    /** Standard deviation of the noise at 10 over the oversampled band. The
        noise reaches the mixer through R21 (39k). Item 6 trims it to
        4 V p-p on a scope; how wide that noise is cannot be read from the
        notes, so this is set by ear and may move. */
    inline constexpr double noiseAtTen = 0.20;

    /** The VCA is the same kind of amplifier as the resonance one, behind
        56k + 10k (trimmer at its middle) across 470 ohm. */
    inline constexpr double vcaDrive = 0.87;

    /** Noise at the filter input, 83 dB under the sawtooth: what starts
        self-oscillation. An estimate; the notes give no figure. */
    inline constexpr double thermalNoise = 2.0e-5;
}

/** The cutoff scale of the panel, from the test patches in the Service Notes
    (table 6, items 8-2, 8-4, 8-7 and 8-9). */
namespace vcf_panel
{
    /** FREQ at 3 is tuned to 248 Hz (patch 84). */
    inline constexpr double referenceHz = 248.0;
    inline constexpr double referenceSlider = 3.0;

    /** FREQ at 3.5 centres an LFO sweep of 40-50 Hz to 4-5 kHz (patch 87),
        about 450 Hz: between 1.4 and 2.0 octaves per unit. The lower figure
        is used; the upper end of the slider is far above hearing either way. */
    inline constexpr double octavesPerUnit = 1.4;

    /** ENV at 10 with full sustain takes FREQ 0 to 30 kHz (patch 93). */
    inline constexpr double envelopeOctavesPerUnit = 1.112;

    /** KYBD at 10 moves the cutoff one octave per octave around C4: 248 Hz
        on C4, 992 Hz on C6 (patch 84 with KYBD at 10). */
    inline constexpr int keyFollowPivot = 60;
}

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

    double cutoffOctaves = 0.0;

    /** LFO and bender on the cutoff, in octaves. */
    double modulationOctaves = 0.0;
    double envelopeOctaves = 0.0;
    double keyFollow = 0.0;
    double resonance = 0.0;

    double attackCoefficient = 1.0;
    double decayCoefficient = 1.0;
    double releaseCoefficient = 1.0;
    double sustain = 1.0;

    bool gateVca = false;
    double vcaCoefficient = 1.0;
    double inputCouplingCoefficient = 0.0;
    double outputCouplingCoefficient = 0.0;

    /** With resonance near self-oscillation the filters keep running between
        notes, as they do in the instrument, so a note starts with the
        oscillation already at full level. */
    bool keepFiltersRunning = false;
};

/** One of the six channels: oscillator, filter, envelope and VCA. */
class Voice
{
public:
    void prepare (int index) noexcept;
    void noteOn (int note, std::uint64_t order) noexcept;
    void noteOff() noexcept;

    /** Stops the voice at once, whatever it was doing. */
    void silence() noexcept;

    bool held() const noexcept { return gate; }
    bool sounding() const noexcept;
    int note() const noexcept { return key; }
    std::uint64_t order() const noexcept { return startOrder; }

    /** Adds `count` oversampled samples to `mix`. `noise` is the one noise
        source all voices share. */
    void render (double* mix, const double* noise, int count, const VoiceControl&) noexcept;

private:
    enum class Stage
    {
        idle,
        attack,
        decay,
        release
    };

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

    Dco dco;
    Vcf vcf;
    Random thermal;
    Trim trim {};

    int key = 60;
    bool gate = false;
    std::uint64_t startOrder = 0;

    Stage stage = Stage::idle;
    double envelope = 0.0;
    double vcaControl = 0.0;

    double g = 0.0;
    double resonance = 0.0;
    bool primed = false;

    /** Not rendered in the last stretch; see render(). */
    bool dormant = true;

    double inputCoupling = 0.0;
    double outputCoupling = 0.0;
};

} // namespace junomos
