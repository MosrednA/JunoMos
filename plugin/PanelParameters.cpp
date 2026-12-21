#include "PanelParameters.h"


#include <array>
#include <cmath>
#include <type_traits>

namespace
{
    using junomos::Patch;

    template <double Patch::* field>
    constexpr PanelParameter slider (const char* id) noexcept
    {
        return { id, 0.0f, 10.0f, true,
                 [] (const Patch& patch) noexcept { return static_cast<float> (patch.*field); },
                 [] (Patch& patch, float value) noexcept { patch.*field = static_cast<double> (value); } };
    }

    template <bool Patch::* field>
    constexpr PanelParameter button (const char* id) noexcept
    {
        return { id, 0.0f, 1.0f, false,
                 [] (const Patch& patch) noexcept { return patch.*field ? 1.0f : 0.0f; },
                 [] (Patch& patch, float value) noexcept { patch.*field = value >= 0.5f; } };
    }

    /** A switch: the positions are numbered as the enum's values are, or as
        the number itself for the HPF. */
    template <auto field>
    constexpr PanelParameter positions (const char* id, int count) noexcept
    {
        return { id, 0.0f, static_cast<float> (count - 1), false,
                 [] (const Patch& patch) noexcept { return static_cast<float> (static_cast<int> (patch.*field)); },
                 [] (Patch& patch, float value) noexcept
                 {
                     using Kind = std::remove_cvref_t<decltype (patch.*field)>;
                     patch.*field = static_cast<Kind> (static_cast<int> (std::lround (value)));
                 } };
    }

    constexpr std::array<PanelParameter, 49> parameters { {
        positions<&Patch::range> (parameterId::dcoRange, 3),
        slider<&Patch::pwm> (parameterId::dcoPwm),
        button<&Patch::pulse> (parameterId::dcoPulse),
        button<&Patch::saw> (parameterId::dcoSaw),
        slider<&Patch::sub> (parameterId::dcoSub),
        slider<&Patch::noise> (parameterId::dcoNoise),
        slider<&Patch::vcfFreq> (parameterId::vcfFreq),
        slider<&Patch::vcfRes> (parameterId::vcfRes),
        positions<&Patch::vcfPolarity> (parameterId::vcfPolarity, 2),
        slider<&Patch::vcfEnv> (parameterId::vcfEnv),
        slider<&Patch::vcfKybd> (parameterId::vcfKybd),
        positions<&Patch::vcaMode> (parameterId::vcaMode, 2),
        slider<&Patch::vcaLevel> (parameterId::vcaLevel),
        slider<&Patch::attack> (parameterId::envAttack),
        slider<&Patch::decay> (parameterId::envDecay),
        slider<&Patch::sustain> (parameterId::envSustain),
        slider<&Patch::release> (parameterId::envRelease),
        slider<&Patch::dcoLfo> (parameterId::dcoLfo),
        positions<&Patch::pwmMode> (parameterId::dcoPwmMode, 3),
        positions<&Patch::hpf> (parameterId::hpfFreq, 4),
        slider<&Patch::vcfLfo> (parameterId::vcfLfo),
        slider<&Patch::lfoRate> (parameterId::lfoRate),
        slider<&Patch::lfoDelay> (parameterId::lfoDelay),
        positions<&Patch::lfoTrigger> (parameterId::lfoTrigMode, 2),
        button<&Patch::chorusI> (parameterId::chorusI),
        button<&Patch::chorusII> (parameterId::chorusII),
        slider<&Patch::bendDco> (parameterId::bendDco),
        slider<&Patch::bendVcf> (parameterId::bendVcf),
        positions<&Patch::assign> (parameterId::voiceAssign, 3),
        button<&Patch::legato> (parameterId::legato),
        slider<&Patch::portamento> (parameterId::portamento),
        slider<&Patch::unisonDetune> (parameterId::unisonDetune),
        slider<&Patch::velocityVca> (parameterId::velocityVca),
        slider<&Patch::velocityVcf> (parameterId::velocityVcf),
        slider<&Patch::aftertouchVcf> (parameterId::aftertouchVcf),
        button<&Patch::filterEnvelope> (parameterId::env2On),
        slider<&Patch::filterAttack> (parameterId::env2Attack),
        slider<&Patch::filterDecay> (parameterId::env2Decay),
        slider<&Patch::filterSustain> (parameterId::env2Sustain),
        slider<&Patch::filterRelease> (parameterId::env2Release),
        slider<&Patch::drive> (parameterId::vcfDrive),
        slider<&Patch::drift> (parameterId::drift),
        slider<&Patch::chorusDepth> (parameterId::chorusDepth),
        slider<&Patch::chorusNoise> (parameterId::chorusNoise),
        positions<&Patch::lfo2Target> (parameterId::lfo2Target, junomos::lfo2TargetCount),
        slider<&Patch::lfo2Depth> (parameterId::lfo2Depth),
        positions<&Patch::lfo2Wave> (parameterId::lfo2Wave, 5),
        positions<&Patch::lfo2Clock> (parameterId::lfo2Clock, 13),
        slider<&Patch::lfo2Rate> (parameterId::lfo2Rate),
    } };
}

std::span<const PanelParameter> panelParameters() noexcept
{
    return parameters;
}
