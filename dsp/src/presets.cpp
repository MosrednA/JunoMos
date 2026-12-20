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

        // Pads.
        { "Analog Dawn", { pad, warm, moving },
          Patch { .lfoRate = 0.6, .pwm = 4.0, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 2.0,
                  .vcfFreq = 4.2, .vcfRes = 2.5, .vcfEnv = 3.5, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 7.5, .decay = 8.5, .sustain = 6.0, .release = 7.5, .chorusII = true } },

        { "Dark Velvet", { pad, warm },
          Patch { .sub = 5.0,
                  .vcfFreq = 3.6, .vcfRes = 1.0, .vcfEnv = 2.0, .vcfKybd = 3.0,
                  .vcaLevel = 10.0,
                  .attack = 7.0, .decay = 8.0, .sustain = 8.0, .release = 7.5, .chorusII = true } },

        { "Shimmer Pad", { pad, bright, moving },
          Patch { .lfoRate = 1.5, .pwm = 6.0, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 2,
                  .vcfFreq = 6.8, .vcfRes = 3.0, .vcfEnv = 1.5, .vcfKybd = 6.0,
                  .vcaLevel = 6.0,
                  .attack = 7.0, .decay = 7.0, .sustain = 9.0, .release = 7.5, .chorusII = true } },

        { "Choir Pad", { pad, warm },
          Patch { .lfoRate = 0.9, .pwm = 7.0, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 4.6, .vcfRes = 4.0, .vcfEnv = 1.0, .vcfKybd = 5.0,
                  .vcaLevel = 9.0,
                  .attack = 7.2, .decay = 7.0, .sustain = 9.0, .release = 7.0, .chorusI = true } },

        { "Frozen Lake", { pad, bright, effect },
          Patch { .lfoRate = 0.3, .pwm = 8.0, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 7.0, .vcfRes = 6.0, .vcfEnv = 0.0, .vcfLfo = 1.5, .vcfKybd = 8.0,
                  .vcaLevel = 9.0,
                  .attack = 8.5, .decay = 5.0, .sustain = 10.0, .release = 8.5, .chorusII = true } },

        { "Twilight Swell", { pad, moving },
          Patch { .sub = 2.0,
                  .vcfFreq = 2.8, .vcfRes = 4.0, .vcfEnv = 6.0, .vcfKybd = 4.0,
                  .vcaLevel = 8.0,
                  .attack = 8.5, .decay = 9.0, .sustain = 6.0, .release = 8.0, .chorusI = true } },

        { "Reverse Glow", { pad, moving, effect },
          Patch { .pwm = 3.0, .pulse = true,
                  .vcfFreq = 7.0, .vcfRes = 3.0, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 5.0, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 7.5, .decay = 8.5, .sustain = 4.0, .release = 7.0, .chorusII = true } },

        { "Ensemble Pad", { pad, strings, warm },
          Patch { .lfoRate = 1.0, .pwm = 5.0, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 2.0,
                  .vcfFreq = 5.4, .vcfRes = 1.0, .vcfEnv = 1.5, .vcfKybd = 5.0,
                  .vcaLevel = 5.0,
                  .attack = 6.5, .decay = 7.0, .sustain = 9.0, .release = 7.0, .chorusI = true } },

        { "Breathing Pad", { pad, moving },
          Patch { .lfoRate = 0.7, .sub = 3.0,
                  .vcfFreq = 4.0, .vcfRes = 3.5, .vcfEnv = 1.0, .vcfLfo = 2.5, .vcfKybd = 4.0,
                  .vcaLevel = 9.0,
                  .attack = 7.0, .decay = 6.0, .sustain = 10.0, .release = 7.0, .chorusII = true } },

        // Strings.
        { "Bright Strings", { strings, bright },
          Patch { .lfoRate = 2.6, .lfoDelay = 7.0, .dcoLfo = 0.25, .hpf = 2,
                  .vcfFreq = 6.8, .vcfRes = 0.5, .vcfEnv = 1.0, .vcfKybd = 6.0,
                  .vcaLevel = 6.5,
                  .attack = 6.0, .decay = 6.0, .sustain = 9.0, .release = 6.3, .chorusII = true } },

        { "Chamber Strings", { strings, warm },
          Patch { .lfoRate = 2.4, .lfoDelay = 6.0, .dcoLfo = 0.2, .hpf = 1,
                  .vcfFreq = 5.6, .vcfRes = 0.8, .vcfEnv = 1.5, .vcfKybd = 6.0,
                  .vcaLevel = 6.5,
                  .attack = 6.2, .decay = 6.0, .sustain = 9.0, .release = 6.5, .chorusI = true } },

        { "Low Strings", { strings, warm },
          Patch { .range = Range::sixteenFoot, .sub = 2.0,
                  .vcfFreq = 4.6, .vcfRes = 1.0, .vcfEnv = 1.5, .vcfKybd = 5.0,
                  .vcaLevel = 8.5,
                  .attack = 6.0, .decay = 6.0, .sustain = 9.0, .release = 6.5, .chorusI = true } },

        { "Pizzicato", { strings, pluck },
          Patch { .vcfFreq = 5.5, .vcfRes = 1.0, .vcfEnv = 4.0, .vcfKybd = 6.0,
                  .vcaLevel = 10.0,
                  .attack = 0.5, .decay = 5.0, .sustain = 0.0, .release = 4.8, .chorusI = true } },

        { "Eighties Strings", { strings, bright, moving },
          Patch { .lfoRate = 1.1, .pwm = 6.0, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 6.0, .vcfRes = 1.5, .vcfEnv = 1.0, .vcfKybd = 5.0,
                  .vcaLevel = 5.5,
                  .attack = 6.5, .decay = 6.0, .sustain = 9.0, .release = 6.8, .chorusII = true } },

        // Brass.
        { "Soft Brass", { brass, warm },
          Patch { .vcfFreq = 3.0, .vcfRes = 0.8, .vcfEnv = 4.5, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 5.5, .decay = 6.5, .sustain = 6.5, .release = 4.5, .chorusI = true } },

        { "Stab Brass", { brass, bright },
          Patch { .vcfFreq = 4.0, .vcfRes = 1.5, .vcfEnv = 6.5, .vcfKybd = 6.0,
                  .vcaLevel = 10.0,
                  .attack = 2.5, .decay = 5.5, .sustain = 4.5, .release = 3.5, .chorusI = true } },

        { "Horn Section", { brass, warm },
          Patch { .lfoRate = 2.4, .lfoDelay = 7.0, .dcoLfo = 0.2, .pwm = 2.0, .pulse = true,
                  .vcfFreq = 3.6, .vcfRes = 1.0, .vcfEnv = 5.0, .vcfKybd = 6.0,
                  .vcaLevel = 7.5,
                  .attack = 5.0, .decay = 6.0, .sustain = 7.0, .release = 4.2, .chorusI = true } },

        { "Fat Brass", { brass, bright },
          Patch { .sub = 4.0,
                  .vcfFreq = 3.0, .vcfRes = 2.5, .vcfEnv = 6.0, .vcfKybd = 5.0,
                  .vcaLevel = 9.0,
                  .attack = 4.5, .decay = 6.5, .sustain = 5.0, .release = 4.0, .chorusII = true } },

        // Keys.
        { "Electric Piano", { keys, warm },
          Patch { .pwm = 3.0, .pulse = true, .saw = false, .sub = 1.0, .hpf = 1,
                  .vcfFreq = 4.0, .vcfRes = 0.5, .vcfEnv = 4.5, .vcfKybd = 7.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 7.5, .sustain = 0.0, .release = 6.0, .chorusI = true } },

        { "Clav", { keys, pluck, bright },
          Patch { .pwm = 7.0, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 5.2, .vcfRes = 3.0, .vcfEnv = 5.0, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 0.0, .release = 3.5 } },

        { "Harpsichord", { keys, bright },
          Patch { .pwm = 6.0, .pulse = true, .hpf = 2,
                  .vcfFreq = 5.0, .vcfRes = 2.0, .vcfEnv = 4.5, .vcfKybd = 8.0,
                  .vcaLevel = 7.0,
                  .attack = 0.0, .decay = 5.5, .sustain = 0.0, .release = 5.0, .chorusII = true } },

        { "Vibraphone", { keys, pluck, warm },
          Patch { .pulse = true, .saw = false,
                  .vcfFreq = 3.8, .vcfRes = 1.0, .vcfEnv = 3.0, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 7.0, .sustain = 0.0, .release = 6.8, .chorusI = true, .chorusII = true } },

        { "Music Box", { keys, pluck, bright },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.5, .vcfRes = 5.0, .vcfEnv = 2.0, .vcfKybd = 9.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 6.5, .sustain = 0.0, .release = 6.5, .chorusII = true } },

        { "Funky Keys", { keys, bright },
          Patch { .pwm = 5.0, .pulse = true,
                  .vcfFreq = 3.0, .vcfRes = 5.0, .vcfEnv = 5.5, .vcfKybd = 6.0,
                  .vcaLevel = 9.0,
                  .attack = 0.0, .decay = 5.2, .sustain = 1.5, .release = 3.5, .chorusI = true } },

        // Plucks.
        { "Arp Pluck", { pluck, bright },
          Patch { .pwm = 5.0, .pulse = true, .saw = false, .sub = 2.0,
                  .vcfFreq = 3.5, .vcfRes = 4.5, .vcfEnv = 5.5, .vcfKybd = 7.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.8, .sustain = 0.0, .release = 4.8, .chorusI = true } },

        { "Harp", { pluck, warm },
          Patch { .hpf = 1,
                  .vcfFreq = 3.8, .vcfRes = 1.0, .vcfEnv = 4.5, .vcfKybd = 8.0,
                  .vcaLevel = 9.0,
                  .attack = 0.0, .decay = 6.8, .sustain = 0.0, .release = 6.8, .chorusI = true } },

        { "Kalimba", { pluck, keys },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false,
                  .vcfFreq = 3.8, .vcfRes = 5.5, .vcfEnv = 4.5, .vcfKybd = 9.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.4, .sustain = 0.0, .release = 5.4} },

        { "Squelch Pluck", { pluck, moving },
          Patch { .vcfFreq = 3.0, .vcfRes = 7.5, .vcfEnv = 6.5, .vcfKybd = 6.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.2, .sustain = 0.0, .release = 5.2, .chorusI = true } },

        { "Muted Guitar", { pluck, warm },
          Patch { .pwm = 3.0, .pulse = true, .hpf = 1,
                  .vcfFreq = 3.6, .vcfRes = 2.0, .vcfEnv = 4.0, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.6, .sustain = 0.0, .release = 3.0 } },

        // Basses.
        { "Classic Bass", { bass, warm },
          Patch { .range = Range::sixteenFoot, .sub = 6.0,
                  .vcfFreq = 3.8, .vcfRes = 2.0, .vcfEnv = 4.0, .vcfKybd = 4.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 5.0, .release = 2.0 } },

        { "Pulse Bass", { bass, bright },
          Patch { .range = Range::sixteenFoot, .pwm = 6.0, .pulse = true, .saw = false, .sub = 4.0,
                  .vcfFreq = 3.4, .vcfRes = 3.0, .vcfEnv = 4.5, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 4.0, .release = 2.0 } },

        { "Acid Bass", { bass, moving, bright },
          Patch { .vcfFreq = 2.2, .vcfRes = 8.0, .vcfEnv = 6.5, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 1.5, .release = 2.5 } },

        { "Deep Sub", { bass, warm },
          Patch { .range = Range::sixteenFoot, .saw = false, .sub = 10.0,
                  .vcfFreq = 2.6, .vcfRes = 0.0, .vcfEnv = 1.0, .vcfKybd = 3.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 6.0, .sustain = 9.0, .release = 2.5 } },

        { "Pluck Bass", { bass, pluck },
          Patch { .range = Range::sixteenFoot, .sub = 5.0,
                  .vcfFreq = 3.6, .vcfRes = 3.0, .vcfEnv = 5.5, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.2, .sustain = 0.0, .release = 3.5} },

        { "Punch Bass", { bass, bright },
          Patch { .range = Range::sixteenFoot, .pwm = 3.0, .pulse = true, .sub = 5.0,
                  .vcfFreq = 2.8, .vcfRes = 2.5, .vcfEnv = 6.0, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.8, .sustain = 2.5, .release = 1.8 } },

        { "PWM Bass", { bass, moving },
          Patch { .lfoRate = 1.2, .range = Range::sixteenFoot, .pwm = 6.0, .pwmMode = PwmMode::lfo, .pulse = true,
                  .saw = false, .sub = 5.0,
                  .vcfFreq = 3.6, .vcfRes = 2.0, .vcfEnv = 3.0, .vcfKybd = 4.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.5, .sustain = 5.0, .release = 2.0 } },

        { "Wobble Bass", { bass, moving, effect },
          Patch { .lfoRate = 1.5, .range = Range::sixteenFoot, .sub = 4.0,
                  .vcfFreq = 2.4, .vcfRes = 6.0, .vcfEnv = 1.0, .vcfLfo = 5.0, .vcfKybd = 4.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 10.0, .release = 2.0 } },

        // Leads.
        { "Square Lead", { lead, warm },
          Patch { .lfoRate = 2.4, .lfoDelay = 6.5, .dcoLfo = 0.5, .pulse = true, .saw = false,
                  .vcfFreq = 4.6, .vcfRes = 2.0, .vcfEnv = 2.5, .vcfKybd = 7.0,
                  .vcaLevel = 10.0,
                  .attack = 0.5, .decay = 5.5, .sustain = 8.0, .release = 3.5, .chorusI = true } },

        { "Resonant Lead", { lead, bright },
          Patch { .lfoRate = 2.5, .lfoDelay = 7.0, .dcoLfo = 0.5,
                  .vcfFreq = 5.0, .vcfRes = 6.5, .vcfEnv = 3.5, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 0.5, .decay = 5.5, .sustain = 6.0, .release = 3.5, .chorusI = true } },

        { "Soft Flute", { lead, warm },
          Patch { .lfoRate = 2.3, .lfoDelay = 7.0, .dcoLfo = 0.35, .pulse = true, .saw = false, .noise = 1.5,
                  .vcfFreq = 3.6, .vcfRes = 1.0, .vcfEnv = 1.5, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 3.5, .decay = 5.0, .sustain = 9.0, .release = 4.0 } },

        { "Reed Lead", { lead, bright },
          Patch { .lfoRate = 2.4, .lfoDelay = 6.5, .dcoLfo = 0.4, .pwm = 8.5, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 5.6, .vcfRes = 2.5, .vcfEnv = 2.0, .vcfKybd = 8.0,
                  .vcaLevel = 10.0,
                  .attack = 1.5, .decay = 5.0, .sustain = 8.0, .release = 3.5 } },

        { "Saw Lead", { lead, bright },
          Patch { .pwm = 4.0, .pulse = true, .sub = 3.0,
                  .vcfFreq = 5.0, .vcfRes = 3.0, .vcfEnv = 2.5, .vcfKybd = 7.0,
                  .vcaLevel = 7.5,
                  .attack = 0.0, .decay = 5.0, .sustain = 8.0, .release = 3.0, .chorusII = true } },

        { "Wah Lead", { lead, moving },
          Patch { .vcfFreq = 4.2, .vcfRes = 6.0, .vcfEnv = 5.5, .vcfKybd = 6.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 6.8, .sustain = 4.0, .release = 4.0 } },

        // Organs.
        { "Church Organ", { organ, warm },
          Patch { .pulse = true, .sub = 6.0,
                  .vcfFreq = 5.0, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 3.5,
                  .attack = 3.5, .decay = 5.0, .sustain = 10.0, .release = 6.0, .chorusI = true } },

        { "Rock Organ", { organ, bright, moving },
          Patch { .pulse = true, .sub = 7.0, .hpf = 1,
                  .vcfFreq = 6.5, .vcfRes = 0.5, .vcfEnv = 1.5, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 3.5,
                  .attack = 0.0, .decay = 3.0, .sustain = 0.0, .release = 0.0, .chorusI = true, .chorusII = true } },

        { "Harmonium", { organ, warm },
          Patch { .pwm = 7.0, .pulse = true, .saw = false, .sub = 4.0,
                  .vcfFreq = 4.2, .vcfRes = 1.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 8.0,
                  .attack = 4.0, .decay = 5.0, .sustain = 10.0, .release = 4.5, .chorusI = true } },

        // Effects.
        { "Laser", { effect, bright },
          Patch { .vcfFreq = 2.5, .vcfRes = 8.5, .vcfEnv = 8.0, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 5.5, .sustain = 0.0, .release = 5.0} },

        { "Robot Voice", { effect, moving },
          Patch { .lfoRate = 7.0, .pwm = 5.0, .pwmMode = PwmMode::lfo, .pulse = true,
                  .vcfFreq = 4.0, .vcfRes = 6.0, .vcfEnv = 0.0, .vcfLfo = 3.0, .vcfKybd = 5.0,
                  .vcaLevel = 9.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 10.0, .release = 2.0 } },

        { "Siren", { effect, moving },
          Patch { .lfoRate = 0.5, .dcoLfo = 10.0, .pulse = true, .saw = false,
                  .vcfFreq = 6.0, .vcfRes = 2.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 8.0,
                  .attack = 0.0, .decay = 5.0, .sustain = 10.0, .release = 3.0 } },

        { "Noise Hit", { effect, pluck },
          Patch { .saw = false, .noise = 10.0,
                  .vcfFreq = 7.0, .vcfRes = 2.0, .vcfEnv = 2.0, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.6, .sustain = 0.0, .release = 4.6 } },
    } };
}

std::span<const FactoryPreset> factoryPresets() noexcept
{
    return presets;
}

} // namespace junomos
