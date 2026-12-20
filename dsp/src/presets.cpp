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
    const std::array<FactoryPreset, 64> presets { {
        { "Init Saw", { bright },
          Patch { .chorusI = true } },

        { "String Ensemble", { strings, pad, warm },
          Patch { .lfoRate = 4.1, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.8, .vcfRes = 1.4, .vcfEnv = 0.47, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 4.8, .decay = 3.7, .sustain = 8.5, .release = 3.8, .chorusI = true } },

        { "PWM Pad", { pad, moving },
          Patch { .lfoRate = 3.4, .pwm = 6.9, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .sub = 2.6,
                  .vcfFreq = 4.93, .vcfRes = 3.0, .vcfEnv = 2.37, .vcfKybd = 4.0,
                  .attack = 5.6, .decay = 5.1, .sustain = 7.0, .release = 4.6, .chorusII = true } },

        { "Warm Pad", { pad, warm },
          Patch { .sub = 3.1,
                  .vcfFreq = 4.58, .vcfRes = 2.6, .vcfEnv = 2.85, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 5.2, .decay = 5.9, .sustain = 6.0, .release = 4.8, .chorusI = true } },

        { "Slow Sweep", { pad, moving, effect },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 2.56, .vcfRes = 6.8, .vcfEnv = 6.17, .vcfKybd = 3.0,
                  .attack = 8.4, .decay = 7.5, .sustain = 3.5, .release = 5.1, .chorusI = true } },

        { "Glass Voices", { pad, bright },
          Patch { .lfoRate = 6.0, .lfoDelay = 6.2, .dcoLfo = 0.3, .pwm = 7.7, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.45, .vcfRes = 5.3, .vcfEnv = 0.95, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 4.3, .decay = 3.7, .sustain = 8.0, .release = 4.1, .chorusII = true } },

        { "Brass", { brass, bright },
          Patch { .vcfFreq = 3.35, .vcfRes = 2.7, .vcfEnv = 5.22, .vcfKybd = 5.5,
                  .vcaLevel = 7.4,
                  .attack = 3.0, .decay = 3.8, .sustain = 6.0, .release = 2.0, .chorusI = true } },

        { "Vibrato Lead", { lead, bright },
          Patch { .lfoRate = 6.1, .lfoDelay = 6.2, .dcoLfo = 0.6, .pwm = 3.2, .pulse = true,
                  .vcfFreq = 5.89, .vcfRes = 4.2, .vcfEnv = 1.9, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.6, .decay = 2.7, .sustain = 8.0, .release = 1.8 } },

        { "Soft Keys", { keys, warm },
          Patch { .pwm = 6.0, .pulse = true, .saw = false, .sub = 1.7,
                  .vcfFreq = 4.23, .vcfRes = 2.6, .vcfEnv = 3.61, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 4.8, .sustain = 2.0, .release = 3.2, .chorusI = true } },

        { "Organ", { organ, keys },
          Patch { .pulse = true, .saw = false, .sub = 7.0, .hpf = 1,
                  .vcfFreq = 5.8, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 6.2,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusII = true } },

        { "Pluck", { pluck, bright },
          Patch { .pwm = 4.8, .pulse = true,
                  .vcfFreq = 3.53, .vcfRes = 5.0, .vcfEnv = 5.5, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.4, .sustain = 0.0, .release = 2.4, .chorusI = true } },

        { "Sub Bass", { bass, warm },
          Patch { .range = Range::sixteenFoot, .pulse = true, .saw = false, .sub = 8.7,
                  .vcfFreq = 3.7, .vcfRes = 3.0, .vcfEnv = 3.32, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.2, .sustain = 4.0, .release = 1.3 } },

        { "Rubber Bass", { bass, moving },
          Patch { .range = Range::sixteenFoot, .sub = 3.5,
                  .vcfFreq = 2.48, .vcfRes = 7.3, .vcfEnv = 5.22, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.5, .sustain = 1.0, .release = 1.6 } },

        { "Sea Wind", { effect, moving },
          Patch { .lfoRate = 2.1, .saw = false, .noise = 10.0,
                  .vcfFreq = 4.75, .vcfRes = 8.0, .vcfEnv = 0.0, .vcfLfo = 3.5, .vcfKybd = 0.0,
                  .vcaLevel = 4.4,
                  .attack = 7.3, .decay = 2.7, .sustain = 10.0, .release = 5.9, .chorusI = true } },

        // Pads.
        { "Analog Dawn", { pad, warm, moving },
          Patch { .lfoRate = 3.6, .pwm = 4.8, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 1.7,
                  .vcfFreq = 4.05, .vcfRes = 3.8, .vcfEnv = 3.32, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 6.4, .decay = 6.7, .sustain = 6.0, .release = 5.1, .chorusII = true } },

        { "Dark Velvet", { pad, warm },
          Patch { .sub = 4.4,
                  .vcfFreq = 3.53, .vcfRes = 2.6, .vcfEnv = 1.9, .vcfKybd = 3.0,
                  .vcaLevel = 7.4,
                  .attack = 5.6, .decay = 5.9, .sustain = 8.0, .release = 5.1, .chorusII = true } },

        { "Shimmer Pad", { pad, bright, moving },
          Patch { .lfoRate = 5.1, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 2,
                  .vcfFreq = 6.33, .vcfRes = 4.2, .vcfEnv = 1.42, .vcfKybd = 6.0,
                  .vcaLevel = 6.7,
                  .attack = 5.6, .decay = 4.6, .sustain = 9.0, .release = 5.1, .chorusII = true } },

        { "Choir Pad", { pad, warm },
          Patch { .lfoRate = 4.3, .pwm = 7.3, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 4.4, .vcfRes = 5.0, .vcfEnv = 0.95, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 5.9, .decay = 4.6, .sustain = 9.0, .release = 4.6, .chorusI = true } },

        { "Frozen Lake", { pad, bright, effect },
          Patch { .lfoRate = 2.7, .pwm = 8.2, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 6.5, .vcfRes = 6.4, .vcfEnv = 0.0, .vcfLfo = 1.5, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 8.0, .decay = 2.7, .sustain = 10.0, .release = 6.7, .chorusII = true } },

        { "Twilight Swell", { pad, moving },
          Patch { .sub = 1.7,
                  .vcfFreq = 2.83, .vcfRes = 5.0, .vcfEnv = 5.69, .vcfKybd = 4.0,
                  .vcaLevel = 7.2,
                  .attack = 8.0, .decay = 7.5, .sustain = 6.0, .release = 5.9, .chorusI = true } },

        { "Reverse Glow", { pad, moving, effect },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 6.5, .vcfRes = 4.2, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 4.74, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 6.4, .decay = 6.7, .sustain = 4.0, .release = 4.6, .chorusII = true } },

        { "Ensemble Pad", { pad, strings, warm },
          Patch { .lfoRate = 4.4, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 1.7,
                  .vcfFreq = 5.1, .vcfRes = 2.6, .vcfEnv = 1.42, .vcfKybd = 5.0,
                  .vcaLevel = 6.2,
                  .attack = 4.8, .decay = 4.6, .sustain = 9.0, .release = 4.6, .chorusI = true } },

        { "Breathing Pad", { pad, moving },
          Patch { .lfoRate = 3.9, .sub = 2.6,
                  .vcfFreq = 3.88, .vcfRes = 4.6, .vcfEnv = 0.95, .vcfLfo = 2.5, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 5.6, .decay = 3.7, .sustain = 10.0, .release = 4.6, .chorusII = true } },

        // Strings.
        { "Bright Strings", { strings, bright },
          Patch { .lfoRate = 6.1, .lfoDelay = 4.7, .dcoLfo = 0.25, .hpf = 2,
                  .vcfFreq = 6.33, .vcfRes = 1.4, .vcfEnv = 0.95, .vcfKybd = 6.0,
                  .vcaLevel = 6.9,
                  .attack = 4.3, .decay = 3.7, .sustain = 9.0, .release = 3.9, .chorusII = true } },

        { "Chamber Strings", { strings, warm },
          Patch { .lfoRate = 6.0, .lfoDelay = 3.7, .dcoLfo = 0.2, .hpf = 1,
                  .vcfFreq = 5.28, .vcfRes = 2.2, .vcfEnv = 1.42, .vcfKybd = 6.0,
                  .vcaLevel = 6.9,
                  .attack = 4.5, .decay = 3.7, .sustain = 9.0, .release = 4.1, .chorusI = true } },

        { "Low Strings", { strings, warm },
          Patch { .range = Range::sixteenFoot, .sub = 1.7,
                  .vcfFreq = 4.4, .vcfRes = 2.6, .vcfEnv = 1.42, .vcfKybd = 5.0,
                  .vcaLevel = 7.3,
                  .attack = 4.3, .decay = 3.7, .sustain = 9.0, .release = 4.1, .chorusI = true } },

        { "Pizzicato", { strings, pluck },
          Patch { .vcfFreq = 5.19, .vcfRes = 2.6, .vcfEnv = 3.8, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 2.7, .sustain = 0.0, .release = 2.5, .chorusI = true } },

        { "Eighties Strings", { strings, bright, moving },
          Patch { .lfoRate = 4.6, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.63, .vcfRes = 3.0, .vcfEnv = 0.95, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 4.8, .decay = 3.7, .sustain = 9.0, .release = 4.4, .chorusII = true } },

        // Brass.
        { "Soft Brass", { brass, warm },
          Patch { .vcfFreq = 3.0, .vcfRes = 2.2, .vcfEnv = 4.27, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 3.7, .decay = 4.1, .sustain = 6.5, .release = 2.4, .chorusI = true } },

        { "Stab Brass", { brass, bright },
          Patch { .vcfFreq = 3.88, .vcfRes = 3.0, .vcfEnv = 6.17, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 1.4, .decay = 3.2, .sustain = 4.5, .release = 1.8, .chorusI = true } },

        { "Horn Section", { brass, warm },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.7, .dcoLfo = 0.2, .pwm = 3.2, .pulse = true,
                  .vcfFreq = 3.53, .vcfRes = 2.6, .vcfEnv = 4.74, .vcfKybd = 6.0,
                  .vcaLevel = 7.1,
                  .attack = 3.2, .decay = 3.7, .sustain = 7.0, .release = 2.2, .chorusI = true } },

        { "Fat Brass", { brass, bright },
          Patch { .sub = 3.5,
                  .vcfFreq = 3.0, .vcfRes = 3.8, .vcfEnv = 5.69, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 2.7, .decay = 4.1, .sustain = 5.0, .release = 2.1, .chorusII = true } },

        // Keys.
        { "Electric Piano", { keys, warm },
          Patch { .pwm = 4.0, .pulse = true, .saw = false, .sub = 0.9, .hpf = 1,
                  .vcfFreq = 3.88, .vcfRes = 1.4, .vcfEnv = 4.27, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 5.1, .sustain = 0.0, .release = 3.7, .chorusI = true } },

        { "Clav", { keys, pluck, bright },
          Patch { .pwm = 7.3, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 4.93, .vcfRes = 4.2, .vcfEnv = 4.74, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 0.0, .release = 1.8 } },

        { "Harpsichord", { keys, bright },
          Patch { .pwm = 6.4, .pulse = true, .hpf = 2,
                  .vcfFreq = 4.75, .vcfRes = 3.4, .vcfEnv = 4.27, .vcfKybd = 8.0,
                  .vcaLevel = 7.0,
                  .attack = 0.0, .decay = 3.2, .sustain = 0.0, .release = 2.7, .chorusII = true } },

        { "Vibraphone", { keys, pluck, warm },
          Patch { .pulse = true, .saw = false,
                  .vcfFreq = 3.7, .vcfRes = 2.6, .vcfEnv = 2.85, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.6, .sustain = 0.0, .release = 4.4, .chorusI = true, .chorusII = true } },

        { "Music Box", { keys, pluck, bright },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.19, .vcfRes = 5.7, .vcfEnv = 1.9, .vcfKybd = 9.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.1, .sustain = 0.0, .release = 4.1, .chorusII = true } },

        { "Funky Keys", { keys, bright },
          Patch { .pwm = 5.6, .pulse = true,
                  .vcfFreq = 3.0, .vcfRes = 5.7, .vcfEnv = 5.22, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.9, .sustain = 1.5, .release = 1.8, .chorusI = true } },

        // Plucks.
        { "Arp Pluck", { pluck, bright },
          Patch { .pwm = 5.6, .pulse = true, .saw = false, .sub = 1.7,
                  .vcfFreq = 3.44, .vcfRes = 5.3, .vcfEnv = 5.22, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.5, .sustain = 0.0, .release = 2.5, .chorusI = true } },

        { "Harp", { pluck, warm },
          Patch { .hpf = 1,
                  .vcfFreq = 3.7, .vcfRes = 2.6, .vcfEnv = 4.27, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.4, .sustain = 0.0, .release = 4.4, .chorusI = true } },

        { "Kalimba", { pluck, keys },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false,
                  .vcfFreq = 3.7, .vcfRes = 6.1, .vcfEnv = 4.27, .vcfKybd = 9.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.1, .sustain = 0.0, .release = 3.1} },

        { "Squelch Pluck", { pluck, moving },
          Patch { .vcfFreq = 3.0, .vcfRes = 7.5, .vcfEnv = 6.17, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.9, .sustain = 0.0, .release = 2.9, .chorusI = true } },

        { "Muted Guitar", { pluck, warm },
          Patch { .pwm = 4.0, .pulse = true, .hpf = 1,
                  .vcfFreq = 3.53, .vcfRes = 3.4, .vcfEnv = 3.8, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.4, .sustain = 0.0, .release = 1.6 } },

        // Basses.
        { "Classic Bass", { bass, warm },
          Patch { .range = Range::sixteenFoot, .sub = 5.2,
                  .vcfFreq = 3.7, .vcfRes = 3.4, .vcfEnv = 3.8, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 5.0, .release = 1.0 } },

        { "Pulse Bass", { bass, bright },
          Patch { .range = Range::sixteenFoot, .pwm = 6.4, .pulse = true, .saw = false, .sub = 3.5,
                  .vcfFreq = 3.35, .vcfRes = 4.2, .vcfEnv = 4.27, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 4.0, .release = 1.0 } },

        { "Acid Bass", { bass, moving, bright },
          Patch { .vcfFreq = 2.3, .vcfRes = 8.0, .vcfEnv = 6.17, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 1.5, .release = 1.3 } },

        { "Deep Sub", { bass, warm },
          Patch { .range = Range::sixteenFoot, .saw = false, .sub = 8.7,
                  .vcfFreq = 2.65, .vcfRes = 0.0, .vcfEnv = 0.95, .vcfKybd = 3.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.7, .sustain = 9.0, .release = 1.3 } },

        { "Pluck Bass", { bass, pluck },
          Patch { .range = Range::sixteenFoot, .sub = 4.4,
                  .vcfFreq = 3.53, .vcfRes = 4.2, .vcfEnv = 5.22, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.9, .sustain = 0.0, .release = 1.8} },

        { "Punch Bass", { bass, bright },
          Patch { .range = Range::sixteenFoot, .pwm = 4.0, .pulse = true, .sub = 4.4,
                  .vcfFreq = 2.83, .vcfRes = 3.8, .vcfEnv = 5.69, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.0, .sustain = 2.5, .release = 0.9 } },

        { "PWM Bass", { bass, moving },
          Patch { .lfoRate = 4.7, .range = Range::sixteenFoot, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true,
                  .saw = false, .sub = 4.4,
                  .vcfFreq = 3.53, .vcfRes = 3.4, .vcfEnv = 2.85, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.2, .sustain = 5.0, .release = 1.0 } },

        { "Wobble Bass", { bass, moving, effect },
          Patch { .lfoRate = 5.1, .range = Range::sixteenFoot, .sub = 3.5,
                  .vcfFreq = 2.48, .vcfRes = 6.4, .vcfEnv = 0.95, .vcfLfo = 5.0, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.0 } },

        // Leads.
        { "Square Lead", { lead, warm },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.2, .dcoLfo = 0.5, .pulse = true, .saw = false,
                  .vcfFreq = 4.4, .vcfRes = 3.4, .vcfEnv = 2.37, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 3.2, .sustain = 8.0, .release = 1.8, .chorusI = true } },

        { "Resonant Lead", { lead, bright },
          Patch { .lfoRate = 6.1, .lfoDelay = 4.7, .dcoLfo = 0.5,
                  .vcfFreq = 4.75, .vcfRes = 6.8, .vcfEnv = 3.32, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 3.2, .sustain = 6.0, .release = 1.8, .chorusI = true } },

        { "Soft Flute", { lead, warm },
          Patch { .lfoRate = 5.9, .lfoDelay = 4.7, .dcoLfo = 0.35, .pulse = true, .saw = false, .noise = 1.5,
                  .vcfFreq = 3.53, .vcfRes = 2.6, .vcfEnv = 1.42, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 2.0, .decay = 2.7, .sustain = 9.0, .release = 2.1 } },

        { "Reed Lead", { lead, bright },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.2, .dcoLfo = 0.4, .pwm = 8.6, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 5.28, .vcfRes = 3.8, .vcfEnv = 1.9, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.9, .decay = 2.7, .sustain = 8.0, .release = 1.8 } },

        { "Saw Lead", { lead, bright },
          Patch { .pwm = 4.8, .pulse = true, .sub = 2.6,
                  .vcfFreq = 4.75, .vcfRes = 4.2, .vcfEnv = 2.37, .vcfKybd = 7.0,
                  .vcaLevel = 7.1,
                  .attack = 0.0, .decay = 2.7, .sustain = 8.0, .release = 1.6, .chorusII = true } },

        { "Wah Lead", { lead, moving },
          Patch { .vcfFreq = 4.05, .vcfRes = 6.4, .vcfEnv = 5.22, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.4, .sustain = 4.0, .release = 2.1 } },

        // Organs.
        { "Church Organ", { organ, warm },
          Patch { .pulse = true, .sub = 5.2,
                  .vcfFreq = 4.75, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 5.0,
                  .attack = 2.0, .decay = 2.7, .sustain = 10.0, .release = 3.7, .chorusI = true } },

        { "Rock Organ", { organ, bright, moving },
          Patch { .pulse = true, .sub = 6.1, .hpf = 1,
                  .vcfFreq = 6.06, .vcfRes = 1.4, .vcfEnv = 1.42, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 5.0,
                  .attack = 0.0, .decay = 1.6, .sustain = 0.0, .release = 0.0, .chorusI = true, .chorusII = true } },

        { "Harmonium", { organ, warm },
          Patch { .pwm = 7.3, .pulse = true, .saw = false, .sub = 3.5,
                  .vcfFreq = 4.05, .vcfRes = 2.6, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.2,
                  .attack = 2.3, .decay = 2.7, .sustain = 10.0, .release = 2.4, .chorusI = true } },

        // Effects.
        { "Laser", { effect, bright },
          Patch { .vcfFreq = 2.56, .vcfRes = 8.5, .vcfEnv = 7.59, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.2, .sustain = 0.0, .release = 2.7} },

        { "Robot Voice", { effect, moving },
          Patch { .lfoRate = 8.6, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true,
                  .vcfFreq = 3.88, .vcfRes = 6.4, .vcfEnv = 0.0, .vcfLfo = 3.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.0 } },

        { "Siren", { effect, moving },
          Patch { .lfoRate = 3.4, .dcoLfo = 10.0, .pulse = true, .saw = false,
                  .vcfFreq = 5.63, .vcfRes = 3.4, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.2,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.6 } },

        { "Noise Hit", { effect, pluck },
          Patch { .saw = false, .noise = 10.0,
                  .vcfFreq = 6.5, .vcfRes = 3.4, .vcfEnv = 1.9, .vcfKybd = 5.0,
                  .vcaLevel = 6.5,
                  .attack = 0.0, .decay = 2.4, .sustain = 0.0, .release = 2.4 } },
    } };
}

std::span<const FactoryPreset> factoryPresets() noexcept
{
    return presets;
}

} // namespace junomos
