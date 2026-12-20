#include "junomos/earlier_laws.h"

#include "junomos/lfo.h"
#include "junomos/output.h"
#include "junomos/panel_laws.h"
#include "junomos/voice.h"

#include <algorithm>
#include <cmath>

namespace junomos
{

namespace
{
    /** The laws of the first builds, as they were written then. */
    namespace first
    {
        double attackSeconds (double slider) noexcept { return 0.001 * std::pow (3000.0, slider / 10.0); }
        double decaySeconds (double slider) noexcept { return 0.002 * std::pow (6000.0, slider / 10.0); }
        double lfoHz (double slider) noexcept { return 0.3 + (22.0 - 0.3) * slider / 10.0; }
        double delaySpeed (double slider) noexcept { return std::pow (1000.0, (10.0 - slider) / 10.0); }

        double levelGain (double slider) noexcept
        {
            const double inverted = 15.0 * 39.0 / 150.0 - (39.0 / 15.0) * 0.5 * slider;
            return 1.0 / (1.0 + std::exp (inverted * 22.0 / 2222.0 / 0.02585));
        }

        constexpr double cutoffOctavesPerUnit = 1.4;
        constexpr double envelopeOctavesPerUnit = 1.112;
        constexpr double pulseNarrowingPerUnit = 0.045;
        constexpr double subPeakAtTen = 0.25;
        constexpr double bendCentsPerUnit = 70.0;
    }

    /** Where a slider has to stand for its law to give `wanted`: the law
        rises or falls all the way, so halving the travel finds it. Beyond
        what the slider reaches, the nearest end. */
    template <typename Law>
    double sliderFor (Law&& law, double wanted) noexcept
    {
        const bool rising = law (10.0) > law (0.0);
        double low = 0.0, high = 10.0;

        for (int step = 0; step < 40; ++step)
        {
            const double middle = 0.5 * (low + high);

            if ((law (middle) < wanted) == rising)
                low = middle;
            else
                high = middle;
        }

        return 0.5 * (low + high);
    }

    double slider (double value) noexcept { return std::clamp (value, 0.0, 10.0); }
}

Patch fromFirstLaws (const Patch& old) noexcept
{
    Patch patch = old;

    const auto attack = [] (double s) { return sliderFor (panel_laws::attackSeconds, first::attackSeconds (s)); };
    const auto decay = [] (double s) { return sliderFor (panel_laws::decaySeconds, first::decaySeconds (s)); };

    patch.attack = attack (old.attack);
    patch.decay = decay (old.decay);
    patch.release = decay (old.release);
    patch.filterAttack = attack (old.filterAttack);
    patch.filterDecay = decay (old.filterDecay);
    patch.filterRelease = decay (old.filterRelease);

    patch.lfoRate = sliderFor (Lfo::rateHz, first::lfoHz (old.lfoRate));
    patch.lfoDelay = sliderFor ([] (double s) { return lfo_circuit::delaySpeed.geometric (s); },
                                first::delaySpeed (old.lfoDelay));
    patch.vcaLevel = sliderFor (output_circuit::levelGain, first::levelGain (old.vcaLevel));

    // The cutoff keeps its place around FREQ 3, where both scales read 248 Hz.
    patch.vcfFreq = slider (vcf_panel::referenceSlider
                            + (old.vcfFreq - vcf_panel::referenceSlider) * first::cutoffOctavesPerUnit
                                  / vcf_panel::octavesPerUnit);
    patch.vcfEnv = slider (old.vcfEnv * first::envelopeOctavesPerUnit / vcf_panel::envelopeOctavesPerUnit);
    patch.vcfRes = sliderFor ([] (double s) { return panel_laws::resonance.straight (s); }, old.vcfRes);

    patch.pwm = sliderFor ([] (double s) { return panel_laws::pulseNarrowing.straight (s); },
                           first::pulseNarrowingPerUnit * old.pwm);
    patch.sub = slider (old.sub * first::subPeakAtTen / levels::subPeakAtTen);
    patch.bendDco = sliderFor (panel_laws::bendCents, first::bendCentsPerUnit * old.bendDco);
    return patch;
}

} // namespace junomos
