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
        case Tag::mono:     return "Mono";
        case Tag::unison:   return "Unison";
        case Tag::velocity: return "Velocity";
        case Tag::original: return "JUNO-60";
    }

    return "";
}

namespace
{
    using enum Tag;

    // Each patch is the panel written out, in the order of the panel: only
    // what differs from a sawtooth through the half-open filter is named.
    // VCA LEVEL evens them out as far as it reaches: it was set from the
    // measured loudness of each (docs/extras.md, "Level"), so short sounds and
    // most of MONO and UNISON stand at 10. The first 64 were
    // written before the extras and were given them afterwards where they
    // fit; the next 16 are built on them. After those come the patches of the
    // instrument's own memory, which are written out in full and left alone,
    // and then twelve more of our own: at the end, so that every preset
    // before them keeps its number.
    const std::array<FactoryPreset, 148> presets { {
        { "Init Saw", { bright },
          Patch { .chorusI = true } },

        { "String Ensemble", { strings, pad, warm },
          Patch { .lfoRate = 4.1, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 6.14, .vcfRes = 1.4, .vcfEnv = 1.62, .vcfKybd = 5.0,
                  .vcaLevel = 4.2,
                  .attack = 4.8, .decay = 3.68, .sustain = 8.5, .release = 3.81, .chorusI = true,
                  .drift = 2.0 } },

        { "PWM Pad", { pad, moving },
          Patch { .lfoRate = 3.4, .pwm = 6.9, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .sub = 2.6,
                  .vcfFreq = 5.24, .vcfRes = 3.0, .vcfEnv = 2.91, .vcfKybd = 4.11,
                  .vcaLevel = 5.7,
                  .attack = 5.6, .decay = 5.06, .sustain = 7.0, .release = 4.6, .chorusII = true,
                  .drift = 2.0 } },

        { "Warm Pad", { pad, warm },
          Patch { .sub = 3.1,
                  .vcfFreq = 4.94, .vcfRes = 2.6, .vcfEnv = 3.25, .vcfKybd = 4.11,
                  .vcaLevel = 6.9,
                  .attack = 5.2, .decay = 5.78, .sustain = 6.0, .release = 4.8, .chorusI = true,
                  .aftertouchVcf = 3.0, .drift = 3.0 } },

        { "Slow Sweep", { pad, moving, effect },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 2.79, .vcfRes = 6.8, .vcfEnv = 5.97, .vcfKybd = 3.22,
                  .vcaLevel = 5.4,
                  .attack = 8.4, .decay = 6.95, .sustain = 3.5, .release = 5.11, .chorusI = true,
                  .drift = 5.0 } },

        { "Glass Voices", { pad, bright },
          Patch { .lfoRate = 6.0, .lfoDelay = 6.2, .dcoLfo = 1.62, .pwm = 7.7, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.84, .vcfRes = 5.3, .vcfEnv = 1.96, .vcfKybd = 6.78,
                  .vcaLevel = 9.2,
                  .attack = 4.3, .decay = 3.68, .sustain = 8.0, .release = 4.11, .chorusII = true,
                  .drift = 5.0 } },

        { "Brass", { brass, bright, velocity },
          Patch { .vcfFreq = 3.74, .vcfRes = 2.7, .vcfEnv = 4.68, .vcfKybd = 5.45,
                  .vcaLevel = 8.3,
                  .attack = 3.0, .decay = 3.78, .sustain = 6.0, .release = 1.94, .chorusI = true,
                  .velocityVcf = 4.0, .aftertouchVcf = 3.0,
                  .drift = 5.0 } },

        { "Vibrato Lead", { lead, bright, mono },
          Patch { .lfoRate = 6.1, .lfoDelay = 6.2, .dcoLfo = 1.97, .pwm = 3.2, .pulse = true,
                  .vcfFreq = 6.24, .vcfRes = 4.2, .vcfEnv = 2.67, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.6, .decay = 2.68, .sustain = 8.0, .release = 1.72,
                  .assign = VoiceAssign::mono, .portamento = 4.0, .aftertouchVcf = 3.0 } },

        { "Soft Keys", { keys, warm, velocity },
          Patch { .pwm = 6.0, .pulse = true, .saw = false, .sub = 1.7,
                  .vcfFreq = 4.54, .vcfRes = 2.6, .vcfEnv = 3.42, .vcfKybd = 6.78,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 4.78, .sustain = 2.0, .release = 3.21, .chorusI = true,
                  .velocityVca = 4.0, .velocityVcf = 4.0,
                  .drift = 3.0 } },

        { "Organ", { organ, keys },
          Patch { .pulse = true, .saw = false, .sub = 7.0, .hpf = 1,
                  .vcfFreq = 6.14, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 5.89, .vcaMode = VcaMode::gate,
                  .vcaLevel = 4.8,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusII = true } },

        { "Pluck", { pluck, bright, velocity },
          Patch { .pwm = 4.8, .pulse = true,
                  .vcfFreq = 3.84, .vcfRes = 5.0, .vcfEnv = 4.65, .vcfKybd = 6.78,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.38, .sustain = 0.0, .release = 2.4, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 4.0 } },

        { "Sub Bass", { bass, warm, mono },
          Patch { .range = Range::sixteenFoot, .pulse = true, .saw = false, .sub = 8.7,
                  .vcfFreq = 4.29, .vcfRes = 3.0, .vcfEnv = 3.32, .vcfKybd = 4.11,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.18, .sustain = 4.0, .release = 1.15,
                  .assign = VoiceAssign::mono } },

        { "Rubber Bass", { bass, moving, mono },
          Patch { .range = Range::sixteenFoot, .sub = 3.5,
                  .vcfFreq = 3.16, .vcfRes = 7.3, .vcfEnv = 4.28, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.49, .sustain = 1.2, .release = 1.49,
                  .assign = VoiceAssign::mono, .portamento = 4.5,
                  .drive = 7.5 } },

        { "Sea Wind", { effect, moving },
          Patch { .lfoRate = 2.1, .saw = false, .noise = 10.0,
                  .vcfFreq = 5.14, .vcfRes = 8.0, .vcfEnv = 0.0, .vcfLfo = 4.42, .vcfKybd = 0.0,
                  .vcaLevel = 2.9,
                  .attack = 7.3, .decay = 2.68, .sustain = 10.0, .release = 6.03, .chorusI = true } },

        // Pads.
        { "Analog Dawn", { pad, warm, moving },
          Patch { .lfoRate = 3.6, .pwm = 4.8, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 1.7,
                  .vcfFreq = 4.44, .vcfRes = 3.8, .vcfEnv = 3.62, .vcfKybd = 4.11,
                  .vcaLevel = 4.2,
                  .attack = 6.4, .decay = 6.5, .sustain = 6.0, .release = 5.11, .chorusII = true,
                  .drift = 4.0 } },

        { "Dark Velvet", { pad, warm },
          Patch { .sub = 4.4,
                  .vcfFreq = 3.84, .vcfRes = 2.6, .vcfEnv = 2.67, .vcfKybd = 3.22,
                  .vcaLevel = 6.7,
                  .attack = 5.6, .decay = 5.78, .sustain = 8.0, .release = 5.11, .chorusII = true,
                  .drift = 4.0 } },

        { "Shimmer Pad", { pad, bright, moving },
          Patch { .lfoRate = 5.1, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 2,
                  .vcfFreq = 6.64, .vcfRes = 4.2, .vcfEnv = 2.33, .vcfKybd = 5.89,
                  .vcaLevel = 6.4,
                  .attack = 5.6, .decay = 4.58, .sustain = 9.0, .release = 5.11, .chorusII = true,
                  .drift = 5.0 } },

        { "Choir Pad", { pad, warm },
          Patch { .lfoRate = 4.3, .pwm = 7.3, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 4.74, .vcfRes = 5.0, .vcfEnv = 2.06, .vcfKybd = 5.0,
                  .vcaLevel = 7.0,
                  .attack = 5.9, .decay = 4.58, .sustain = 9.0, .release = 4.6, .chorusI = true,
                  .drift = 2.0 } },

        { "Frozen Lake", { pad, bright, effect },
          Patch { .lfoRate = 2.7, .pwm = 8.2, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 6.84, .vcfRes = 6.4, .vcfEnv = 0.0, .vcfLfo = 2.59, .vcfKybd = 7.68,
                  .vcaLevel = 9.0,
                  .attack = 8.0, .decay = 2.68, .sustain = 10.0, .release = 6.95, .chorusII = true,
                  .drift = 5.0 } },

        { "Twilight Swell", { pad, moving },
          Patch { .sub = 1.7,
                  .vcfFreq = 2.94, .vcfRes = 5.0, .vcfEnv = 5.62, .vcfKybd = 4.11,
                  .vcaLevel = 8.6,
                  .attack = 8.0, .decay = 7.13, .sustain = 6.0, .release = 6.03, .chorusI = true,
                  .drift = 3.0 } },

        { "Reverse Glow", { pad, moving, effect },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 6.94, .vcfRes = 4.2, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 4.68, .vcfKybd = 4.11,
                  .vcaLevel = 4.3,
                  .attack = 6.4, .decay = 6.32, .sustain = 4.0, .release = 4.6, .chorusII = true,
                  .drift = 5.0 } },

        { "Ensemble Pad", { pad, strings, warm },
          Patch { .lfoRate = 4.4, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 1.7,
                  .vcfFreq = 5.44, .vcfRes = 2.6, .vcfEnv = 2.33, .vcfKybd = 5.0,
                  .vcaLevel = 3.2,
                  .attack = 4.8, .decay = 4.58, .sustain = 9.0, .release = 4.6, .chorusI = true,
                  .drift = 3.0 } },

        { "Breathing Pad", { pad, moving },
          Patch { .lfoRate = 3.9, .sub = 2.6,
                  .vcfFreq = 4.24, .vcfRes = 4.6, .vcfEnv = 2.06, .vcfLfo = 3.53, .vcfKybd = 4.11,
                  .vcaLevel = 7.4,
                  .attack = 5.6, .decay = 3.68, .sustain = 10.0, .release = 4.6, .chorusII = true,
                  .drift = 3.0 } },

        // Strings.
        { "Bright Strings", { strings, bright },
          Patch { .lfoRate = 6.1, .lfoDelay = 4.7, .dcoLfo = 1.53, .hpf = 2,
                  .vcfFreq = 6.64, .vcfRes = 1.4, .vcfEnv = 1.96, .vcfKybd = 5.89,
                  .vcaLevel = 8.7,
                  .attack = 4.3, .decay = 3.68, .sustain = 9.0, .release = 3.91, .chorusII = true,
                  .drift = 2.0 } },

        { "Chamber Strings", { strings, warm },
          Patch { .lfoRate = 6.0, .lfoDelay = 3.7, .dcoLfo = 1.49, .hpf = 1,
                  .vcfFreq = 5.64, .vcfRes = 2.2, .vcfEnv = 2.33, .vcfKybd = 5.89,
                  .vcaLevel = 7.8,
                  .attack = 4.5, .decay = 3.68, .sustain = 9.0, .release = 4.11, .chorusI = true,
                  .drift = 3.0 } },

        { "Low Strings", { strings, warm },
          Patch { .range = Range::sixteenFoot, .sub = 1.7,
                  .vcfFreq = 5.06, .vcfRes = 2.6, .vcfEnv = 2.33, .vcfKybd = 5.0,
                  .vcaLevel = 7.6,
                  .attack = 4.3, .decay = 3.68, .sustain = 9.0, .release = 4.11, .chorusI = true,
                  .drift = 3.0 } },

        { "Pizzicato", { strings, pluck, velocity },
          Patch { .vcfFreq = 5.54, .vcfRes = 2.6, .vcfEnv = 3.46, .vcfKybd = 5.89,
                  .vcaLevel = 10.0,
                  .attack = 0.3, .decay = 2.68, .sustain = 0.0, .release = 2.52, .chorusI = true,
                  .velocityVca = 4.0, .velocityVcf = 3.0,
                  .drift = 3.0 } },

        { "Eighties Strings", { strings, bright, moving },
          Patch { .lfoRate = 4.6, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.94, .vcfRes = 3.0, .vcfEnv = 1.96, .vcfKybd = 5.0,
                  .vcaLevel = 4.5,
                  .attack = 4.8, .decay = 3.68, .sustain = 9.0, .release = 4.4, .chorusII = true,
                  .drift = 2.0 } },

        // Brass.
        { "Soft Brass", { brass, warm, velocity },
          Patch { .vcfFreq = 3.34, .vcfRes = 2.2, .vcfEnv = 4.28, .vcfKybd = 5.0,
                  .vcaLevel = 8.0,
                  .attack = 3.7, .decay = 4.08, .sustain = 6.5, .release = 2.4, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 3.0,
                  .drift = 5.0 } },

        { "Stab Brass", { brass, bright, velocity },
          Patch { .vcfFreq = 4.24, .vcfRes = 3.0, .vcfEnv = 5.17, .vcfKybd = 5.89,
                  .vcaLevel = 10.0,
                  .attack = 1.4, .decay = 3.18, .sustain = 4.5, .release = 1.72, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 5.0,
                  .drift = 5.0 } },

        { "Horn Section", { brass, warm, velocity },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.7, .dcoLfo = 1.49, .pwm = 3.2, .pulse = true,
                  .vcfFreq = 3.84, .vcfRes = 2.6, .vcfEnv = 4.53, .vcfKybd = 5.89,
                  .vcaLevel = 4.3,
                  .attack = 3.2, .decay = 3.68, .sustain = 7.0, .release = 2.17, .chorusI = true,
                  .velocityVcf = 3.0, .aftertouchVcf = 4.0, .drift = 2.0 } },

        { "Fat Brass", { brass, bright, velocity },
          Patch { .sub = 3.5,
                  .vcfFreq = 3.34, .vcfRes = 3.8, .vcfEnv = 4.92, .vcfKybd = 5.0,
                  .vcaLevel = 8.6,
                  .attack = 2.7, .decay = 4.08, .sustain = 5.0, .release = 2.06, .chorusII = true,
                  .velocityVcf = 4.0,
                  .drift = 5.0 } },

        // Keys.
        { "Electric Piano", { keys, warm, velocity },
          Patch { .pwm = 4.0, .pulse = true, .saw = false, .sub = 0.9, .hpf = 1,
                  .vcfFreq = 4.24, .vcfRes = 1.4, .vcfEnv = 3.98, .vcfKybd = 6.78,
                  .vcaLevel = 8.2,
                  .attack = 0.0, .decay = 5.06, .sustain = 0.0, .release = 3.71, .chorusI = true,
                  .velocityVca = 5.0, .velocityVcf = 6.0,
                  .drift = 3.0 } },

        { "Clav", { keys, pluck, bright, velocity },
          Patch { .pwm = 7.3, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 5.24, .vcfRes = 4.2, .vcfEnv = 4.03, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.68, .sustain = 0.0, .release = 1.72,
                  .velocityVca = 4.0, .velocityVcf = 5.0,
                  .drift = 3.0 } },

        { "Harpsichord", { keys, bright },
          Patch { .pwm = 6.4, .pulse = true, .hpf = 2,
                  .vcfFreq = 5.14, .vcfRes = 3.4, .vcfEnv = 3.78, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.18, .sustain = 0.0, .release = 2.72, .chorusII = true,
                  .drift = 3.0 } },

        { "Vibraphone", { keys, pluck, warm, velocity },
          Patch { .pulse = true, .saw = false,
                  .vcfFreq = 4.04, .vcfRes = 2.6, .vcfEnv = 3.15, .vcfKybd = 7.68,
                  .vcaLevel = 7.2,
                  .attack = 0.0, .decay = 4.58, .sustain = 0.0, .release = 4.4, .chorusI = true, .chorusII = true,
                  .velocityVca = 5.0, .velocityVcf = 3.0,
                  .drift = 3.0 } },

        { "Music Box", { keys, pluck, bright, velocity },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 4.98, .vcfRes = 5.7, .vcfEnv = 2.37, .vcfKybd = 8.57,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.08, .sustain = 0.0, .release = 4.11, .chorusII = true,
                  .velocityVca = 3.0, .velocityVcf = 2.0,
                  .drift = 3.0 } },

        { "Funky Keys", { keys, bright, velocity },
          Patch { .pwm = 5.6, .pulse = true,
                  .vcfFreq = 3.34, .vcfRes = 5.7, .vcfEnv = 4.28, .vcfKybd = 5.89,
                  .vcaLevel = 9.7,
                  .attack = 0.0, .decay = 2.88, .sustain = 1.5, .release = 1.72, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 6.0,
                  .drift = 3.0 } },

        // Plucks.
        { "Arp Pluck", { pluck, bright },
          Patch { .pwm = 5.6, .pulse = true, .saw = false, .sub = 1.7,
                  .vcfFreq = 3.74, .vcfRes = 5.3, .vcfEnv = 4.58, .vcfKybd = 6.78,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.49, .sustain = 0.0, .release = 2.52, .chorusI = true } },

        { "Harp", { pluck, warm, velocity },
          Patch { .hpf = 1,
                  .vcfFreq = 4.04, .vcfRes = 2.6, .vcfEnv = 3.98, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.38, .sustain = 0.0, .release = 4.4, .chorusI = true,
                  .velocityVca = 5.0, .velocityVcf = 3.0 } },

        { "Kalimba", { pluck, keys, velocity },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false,
                  .vcfFreq = 3.48, .vcfRes = 6.1, .vcfEnv = 3.98, .vcfKybd = 8.57,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.08, .sustain = 0.0, .release = 3.11,
                  .velocityVca = 4.0, .velocityVcf = 3.0,
                  .drift = 3.0 } },

        { "Squelch Pluck", { pluck, moving, velocity },
          Patch { .vcfFreq = 3.3, .vcfRes = 7.5, .vcfEnv = 5.22, .vcfKybd = 5.89,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.88, .sustain = 0.0, .release = 2.91, .chorusI = true,
                  .velocityVca = 2.0, .velocityVcf = 5.0 } },

        { "Muted Guitar", { pluck, warm, velocity },
          Patch { .pwm = 4.0, .pulse = true, .hpf = 1,
                  .vcfFreq = 3.84, .vcfRes = 3.4, .vcfEnv = 3.66, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.38, .sustain = 0.0, .release = 1.49,
                  .velocityVca = 4.0, .velocityVcf = 4.0 } },

        // Basses.
        { "Classic Bass", { bass, warm, velocity },
          Patch { .range = Range::sixteenFoot, .sub = 5.2,
                  .vcfFreq = 4.29, .vcfRes = 3.4, .vcfEnv = 3.66, .vcfKybd = 4.11,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.68, .sustain = 5.0, .release = 0.81,
                  .velocityVcf = 3.0 } },

        { "Pulse Bass", { bass, bright, mono },
          Patch { .range = Range::sixteenFoot, .pwm = 6.4, .pulse = true, .saw = false, .sub = 3.5,
                  .vcfFreq = 4.06, .vcfRes = 4.2, .vcfEnv = 3.88, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.68, .sustain = 4.0, .release = 0.81,
                  .assign = VoiceAssign::mono } },

        { "Acid Bass", { bass, moving, mono, velocity },
          Patch { .vcfFreq = 2.64, .vcfRes = 8.0, .vcfEnv = 4.97, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.68, .sustain = 1.5, .release = 1.15,
                  .assign = VoiceAssign::mono, .portamento = 4.0, .velocityVcf = 5.0,
                  .drive = 7.5 } },

        { "Deep Sub", { bass, warm, mono },
          Patch { .range = Range::sixteenFoot, .saw = false, .sub = 8.7,
                  .vcfFreq = 3.23, .vcfRes = 0.0, .vcfEnv = 2.06, .vcfKybd = 3.22,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.68, .sustain = 9.0, .release = 1.15,
                  .assign = VoiceAssign::mono } },

        { "Pluck Bass", { bass, pluck, mono, velocity },
          Patch { .range = Range::sixteenFoot, .sub = 4.4,
                  .vcfFreq = 4.16, .vcfRes = 4.2, .vcfEnv = 4.58, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.88, .sustain = 0.0, .release = 1.72,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVca = 3.0, .velocityVcf = 4.0,
                  .drive = 7.5 } },

        { "Punch Bass", { bass, bright, mono, velocity },
          Patch { .range = Range::sixteenFoot, .pwm = 4.0, .pulse = true, .sub = 4.4,
                  .vcfFreq = 3.46, .vcfRes = 3.8, .vcfEnv = 4.62, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 1.95, .sustain = 2.5, .release = 0.7,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVcf = 4.0 } },

        { "PWM Bass", { bass, moving },
          Patch { .lfoRate = 4.7, .range = Range::sixteenFoot, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true,
                  .saw = false, .sub = 4.4,
                  .vcfFreq = 4.09, .vcfRes = 3.4, .vcfEnv = 3.15, .vcfKybd = 4.11,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 3.18, .sustain = 5.0, .release = 0.81 } },

        { "Wobble Bass", { bass, moving, effect, mono },
          Patch { .lfoRate = 5.1, .range = Range::sixteenFoot, .sub = 3.5,
                  .vcfFreq = 3.09, .vcfRes = 6.4, .vcfEnv = 2.06, .vcfLfo = 5.71, .vcfKybd = 4.11,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.68, .sustain = 10.0, .release = 0.81,
                  .assign = VoiceAssign::mono, .portamento = 5.0 } },

        // Leads.
        { "Square Lead", { lead, warm, mono },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.2, .dcoLfo = 1.84, .pulse = true, .saw = false,
                  .vcfFreq = 4.74, .vcfRes = 3.4, .vcfEnv = 3.01, .vcfKybd = 6.78,
                  .vcaLevel = 9.7,
                  .attack = 0.3, .decay = 3.18, .sustain = 8.0, .release = 1.72, .chorusI = true,
                  .assign = VoiceAssign::mono, .portamento = 5.0 } },

        { "Resonant Lead", { lead, bright, mono },
          Patch { .lfoRate = 6.1, .lfoDelay = 4.7, .dcoLfo = 1.84,
                  .vcfFreq = 5.14, .vcfRes = 6.8, .vcfEnv = 3.42, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.3, .decay = 3.18, .sustain = 6.0, .release = 1.72, .chorusI = true,
                  .assign = VoiceAssign::mono, .portamento = 3.5, .aftertouchVcf = 4.0 } },

        { "Soft Flute", { lead, warm, mono, velocity },
          Patch { .lfoRate = 5.9, .lfoDelay = 4.7, .dcoLfo = 1.67, .pulse = true, .saw = false, .noise = 1.5,
                  .vcfFreq = 3.84, .vcfRes = 2.6, .vcfEnv = 2.33, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 2.0, .decay = 2.68, .sustain = 9.0, .release = 2.06,
                  .assign = VoiceAssign::mono, .velocityVca = 3.0 } },

        { "Reed Lead", { lead, bright, mono, velocity },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.2, .dcoLfo = 1.73, .pwm = 8.6, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 5.64, .vcfRes = 3.8, .vcfEnv = 2.67, .vcfKybd = 7.68,
                  .vcaLevel = 10.0,
                  .attack = 0.9, .decay = 2.68, .sustain = 8.0, .release = 1.72,
                  .assign = VoiceAssign::mono, .velocityVcf = 3.0, .aftertouchVcf = 3.0 } },

        { "Saw Lead", { lead, bright, velocity },
          Patch { .pwm = 4.8, .pulse = true, .sub = 2.6,
                  .vcfFreq = 5.14, .vcfRes = 4.2, .vcfEnv = 3.01, .vcfKybd = 6.78,
                  .vcaLevel = 5.2,
                  .attack = 0.0, .decay = 2.68, .sustain = 8.0, .release = 1.49, .chorusII = true,
                  .velocityVca = 2.0, .velocityVcf = 3.0 } },

        { "Wah Lead", { lead, moving, mono, velocity },
          Patch { .vcfFreq = 4.44, .vcfRes = 6.4, .vcfEnv = 4.48, .vcfKybd = 5.89,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.38, .sustain = 4.0, .release = 2.06,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVcf = 6.0 } },

        // Organs.
        { "Church Organ", { organ, warm },
          Patch { .pulse = true, .sub = 5.2,
                  .vcfFreq = 5.14, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 2.3,
                  .attack = 2.0, .decay = 2.68, .sustain = 10.0, .release = 3.71, .chorusI = true } },

        { "Rock Organ", { organ, bright, moving },
          Patch { .pulse = true, .sub = 6.1, .hpf = 1,
                  .vcfFreq = 6.44, .vcfRes = 1.4, .vcfEnv = 2.03, .vcfKybd = 5.89, .vcaMode = VcaMode::gate,
                  .vcaLevel = 3.5,
                  .attack = 0.0, .decay = 1.51, .sustain = 0.0, .release = 0.0, .chorusI = true, .chorusII = true } },

        { "Harmonium", { organ, warm },
          Patch { .pwm = 7.3, .pulse = true, .saw = false, .sub = 3.5,
                  .vcfFreq = 4.44, .vcfRes = 2.6, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 2.3, .decay = 2.68, .sustain = 10.0, .release = 2.4, .chorusI = true } },

        // Effects.
        { "Laser", { effect, bright },
          Patch { .vcfFreq = 2.89, .vcfRes = 8.5, .vcfEnv = 6.22, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.18, .sustain = 0.0, .release = 2.72} },

        { "Robot Voice", { effect, moving },
          Patch { .lfoRate = 8.6, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true,
                  .vcfFreq = 4.24, .vcfRes = 6.4, .vcfEnv = 0.0, .vcfLfo = 4.02, .vcfKybd = 5.0,
                  .vcaLevel = 6.0,
                  .attack = 0.0, .decay = 2.68, .sustain = 10.0, .release = 0.81 } },

        { "Siren", { effect, moving },
          Patch { .lfoRate = 3.4, .dcoLfo = 10.0, .pulse = true, .saw = false,
                  .vcfFreq = 5.94, .vcfRes = 3.4, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.5,
                  .attack = 0.0, .decay = 2.68, .sustain = 10.0, .release = 1.49 } },

        { "Noise Hit", { effect, pluck },
          Patch { .saw = false, .noise = 10.0,
                  .vcfFreq = 6.84, .vcfRes = 3.4, .vcfEnv = 2.37, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.38, .sustain = 0.0, .release = 2.4 } },

        // Built on the extras: one voice or all six on a key, an envelope of
        // the filter's own, the drive, the drift, and what the hand does.
        { "Unison Lead", { lead, bright, unison },
          Patch { .lfoRate = 6.0, .lfoDelay = 5.5, .dcoLfo = 1.73, .pwm = 3.0, .pulse = true, .sub = 2.0,
                  .vcfFreq = 5.94, .vcfRes = 3.5, .vcfEnv = 2.97, .vcfKybd = 6.78,
                  .vcaLevel = 8.9,
                  .attack = 0.5, .decay = 3.98, .sustain = 7.5, .release = 2.52,
                  .assign = VoiceAssign::unison, .portamento = 4.0, .unisonDetune = 4.0, .aftertouchVcf = 4.0 } },

        { "Wide Stack", { lead, bright, unison },
          Patch { .vcfFreq = 6.84, .vcfRes = 1.5, .vcfEnv = 1.96, .vcfKybd = 5.89,
                  .vcaLevel = 9.3,
                  .attack = 1.5, .decay = 3.98, .sustain = 9.0, .release = 4.01, .chorusII = true,
                  .assign = VoiceAssign::unison, .unisonDetune = 6.0 } },

        { "Unison Bass", { bass, warm, unison },
          Patch { .range = Range::sixteenFoot, .sub = 5.0,
                  .vcfFreq = 3.79, .vcfRes = 3.5, .vcfEnv = 4.05, .vcfKybd = 4.11,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.48, .sustain = 4.0, .release = 1.38,
                  .assign = VoiceAssign::unison, .unisonDetune = 2.5, .drive = 6.5 } },

        { "Detuned Brass", { brass, bright, unison, velocity },
          Patch { .vcfFreq = 3.74, .vcfRes = 3.0, .vcfEnv = 4.95, .vcfKybd = 5.45,
                  .vcaLevel = 10.0,
                  .attack = 2.8, .decay = 3.98, .sustain = 6.0, .release = 2.17,
                  .assign = VoiceAssign::unison, .legato = false, .unisonDetune = 5.0,
                  .velocityVcf = 5.0, .aftertouchVcf = 4.0 } },

        { "Glide Lead", { lead, warm, mono },
          Patch { .lfoRate = 6.0, .lfoDelay = 6.0, .dcoLfo = 1.78, .pwm = 5.0, .pulse = true, .saw = false, .sub = 2.5,
                  .vcfFreq = 4.94, .vcfRes = 3.5, .vcfEnv = 3.28, .vcfKybd = 6.78,
                  .vcaLevel = 10.0,
                  .attack = 0.4, .decay = 3.48, .sustain = 8.0, .release = 1.94, .chorusI = true,
                  .assign = VoiceAssign::mono, .portamento = 6.0, .aftertouchVcf = 4.0 } },

        { "Theremin", { lead, effect, mono },
          Patch { .lfoRate = 6.2, .lfoDelay = 4.0, .dcoLfo = 1.97, .pulse = true, .saw = false,
                  .vcfFreq = 4.24, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 10.0,
                  .vcaLevel = 10.0,
                  .attack = 4.5, .decay = 2.68, .sustain = 10.0, .release = 4.01,
                  .assign = VoiceAssign::mono, .portamento = 7.0 } },

        { "Slide Bass", { bass, moving, mono, velocity },
          Patch { .range = Range::sixteenFoot, .pwm = 2.0, .pulse = true, .saw = false,
                  .vcfFreq = 3.23, .vcfRes = 7.5, .vcfEnv = 4.65, .vcfKybd = 5.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 2.98, .sustain = 1.2, .release = 1.38,
                  .assign = VoiceAssign::mono, .portamento = 5.0, .velocityVcf = 6.0, .drive = 7.5 } },

        { "Talking Bass", { bass, moving, mono },
          Patch { .range = Range::sixteenFoot, .sub = 4.0,
                  .vcfFreq = 2.59, .vcfRes = 6.5, .vcfEnv = 5.59, .vcfKybd = 4.11,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.98, .sustain = 7.0, .release = 1.38,
                  .assign = VoiceAssign::mono, .legato = false,
                  .filterEnvelope = true, .filterAttack = 5.5, .filterDecay = 3.88, .filterSustain = 2.0,
                  .filterRelease = 1.94 } },

        { "Growl Bass", { bass, bright, mono, velocity },
          Patch { .range = Range::sixteenFoot, .pwm = 4.0, .pulse = true, .sub = 6.0,
                  .vcfFreq = 3.59, .vcfRes = 5.0, .vcfEnv = 4.15, .vcfKybd = 4.11,
                  .vcaLevel = 9.3,
                  .attack = 0.0, .decay = 3.48, .sustain = 5.0, .release = 1.04,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVcf = 4.0, .drive = 10.0 } },

        { "Plucked Pad", { pad, pluck, bright, velocity },
          Patch { .pwm = 4.0, .pulse = true, .sub = 1.5,
                  .vcfFreq = 3.34, .vcfRes = 4.0, .vcfEnv = 4.89, .vcfKybd = 5.89,
                  .vcaLevel = 4.8,
                  .attack = 0.5, .decay = 5.87, .sustain = 7.5, .release = 6.15, .chorusI = true,
                  .velocityVcf = 5.0,
                  .filterEnvelope = true, .filterAttack = 0.0, .filterDecay = 4.48, .filterSustain = 1.5,
                  .filterRelease = 4.01, .drift = 2.0 } },

        { "Slow Opener", { pad, warm, moving },
          Patch { .sub = 3.0,
                  .vcfFreq = 2.64, .vcfRes = 4.5, .vcfEnv = 5.59, .vcfKybd = 4.11,
                  .vcaLevel = 7.3,
                  .attack = 6.0, .decay = 2.68, .sustain = 10.0, .release = 8.22, .chorusI = true,
                  .filterEnvelope = true, .filterAttack = 9.5, .filterDecay = 8.29, .filterSustain = 5.0,
                  .filterRelease = 8.22, .drift = 4.0 } },

        { "Touch Piano", { keys, warm, velocity },
          Patch { .pwm = 3.5, .pulse = true, .saw = false, .sub = 1.0, .hpf = 1,
                  .vcfFreq = 3.74, .vcfRes = 1.5, .vcfEnv = 4.75, .vcfKybd = 7.23,
                  .vcaLevel = 8.3,
                  .attack = 0.0, .decay = 5.42, .sustain = 0.0, .release = 4.01, .chorusI = true,
                  .velocityVca = 7.0, .velocityVcf = 8.0,
                  .drift = 3.0 } },

        { "Glass Bells", { keys, pluck, bright, velocity },
          Patch { .range = Range::fourFoot, .pwm = 6.0, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.28, .vcfRes = 7.0, .vcfEnv = 2.54, .vcfKybd = 8.57,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 7.74, .sustain = 0.0, .release = 8.22, .chorusII = true,
                  .velocityVca = 5.0, .velocityVcf = 3.0, .drive = 2.0,
                  .drift = 3.0 } },

        { "Overdrive Organ", { organ, bright },
          Patch { .pulse = true, .saw = false, .sub = 7.0, .hpf = 1,
                  .vcfFreq = 5.94, .vcfRes = 2.0, .vcfEnv = 0.0, .vcfKybd = 5.89, .vcaMode = VcaMode::gate,
                  .vcaLevel = 2.9,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusI = true,
                  .drive = 9.5 } },

        { "Tide", { pad, warm, moving },
          Patch { .lfoRate = 1.0, .pwm = 6.0, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 2.0,
                  .vcfFreq = 3.94, .vcfRes = 5.0, .vcfEnv = 1.62, .vcfLfo = 4.85, .vcfKybd = 4.11,
                  .vcaLevel = 3.5,
                  .attack = 6.5, .decay = 4.98, .sustain = 10.0, .release = 8.68, .chorusII = true,
                  .drift = 5.0 } },

        { "Worn Strings", { strings, warm, moving },
          Patch { .lfoRate = 4.2, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.74, .vcfRes = 1.5, .vcfEnv = 1.62, .vcfKybd = 5.0,
                  .vcaLevel = 3.9,
                  .attack = 4.8, .decay = 3.68, .sustain = 8.5, .release = 4.5, .chorusI = true,
                  .drift = 8.0, .chorusDepth = 7.0, .chorusNoise = 5.0 } },

        // The 56 patches of the instrument's own memory, under their bank and
        // number (11 to 78).
        //
        // The switches, ATTACK, DECAY and the LFO's DELAY are junox's
        // table, which reads like the chart in the Owner's Manual:
        // sliders in halves, the SUB switch (off is a SUB of 0 here; there
        // is no switch). https://github.com/pendragon-andyh/junox,
        // patches/Juno60.csv (GPL-3.0). The chart spells 41 "Violine" and 58
        // "PMW Chorus".
        //
        // The other sliders (PWM, SUB, NOISE, the VCF's five, VCA LEVEL and
        // SUSTAIN) are what the memory itself holds: the factory patches'
        // data cassette, group 1 (synthmania.com/juno-60.htm, decoded
        // 2026-12-21), each byte put where the slider stood for it,
        // 5 + (byte - 127.5) / 28.6, and 0 or 10 at the ends
        // (panel_laws::memory). The chart rounds these to half a division,
        // which for FREQ is up to 0.6 octave, and two recorded instruments
        // play what the cassette says (docs/factory-deepdive.md).
        //
        // LFO RATE is the cassette's too, by way of the rate. On three
        // recordings of the factory patches the LFO runs straight in the
        // byte, 0.094 to 0.104 Hz a count from 23 counts, around the 22 Hz
        // at the top that item 7-1 of the notes trims. Each patch has RATE
        // where our panel gives 22 Hz * (byte - 23) / 232. That is about a
        // unit above the chart: the chart's slider reaches a rate sooner
        // than the slider our law was measured on (lfo.h).
        //
        // RELEASE also follows the cassette. Estimate seconds from the
        // byte, then find the position on the measured RELEASE slider
        // that gives that time (docs/factory-deepdive.md, stage 3).
        //
        // Nothing here is evened out or uses an extra; the bender panel is
        // not in the instrument's memory and stays as a new panel has it.
        { "11 Strings 1", { strings, original },
          Patch { .lfoRate = 6.87, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::lfo,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 6.73, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.12,
                  .attack = 4.0, .decay = 0.0, .sustain = 10.0, .release = 4.46, .chorusI = true } },

        { "12 Strings 2", { strings, original },
          Patch { .lfoRate = 5.0, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 5.75, .pwmMode = PwmMode::lfo,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 6.73, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 3.09,
                  .attack = 4.0, .decay = 0.0, .sustain = 10.0, .release = 4.46, .chorusII = true } },

        { "13 Strings 3", { strings, warm, original },
          Patch { .lfoRate = 4.48, .lfoDelay = 8.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 7.33, .pwmMode = PwmMode::lfo,
                  .pulse = true, .saw = true, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 5.19, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 3.51,
                  .attack = 3.0, .decay = 0.0, .sustain = 10.0, .release = 6.33, .chorusII = true } },

        { "14 Organ 1", { organ, original },
          Patch { .lfoRate = 3.55, .lfoDelay = 8.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 5.02, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 4.0, .vcfRes = 6.38, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 4.42, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::gate, .vcaLevel = 4.7,
                  .attack = 0.0, .decay = 0.0, .sustain = 0.0, .release = 0.0, .chorusI = true } },

        { "15 Organ 2", { organ, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 4.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 5.47, .pwmMode = PwmMode::lfo,
                  .pulse = true, .saw = false, .sub = 7.92, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.58, .vcfRes = 5.19, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 3.93, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::gate, .vcaLevel = 5.05,
                  .attack = 0.0, .decay = 1.0, .sustain = 0.0, .release = 0.44, .chorusI = true } },

        { "16 Organ 3", { organ, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 4.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 5.47, .pwmMode = PwmMode::lfo,
                  .pulse = true, .saw = false, .sub = 7.92, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.3, .vcfRes = 5.19, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 3.44, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::gate, .vcaLevel = 5.12,
                  .attack = 0.0, .decay = 1.0, .sustain = 0.0, .release = 0.44, .chorusII = true } },

        { "17 Brass", { brass, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 6.5, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.35, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 0.0, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 8.69, .vcfLfo = 0.0, .vcfKybd = 3.79,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 6.8,
                  .attack = 2.5, .decay = 4.0, .sustain = 5.68, .release = 1.78, .chorusI = true } },

        { "18 Phase Brass", { brass, moving, original },
          Patch { .lfoRate = 6.89, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 10.0, .pwmMode = PwmMode::envelope,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 2.88, .vcfRes = 0.86, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.44, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::gate, .vcaLevel = 4.42,
                  .attack = 2.0, .decay = 4.0, .sustain = 4.28, .release = 3.22, .chorusI = true } },

        { "21 Piano 1", { keys, original },
          Patch { .lfoRate = 6.44, .lfoDelay = 3.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 4.63, .pwm = 6.1, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 0.86, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 6.94, .vcfLfo = 0.0, .vcfKybd = 3.86,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.19,
                  .attack = 0.0, .decay = 8.0, .sustain = 1.28, .release = 2.97 } },

        { "22 Piano 2", { keys, original },
          Patch { .lfoRate = 5.11, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 4.49, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 4.46, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.58, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.47, .vcfLfo = 1.98, .vcfKybd = 7.78,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.78,
                  .attack = 0.0, .decay = 7.5, .sustain = 0.0, .release = 3.84 } },

        { "23 Celesta", { keys, bright, original },
          Patch { .lfoRate = 4.79, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 4.77, .pwmMode = PwmMode::envelope,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 3.65, .vcfRes = 7.99, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.89,
                  .attack = 0.0, .decay = 6.5, .sustain = 1.77, .release = 5.35 } },

        { "24 Mellow Piano", { keys, warm, original },
          Patch { .lfoRate = 5.67, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 5.12, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.3, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.74, .vcfLfo = 1.07, .vcfKybd = 8.97,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.4,
                  .attack = 1.0, .decay = 7.5, .sustain = 1.98, .release = 9.22, .chorusI = true } },

        { "25 Harpsichord 1", { keys, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 4.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 3.3, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 7.5, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 3.3, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.02, .vcfLfo = 0.0, .vcfKybd = 6.45,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 3.93,
                  .attack = 0.0, .decay = 6.0, .sustain = 3.58, .release = 2.81, .chorusI = true } },

        { "26 Harpsichord 2", { keys, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 2.33, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 8.9, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 5.05, .vcfRes = 2.6, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.74, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 4.56,
                  .attack = 0.0, .decay = 5.0, .sustain = 1.63, .release = 4.96, .chorusII = true } },

        { "27 Guitar", { pluck, original },
          Patch { .lfoRate = 6.58, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 5.86, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 2,
                  .vcfFreq = 3.02, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 4.56, .vcfLfo = 1.35, .vcfKybd = 4.77,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 9.18,
                  .attack = 0.0, .decay = 5.5, .sustain = 3.51, .release = 6.61 } },

        { "28 Synthesizer Harp", { pluck, original },
          Patch { .lfoRate = 4.48, .lfoDelay = 8.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.06, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 4.91, .vcfLfo = 0.0, .vcfKybd = 7.85,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.86,
                  .attack = 0.0, .decay = 5.5, .sustain = 3.13, .release = 5.26, .chorusI = true } },

        { "31 Bass 1", { bass, original },
          Patch { .lfoRate = 5.41, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::sixteenFoot, .dcoLfo = 0.0, .pwm = 5.05, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = true, .sub = 3.16, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.23, .vcfRes = 2.47, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 3.3, .vcfLfo = 0.0, .vcfKybd = 0.0,
                  .vcaMode = VcaMode::gate, .vcaLevel = 4.42,
                  .attack = 0.0, .decay = 4.0, .sustain = 0.72, .release = 2.41, .chorusI = true } },

        { "32 Bass 2", { bass, original },
          Patch { .lfoRate = 5.41, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::sixteenFoot, .dcoLfo = 0.0, .pwm = 5.05, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 3.3, .vcfRes = 5.05, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 4.35, .vcfLfo = 0.0, .vcfKybd = 4.49,
                  .vcaMode = VcaMode::gate, .vcaLevel = 4.07,
                  .attack = 0.0, .decay = 3.0, .sustain = 3.51, .release = 2.41, .chorusI = true } },

        { "33 Clavichord 1", { keys, original },
          Patch { .lfoRate = 6.44, .lfoDelay = 2.5, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::sixteenFoot, .dcoLfo = 4.07, .pwm = 8.06, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 0.0, .vcfRes = 2.95, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 8.13, .vcfLfo = 0.0, .vcfKybd = 5.96,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.15,
                  .attack = 0.0, .decay = 5.0, .sustain = 3.44, .release = 1.49, .chorusI = true } },

        { "34 Clavichord 2", { keys, moving, original },
          Patch { .lfoRate = 1.38, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::sixteenFoot, .dcoLfo = 0.0, .pwm = 8.27, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 5.47, .vcfRes = 6.98, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 1.77, .vcfLfo = 2.33, .vcfKybd = 7.26,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.5, .sustain = 1.63, .release = 2.32 } },

        { "35 Pizzicato Sound 1", { pluck, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 3.65, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 4.21, .vcfRes = 2.6, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.74, .vcfLfo = 2.67, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.43,
                  .attack = 0.0, .decay = 2.0, .sustain = 3.72, .release = 5.63, .chorusI = true } },

        { "36 Pizzicato Sound 2", { pluck, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 2.33, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 3.16, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 5.05, .vcfRes = 2.6, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.74, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.75,
                  .attack = 0.0, .decay = 3.0, .sustain = 2.74, .release = 4.3, .chorusII = true } },

        { "37 Xylophone", { pluck, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 5.12, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 3.93, .vcfRes = 4.98, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.95, .vcfLfo = 0.0, .vcfKybd = 5.68,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.5, .sustain = 0.0, .release = 3.97 } },

        { "38 Glockenspiel", { pluck, bright, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 4.14, .vcfRes = 5.19, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 3.02, .vcfLfo = 0.0, .vcfKybd = 5.68,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 8.62,
                  .attack = 0.0, .decay = 3.0, .sustain = 2.47, .release = 4.79 } },

        { "41 Violin", { strings, lead, original },
          Patch { .lfoRate = 6.3, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.91, .pwm = 0.0, .pwmMode = PwmMode::lfo,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 6.73, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 6.52,
                  .attack = 4.0, .decay = 0.0, .sustain = 10.0, .release = 4.46 } },

        { "42 Trumpet", { brass, lead, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 6.5, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.35, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 0.0, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 8.69, .vcfLfo = 0.0, .vcfKybd = 3.79,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.26,
                  .attack = 2.5, .decay = 4.0, .sustain = 5.68, .release = 1.78 } },

        { "43 Horn", { brass, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 7.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 1.77, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.47, .vcfLfo = 1.49, .vcfKybd = 4.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.64,
                  .attack = 4.0, .decay = 5.0, .sustain = 6.1, .release = 3.63 } },

        { "44 Tuba", { brass, bass, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 7.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::sixteenFoot, .dcoLfo = 1.63, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 1.49, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 6.1, .vcfLfo = 0.0, .vcfKybd = 4.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 9.32,
                  .attack = 3.0, .decay = 4.0, .sustain = 4.14, .release = 3.63 } },

        { "45 Flute", { lead, original },
          Patch { .lfoRate = 6.11, .lfoDelay = 5.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 1.21, .hpf = 1,
                  .vcfFreq = 4.77, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 1.84, .vcfKybd = 6.1,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 2.0, .decay = 6.0, .sustain = 5.26, .release = 2.72 } },

        { "46 Clarinet", { lead, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 6.5, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.42, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 4.7, .vcfRes = 3.16, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.33, .vcfLfo = 0.0, .vcfKybd = 6.1,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 6.98,
                  .attack = 2.5, .decay = 6.0, .sustain = 5.82, .release = 2.72 } },

        { "47 Oboe", { lead, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 6.5, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.63, .pwm = 6.66, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 3,
                  .vcfFreq = 4.49, .vcfRes = 4.98, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 2.33, .vcfLfo = 0.0, .vcfKybd = 4.84,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 2.0, .decay = 6.0, .sustain = 5.68, .release = 2.49 } },

        { "48 English Horn", { lead, original },
          Patch { .lfoRate = 5.5, .lfoDelay = 7.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::sixteenFoot, .dcoLfo = 1.77, .pwm = 6.7, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 3,
                  .vcfFreq = 4.84, .vcfRes = 6.66, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 1.42, .vcfKybd = 4.84,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 2.0, .decay = 6.0, .sustain = 5.68, .release = 2.49 } },

        { "51 Funny Cat", { effect, original },
          Patch { .lfoRate = 6.3, .lfoDelay = 2.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 2.88, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 1.28, .vcfRes = 7.36, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.12, .vcfLfo = 1.63, .vcfKybd = 4.98,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 8.34,
                  .attack = 2.5, .decay = 4.0, .sustain = 10.0, .release = 0.0 } },

        { "52 Wah Brass", { brass, original },
          Patch { .lfoRate = 6.3, .lfoDelay = 2.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 2.95, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 2.88, .vcfRes = 6.91, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 4.56, .vcfLfo = 0.0, .vcfKybd = 5.68,
                  .vcaMode = VcaMode::gate, .vcaLevel = 6.59,
                  .attack = 3.0, .decay = 3.0, .sustain = 4.28, .release = 2.2 } },

        { "53 Phase Combination", { keys, original },
          Patch { .lfoRate = 6.3, .lfoDelay = 2.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 8.27, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 5.75, .vcfRes = 1.84, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 3.02, .vcfLfo = 0.0, .vcfKybd = 1.91,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 3.02,
                  .attack = 0.0, .decay = 7.0, .sustain = 1.98, .release = 2.16, .chorusI = true } },

        { "54 Reed 1", { lead, original },
          Patch { .lfoRate = 6.44, .lfoDelay = 2.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 4.07, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 0.79, .vcfRes = 5.82, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 7.08, .vcfLfo = 0.0, .vcfKybd = 4.98,
                  .vcaMode = VcaMode::gate, .vcaLevel = 5.75,
                  .attack = 0.0, .decay = 8.5, .sustain = 5.02, .release = 0.52, .chorusI = true } },

        { "55 Popcorn", { pluck, original },
          Patch { .lfoRate = 1.38, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 2.53, .vcfRes = 1.98, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.26, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 8.34,
                  .attack = 0.0, .decay = 3.0, .sustain = 1.63, .release = 0.0 } },

        { "56 Reed 2", { keys, original },
          Patch { .lfoRate = 4.48, .lfoDelay = 8.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 1.8, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.79, .vcfLfo = 0.0, .vcfKybd = 7.85,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 4.67,
                  .attack = 0.0, .decay = 5.5, .sustain = 3.13, .release = 5.72, .chorusI = true } },

        { "57 Reed 3", { lead, original },
          Patch { .lfoRate = 6.44, .lfoDelay = 2.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::fourFoot, .dcoLfo = 1.84, .pwm = 5.12, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 2.95, .vcfRes = 1.63, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 3.02, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.72,
                  .attack = 2.5, .decay = 0.0, .sustain = 10.0, .release = 2.07 } },

        { "58 PWM Chorus", { pad, moving, original },
          Patch { .lfoRate = 4.48, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 7.74, .pwmMode = PwmMode::lfo,
                  .pulse = true, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 8.16, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 1.63,
                  .attack = 3.0, .decay = 0.0, .sustain = 10.0, .release = 3.97, .chorusII = true } },

        { "61 Synthesizer Organ", { organ, original },
          Patch { .lfoRate = 5.41, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 6.59, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 7.5, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 2.6, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.02, .vcfLfo = 1.63, .vcfKybd = 6.45,
                  .vcaMode = VcaMode::gate, .vcaLevel = 4.7,
                  .attack = 0.0, .decay = 2.0, .sustain = 4.7, .release = 2.49, .chorusII = true } },

        { "62 Effect Sound 1", { effect, original },
          Patch { .lfoRate = 5.41, .lfoDelay = 6.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 1.63, .pwm = 10.0, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = true, .sub = 7.15, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 6.66, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 4.42, .vcfLfo = 0.0, .vcfKybd = 6.45,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 6.7,
                  .attack = 0.0, .decay = 5.0, .sustain = 0.0, .release = 5.44, .chorusI = true } },

        { "63 Effect Sound 2", { pad, effect, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 9.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 3.3, .pwmMode = PwmMode::lfo,
                  .pulse = false, .saw = true, .sub = 6.52, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 6.45, .vcfRes = 2.67, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 4.0, .vcfLfo = 0.0, .vcfKybd = 1.03,
                  .vcaMode = VcaMode::gate, .vcaLevel = 3.93,
                  .attack = 6.5, .decay = 5.5, .sustain = 1.63, .release = 6.87, .chorusI = true } },

        { "64 Space Harp", { pluck, effect, original },
          Patch { .lfoRate = 5.75, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.91, .pwm = 0.0, .pwmMode = PwmMode::envelope,
                  .pulse = false, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 6.45, .vcfRes = 5.02, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.26, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 6.1,
                  .attack = 0.0, .decay = 8.0, .sustain = 8.13, .release = 9.54, .chorusI = true } },

        { "65 Funk", { effect, original },
          Patch { .lfoRate = 4.55, .lfoDelay = 2.5, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 6.03, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = true, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 7.5, .vcfRes = 6.03, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 5.02, .vcfLfo = 0.0, .vcfKybd = 4.42,
                  .vcaMode = VcaMode::gate, .vcaLevel = 2.33,
                  .attack = 6.0, .decay = 5.0, .sustain = 0.0, .release = 0.0, .chorusI = true } },

        { "66 Space Sound 1", { effect, original },
          Patch { .lfoRate = 6.42, .lfoDelay = 7.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.91, .pwm = 4.56, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = false, .sub = 10.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 6.45, .vcfRes = 6.87, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 5.33, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::gate, .vcaLevel = 3.02,
                  .attack = 0.0, .decay = 8.0, .sustain = 0.0, .release = 3.3, .chorusI = true } },

        { "67 Mysterious Invention", { effect, moving, original },
          Patch { .lfoRate = 6.42, .lfoDelay = 8.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 1.91, .pwm = 8.34, .pwmMode = PwmMode::envelope,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 8.09, .vcfRes = 6.87, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 5.82, .vcfLfo = 2.12, .vcfKybd = 0.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 5.05,
                  .attack = 0.0, .decay = 10.0, .sustain = 0.0, .release = 10.0 } },

        { "68 Space Sound 2", { pad, effect, original },
          Patch { .lfoRate = 4.55, .lfoDelay = 3.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 6.03, .pwmMode = PwmMode::manual,
                  .pulse = true, .saw = true, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 2.12, .vcfRes = 8.69, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 5.75, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 2.33,
                  .attack = 10.0, .decay = 10.0, .sustain = 10.0, .release = 10.0, .chorusI = true } },

        { "71 Percussive Sound 1", { pluck, effect, original },
          Patch { .lfoRate = 0.86, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::envelope,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 10.0, .hpf = 1,
                  .vcfFreq = 4.07, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 1.24, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.0, .sustain = 0.0, .release = 3.97 } },

        { "72 Percussive Sound 2", { pluck, effect, original },
          Patch { .lfoRate = 0.86, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::envelope,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 5.23, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 3.27, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.0, .sustain = 0.0, .release = 3.97 } },

        { "73 Whistle", { lead, effect, original },
          Patch { .lfoRate = 6.04, .lfoDelay = 5.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 2.92, .hpf = 1,
                  .vcfFreq = 3.44, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 1.35, .vcfLfo = 1.28, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 8.37,
                  .attack = 3.0, .decay = 0.0, .sustain = 10.0, .release = 0.77 } },

        { "74 Effect Sound 3", { effect, original },
          Patch { .lfoRate = 5.9, .lfoDelay = 4.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::envelope,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 1,
                  .vcfFreq = 3.44, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 1.31, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 4.0, .sustain = 5.33, .release = 7.69 } },

        { "75 UFO", { effect, moving, original },
          Patch { .lfoRate = 7.0, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 1.98, .hpf = 0,
                  .vcfFreq = 0.0, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 6.98, .vcfLfo = 3.86, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 3.76,
                  .attack = 0.0, .decay = 6.0, .sustain = 10.0, .release = 8.97, .chorusI = true } },

        { "76 Space Sound 3", { effect, original },
          Patch { .lfoRate = 7.0, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::fourFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::manual,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 1.98, .hpf = 0,
                  .vcfFreq = 5.02, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 4.0, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 4.84,
                  .attack = 0.0, .decay = 10.0, .sustain = 0.0, .release = 10.0, .chorusI = true } },

        { "77 Surf", { effect, moving, original },
          Patch { .lfoRate = 0.0, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::automatic,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::envelope,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 10.0, .hpf = 0,
                  .vcfFreq = 5.61, .vcfRes = 0.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 0.0, .vcfLfo = 5.96, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 7.53,
                  .attack = 0.0, .decay = 4.0, .sustain = 10.0, .release = 9.15 } },

        { "78 Synthesizer Drum", { pluck, effect, original },
          Patch { .lfoRate = 1.38, .lfoDelay = 0.0, .lfoTrigger = LfoTrigger::manual,
                  .range = Range::eightFoot, .dcoLfo = 0.0, .pwm = 0.0, .pwmMode = PwmMode::envelope,
                  .pulse = false, .saw = false, .sub = 0.0, .noise = 0.0, .hpf = 0,
                  .vcfFreq = 1.77, .vcfRes = 10.0, .vcfPolarity = EnvelopePolarity::normal, .vcfEnv = 4.14, .vcfLfo = 0.0, .vcfKybd = 10.0,
                  .vcaMode = VcaMode::envelope, .vcaLevel = 8.27,
                  .attack = 0.0, .decay = 5.0, .sustain = 0.0, .release = 6.07 } },

        // Built on LFO 2, most of them on the song's tempo, and on ENV 2.
        { "Gated Pad", { pad, bright, moving },
          Patch { .pwm = 5.0, .pulse = true,
                  .vcfFreq = 5.4, .vcfRes = 3.4, .vcfEnv = 2.4, .vcfKybd = 5.0,
                  .vcaLevel = 3.8,
                  .attack = 1.5, .decay = 5.0, .sustain = 9.0, .release = 4.8, .chorusII = true,
                  .drift = 2.5,
                  .lfo2Target = Lfo2Target::volume, .lfo2Depth = 8.0, .lfo2Wave = Lfo2Wave::square, .lfo2Clock = Lfo2Clock::eighth } },

        { "Dotted Pulse", { pad, warm, moving },
          Patch { .sub = 2.5,
                  .vcfFreq = 3.8, .vcfRes = 5.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.8,
                  .attack = 2.5, .decay = 5.0, .sustain = 9.0, .release = 5.0, .chorusI = true,
                  .drift = 2.5,
                  .lfo2Target = Lfo2Target::cutoff, .lfo2Depth = 5.0, .lfo2Wave = Lfo2Wave::sawDown, .lfo2Clock = Lfo2Clock::eighthDotted } },

        { "Four Bar Sweep", { pad, warm, moving },
          Patch { .pwm = 4.0, .pulse = true, .sub = 2.0,
                  .vcfFreq = 4.4, .vcfRes = 5.5, .vcfEnv = 0.0, .vcfKybd = 4.0,
                  .vcaLevel = 4.0,
                  .attack = 5.5, .decay = 5.0, .sustain = 10.0, .release = 6.5, .chorusII = true,
                  .drift = 4.0,
                  .lfo2Target = Lfo2Target::cutoff, .lfo2Depth = 5.0, .lfo2Wave = Lfo2Wave::sine, .lfo2Clock = Lfo2Clock::fourBars } },

        { "Panned Keys", { keys, warm, moving, velocity },
          Patch { .pwm = 4.5, .pulse = true, .saw = false, .sub = 1.5,
                  .vcfFreq = 4.2, .vcfRes = 2.0, .vcfEnv = 3.9, .vcfKybd = 6.8,
                  .vcaLevel = 8.2,
                  .attack = 0.0, .decay = 5.3, .sustain = 1.5, .release = 4.0,
                  .velocityVca = 5.0, .velocityVcf = 5.0, .drift = 2.0,
                  .lfo2Target = Lfo2Target::pan, .lfo2Depth = 7.0, .lfo2Wave = Lfo2Wave::sine, .lfo2Clock = Lfo2Clock::half } },

        { "Random Sixteenths", { effect, moving, bright },
          Patch { .pwm = 5.0, .pulse = true,
                  .vcfFreq = 4.6, .vcfRes = 7.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 4.6,
                  .attack = 0.5, .decay = 5.0, .sustain = 9.0, .release = 3.5, .chorusI = true,
                  .lfo2Target = Lfo2Target::cutoff, .lfo2Depth = 7.0, .lfo2Wave = Lfo2Wave::random, .lfo2Clock = Lfo2Clock::sixteenth } },

        { "Triplet Wobble", { bass, moving, mono },
          Patch { .range = Range::sixteenFoot, .pwm = 3.0, .pulse = true, .sub = 6.0,
                  .vcfFreq = 4.2, .vcfRes = 6.0, .vcfEnv = 0.0, .vcfKybd = 4.0,
                  .vcaLevel = 9.0,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.2,
                  .assign = VoiceAssign::mono, .portamento = 4.0, .drive = 8.0,
                  .lfo2Target = Lfo2Target::cutoff, .lfo2Depth = 7.0, .lfo2Wave = Lfo2Wave::sine, .lfo2Clock = Lfo2Clock::quarterTriplet } },

        { "Pumping Bass", { bass, warm, moving, mono },
          Patch { .range = Range::sixteenFoot, .pwm = 2.0, .pulse = true, .sub = 6.5,
                  .vcfFreq = 4.6, .vcfRes = 3.0, .vcfEnv = 2.4, .vcfKybd = 4.0,
                  .vcaLevel = 10.0,
                  .attack = 0.0, .decay = 3.5, .sustain = 8.0, .release = 1.2,
                  .assign = VoiceAssign::mono, .drive = 7.0,
                  .lfo2Target = Lfo2Target::volume, .lfo2Depth = 8.0, .lfo2Wave = Lfo2Wave::sawUp, .lfo2Clock = Lfo2Clock::quarter } },

        { "Spinning Organ", { organ, warm, moving },
          Patch { .lfoRate = 5.6, .dcoLfo = 1.55, .pulse = true, .saw = false, .sub = 6.0, .hpf = 1,
                  .vcfFreq = 5.6, .vcfRes = 1.0, .vcfEnv = 0.0, .vcfLfo = 1.7, .vcfKybd = 5.9,
                  .vcaMode = VcaMode::gate, .vcaLevel = 4.2,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusI = true,
                  .drive = 7.0,
                  .lfo2Target = Lfo2Target::lfoRate, .lfo2Depth = 6.0, .lfo2Wave = Lfo2Wave::sine, .lfo2Clock = Lfo2Clock::twoBars } },

        { "Resonant Tide", { pad, effect, moving },
          Patch { .sub = 1.5, .noise = 1.0,
                  .vcfFreq = 4.6, .vcfRes = 5.0, .vcfEnv = 1.8, .vcfKybd = 6.0,
                  .vcaLevel = 7.7,
                  .attack = 5.0, .decay = 6.0, .sustain = 8.0, .release = 6.0, .chorusII = true,
                  .drift = 3.0,
                  .lfo2Target = Lfo2Target::resonance, .lfo2Depth = 6.0, .lfo2Wave = Lfo2Wave::sine, .lfo2Clock = Lfo2Clock::bar } },

        { "Late Brass", { brass, warm, velocity },
          Patch { .pwm = 3.0, .pulse = true,
                  .vcfFreq = 3.3, .vcfRes = 2.8, .vcfEnv = 5.0, .vcfKybd = 5.5,
                  .vcaLevel = 3.6,
                  .attack = 1.2, .decay = 3.0, .sustain = 9.0, .release = 2.6, .chorusI = true,
                  .velocityVcf = 4.0, .aftertouchVcf = 3.0,
                  .filterEnvelope = true, .filterAttack = 4.6, .filterDecay = 5.0, .filterSustain = 5.5, .filterRelease = 3.0,
                  .drift = 2.5 } },

        { "Struck Strings", { strings, pluck, bright, velocity },
          Patch { .lfoRate = 4.4, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 4.6, .vcfRes = 2.4, .vcfEnv = 4.4, .vcfKybd = 6.0,
                  .vcaLevel = 4.6,
                  .attack = 0.6, .decay = 5.0, .sustain = 8.5, .release = 4.8, .chorusII = true,
                  .velocityVcf = 5.0,
                  .filterEnvelope = true, .filterAttack = 0.0, .filterDecay = 3.4, .filterSustain = 2.0, .filterRelease = 4.0,
                  .drift = 2.5 } },

        { "Cloud Bank", { pad, warm, moving },
          Patch { .pwm = 5.0, .pulse = true, .saw = false, .sub = 2.5, .hpf = 1,
                  .vcfFreq = 4.7, .vcfRes = 3.0, .vcfEnv = 3.0, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 6.0, .decay = 5.0, .sustain = 9.0, .release = 8.4, .chorusI = true,
                  .filterEnvelope = true, .filterAttack = 8.0, .filterDecay = 7.5, .filterSustain = 5.0, .filterRelease = 8.2,
                  .drift = 4.0,
                  .lfo2Target = Lfo2Target::pulseWidth, .lfo2Depth = 5.0, .lfo2Wave = Lfo2Wave::sine, .lfo2Clock = Lfo2Clock::internal, .lfo2Rate = 1.5 } },
    } };
}

std::span<const FactoryPreset> factoryPresets() noexcept
{
    return presets;
}

} // namespace junomos
