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

    // For playing; not part of a preset.
    inline constexpr auto hold = "hold";
    inline constexpr auto arpOn = "arpOn";
    inline constexpr auto arpMode = "arpMode";
    inline constexpr auto arpRange = "arpRange";
    inline constexpr auto arpRate = "arpRate";
    inline constexpr auto arpClock = "arpClock";
    inline constexpr auto arpGate = "arpGate";

    // The extras, added after the arpeggio; part of a preset again.
    inline constexpr auto voiceAssign = "voiceAssign";
    inline constexpr auto legato = "legato";
    inline constexpr auto portamento = "portamento";
    inline constexpr auto unisonDetune = "unisonDetune";
    inline constexpr auto velocityVca = "velocityVca";
    inline constexpr auto velocityVcf = "velocityVcf";
    inline constexpr auto aftertouchVcf = "aftertouchVcf";

    // The second set of extras.
    inline constexpr auto env2On = "env2On";
    inline constexpr auto env2Attack = "env2Attack";
    inline constexpr auto env2Decay = "env2Decay";
    inline constexpr auto env2Sustain = "env2Sustain";
    inline constexpr auto env2Release = "env2Release";
    inline constexpr auto vcfDrive = "vcfDrive";
    inline constexpr auto drift = "drift";
    inline constexpr auto chorusDepth = "chorusDepth";
    inline constexpr auto chorusNoise = "chorusNoise";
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

/** Every control that belongs to a patch, in the order the parameters were
    added. HOLD and the arpeggio are not among them: they are for playing,
    and a preset leaves them alone. */
std::span<const PanelParameter> panelParameters() noexcept;

/** Which reading of the sliders a saved panel was made with. Builds up to
    2026-12-20 wrote no number in a session and version 1 in a preset file:
    both are 1 here. From 2 on the sliders follow the recorded instrument
    (junomos/panel_laws.h). */
inline constexpr int panelLaws = 2;

/** Where a control has to stand now to give what `saved` gave in a build
    with the first laws (junomos/earlier_laws.h). */
float movedFromFirstLaws (const PanelParameter& parameter, float saved) noexcept;
