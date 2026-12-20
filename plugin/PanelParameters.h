#pragma once

#include <span>

#include "junomos/patch.h"

/** The ids of the plugin's parameters. They are permanent once a build has
    been used in a DAW project, and they are also the names in a preset file. */
namespace parameterId
{
    inline constexpr auto dcoRange = "dcoRange";
    inline constexpr auto dcoPwm = "dcoPwm";
    inline constexpr auto dcoPulse = "dcoPulse";
    inline constexpr auto dcoSaw = "dcoSaw";
    inline constexpr auto dcoSub = "dcoSub";
    inline constexpr auto dcoNoise = "dcoNoise";
    inline constexpr auto vcfFreq = "vcfFreq";
    inline constexpr auto vcfRes = "vcfRes";
    inline constexpr auto vcfPolarity = "vcfPolarity";
    inline constexpr auto vcfEnv = "vcfEnv";
    inline constexpr auto vcfKybd = "vcfKybd";
    inline constexpr auto vcaMode = "vcaMode";
    inline constexpr auto vcaLevel = "vcaLevel";
    inline constexpr auto envAttack = "envAttack";
    inline constexpr auto envDecay = "envDecay";
    inline constexpr auto envSustain = "envSustain";
    inline constexpr auto envRelease = "envRelease";
    inline constexpr auto dcoLfo = "dcoLfo";
    inline constexpr auto dcoPwmMode = "dcoPwmMode";
    inline constexpr auto hpfFreq = "hpfFreq";
    inline constexpr auto vcfLfo = "vcfLfo";
    inline constexpr auto lfoRate = "lfoRate";
    inline constexpr auto lfoDelay = "lfoDelay";
    inline constexpr auto lfoTrigMode = "lfoTrigMode";
    inline constexpr auto chorusI = "chorusI";
    inline constexpr auto chorusII = "chorusII";
    inline constexpr auto bendDco = "bendDco";
    inline constexpr auto bendVcf = "bendVcf";
}

/** One control of the panel: where its parameter sits in a patch. Values are
    in the parameter's own unit: 0 to 10 for a slider, 0 or 1 for a button,
    the index of the position for a switch. */
struct PanelParameter
{
    const char* id;
    float minimum;
    float maximum;
    float (*get) (const junomos::Patch&) noexcept;
    void (*set) (junomos::Patch&, float) noexcept;
};

/** Every control of the panel, in the order the parameters were added. */
std::span<const PanelParameter> panelParameters() noexcept;
