#include "junomos/presets.h"

#include <array>

namespace junomos
{

const char* tagName (Tag tag) noexcept
{
    switch (tag)
    {
        case Tag::pad:     return "Pad";
        case Tag::strings: return "Strings";
        case Tag::brass:   return "Brass";
        case Tag::bass:    return "Bass";
        case Tag::lead:    return "Lead";
        case Tag::keys:    return "Keys";
        case Tag::pluck:   return "Pluck";
        case Tag::organ:   return "Organ";
        case Tag::effect:  return "FX";
        case Tag::warm:    return "Warm";
        case Tag::bright:  return "Bright";
        case Tag::moving:  return "Motion";
    }

    return "";
}

namespace
{
    using enum Tag;

    // Each patch is the panel written out, in the order of the panel: only
    // what differs from a sawtooth through the half-open filter is named.
    // VCA LEVEL evens them out as far as it reaches: down for full chords of
    // bright sounds, up for basses, leads and dark pads.
    const std::array<FactoryPreset, 14> presets { {
        { "Init Saw", { bright },
          Patch { .chorusI = true } },

        { "String Ensemble", { strings, pad, warm },
          Patch { .lfoRate = 0.8, .pwm = 5.0, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 6.2, .vcfRes = 0.5, .vcfEnv = 0.5, .vcfKybd = 5.0,
                  .vcaLevel = 5.5,
                  .attack = 6.5, .decay = 6.0, .sustain = 8.5, .release = 6.2, .chorusI = true } },

        { "PWM Pad", { pad, moving },
          Patch { .lfoRate = 0.5, .pwm = 6.5, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .sub = 3.0,
                  .vcfFreq = 5.2, .vcfRes = 1.5, .vcfEnv = 2.5, .vcfKybd = 4.0,
                  .attack = 7.0, .decay = 7.5, .sustain = 7.0, .release = 7.0, .chorusII = true } },

        { "Warm Pad", { pad, warm },
          Patch { .sub = 3.5,
                  .vcfFreq = 4.8, .vcfRes = 1.0, .vcfEnv = 3.0, .vcfKybd = 4.0,
                  .vcaLevel = 10.0,
                  .attack = 6.8, .decay = 8.0, .sustain = 6.0, .release = 7.2, .chorusI = true } },

        { "Slow Sweep", { pad, moving, effect },
          Patch { .pwm = 3.0, .pulse = true,
                  .vcfFreq = 2.5, .vcfRes = 6.5, .vcfEnv = 6.5, .vcfKybd = 3.0,
                  .attack = 8.8, .decay = 9.0, .sustain = 3.5, .release = 7.5, .chorusI = true } },

        { "Glass Voices", { pad, bright },
          Patch { .lfoRate = 2.4, .lfoDelay = 8.0, .dcoLfo = 0.3, .pwm = 7.5, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.8, .vcfRes = 4.5, .vcfEnv = 1.0, .vcfKybd = 7.0,
                  .vcaLevel = 9.0,
                  .attack = 6.0, .decay = 6.0, .sustain = 8.0, .release = 6.5, .chorusII = true } },

        { "Brass", { brass, bright },
          Patch { .vcfFreq = 3.4, .vcfRes = 1.2, .vcfEnv = 5.5, .vcfKybd = 5.5,
                  .vcaLevel = 10.0,
                  .attack = 4.8, .decay = 6.2, .sustain = 6.0, .release = 3.8, .chorusI = true } },

        { "Vibrato Lead", { lead, bright },
          Patch { .lfoRate = 2.5, .lfoDelay = 8.0, .dcoLfo = 0.6, .pwm = 2.0, .pulse = true,
                  .vcfFreq = 6.3, .vcfRes = 3.0, .vcfEnv = 2.0, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 1.0, .decay = 5.0, .sustain = 8.0, .release = 3.5 } },

        { "Soft Keys", { keys, warm },
          Patch { .pwm = 5.5, .pulse = true, .saw = false, .sub = 2.0,
                  .vcfFreq = 4.4, .vcfRes = 1.0, .vcfEnv = 3.8, .vcfKybd = 7.0,
                  .vcaLevel = 10.0,
                  .attack = 0.5, .decay = 7.2, .sustain = 2.0, .release = 5.5, .chorusI = true } },

        { "Organ", { organ, keys },
          Patch { .pulse = true, .saw = false, .sub = 8.0, .hpf = 1,
                  .vcfFreq = 6.2, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 5.0,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusII = true } },

        { "Pluck", { pluck, bright },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 3.6, .vcfRes = 4.0, .vcfEnv = 5.8, .vcfKybd = 7.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.6, .sustain = 0.0, .release = 4.6, .chorusI = true } },

        { "Sub Bass", { bass, warm },
          Patch { .range = Range::sixteenFoot, .pulse = true, .saw = false, .sub = 10.0,
                  .vcfFreq = 3.8, .vcfRes = 1.5, .vcfEnv = 3.5, .vcfKybd = 4.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.5, .sustain = 4.0, .release = 2.5 } },

        { "Rubber Bass", { bass, moving },
          Patch { .range = Range::sixteenFoot, .sub = 4.0,
                  .vcfFreq = 2.4, .vcfRes = 7.2, .vcfEnv = 5.5, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.8, .sustain = 1.0, .release = 3.0 } },

        { "Sea Wind", { effect, moving },
          Patch { .lfoRate = 0.1, .saw = false, .noise = 10.0,
                  .vcfFreq = 5.0, .vcfRes = 8.0, .vcfEnv = 0.0, .vcfLfo = 3.5, .vcfKybd = 0.0,
                  .vcaLevel = 10.0,
                  .attack = 8.0, .decay = 5.0, .sustain = 10.0, .release = 8.0, .chorusI = true } },
    } };
}

std::span<const FactoryPreset> factoryPresets() noexcept
{
    return presets;
}

} // namespace junomos
