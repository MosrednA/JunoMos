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
    }

    return "";
}

namespace
{
    using enum Tag;

    // Each patch is the panel written out, in the order of the panel: only
    // what differs from a sawtooth through the half-open filter is named.
    // VCA LEVEL evens them out as far as it reaches: down for full chords of
    // bright sounds, up for basses, leads and dark pads. One voice, or six on
    // one key, never adds up to a chord, so MONO and UNISON stand higher
    // still (9.5 is 4 dB above 7.4). The first 64 were
    // written before the extras and were given them afterwards where they
    // fit; the last 16 are built on them.
    const std::array<FactoryPreset, 80> presets { {
        { "Init Saw", { bright },
          Patch { .chorusI = true } },

        { "String Ensemble", { strings, pad, warm },
          Patch { .lfoRate = 4.1, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.8, .vcfRes = 1.4, .vcfEnv = 0.5, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 4.8, .decay = 3.7, .sustain = 8.5, .release = 3.8, .chorusI = true,
                  .drift = 2.0 } },

        { "PWM Pad", { pad, moving },
          Patch { .lfoRate = 3.4, .pwm = 6.9, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .sub = 2.6,
                  .vcfFreq = 4.9, .vcfRes = 3.0, .vcfEnv = 2.4, .vcfKybd = 4.0,
                  .attack = 5.6, .decay = 5.1, .sustain = 7.0, .release = 4.6, .chorusII = true,
                  .drift = 2.0 } },

        { "Warm Pad", { pad, warm },
          Patch { .sub = 3.1,
                  .vcfFreq = 4.6, .vcfRes = 2.6, .vcfEnv = 2.9, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 5.2, .decay = 5.9, .sustain = 6.0, .release = 4.8, .chorusI = true,
                  .aftertouchVcf = 3.0, .drift = 3.0 } },

        { "Slow Sweep", { pad, moving, effect },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 2.6, .vcfRes = 6.8, .vcfEnv = 6.2, .vcfKybd = 3.0,
                  .attack = 8.4, .decay = 7.5, .sustain = 3.5, .release = 5.1, .chorusI = true } },

        { "Glass Voices", { pad, bright },
          Patch { .lfoRate = 6.0, .lfoDelay = 6.2, .dcoLfo = 0.3, .pwm = 7.7, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.5, .vcfRes = 5.3, .vcfEnv = 1.0, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 4.3, .decay = 3.7, .sustain = 8.0, .release = 4.1, .chorusII = true } },

        { "Brass", { brass, bright, velocity },
          Patch { .vcfFreq = 3.4, .vcfRes = 2.7, .vcfEnv = 5.2, .vcfKybd = 5.5,
                  .vcaLevel = 7.4,
                  .attack = 3.0, .decay = 3.8, .sustain = 6.0, .release = 2.0, .chorusI = true,
                  .velocityVcf = 4.0, .aftertouchVcf = 3.0 } },

        { "Vibrato Lead", { lead, bright, mono },
          Patch { .lfoRate = 6.1, .lfoDelay = 6.2, .dcoLfo = 0.6, .pwm = 3.2, .pulse = true,
                  .vcfFreq = 5.9, .vcfRes = 4.2, .vcfEnv = 1.9, .vcfKybd = 8.0,
                  .vcaLevel = 9.5,
                  .attack = 0.6, .decay = 2.7, .sustain = 8.0, .release = 1.8,
                  .assign = VoiceAssign::mono, .portamento = 4.0, .aftertouchVcf = 3.0 } },

        { "Soft Keys", { keys, warm, velocity },
          Patch { .pwm = 6.0, .pulse = true, .saw = false, .sub = 1.7,
                  .vcfFreq = 4.2, .vcfRes = 2.6, .vcfEnv = 3.6, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 4.8, .sustain = 2.0, .release = 3.2, .chorusI = true,
                  .velocityVca = 4.0, .velocityVcf = 4.0 } },

        { "Organ", { organ, keys },
          Patch { .pulse = true, .saw = false, .sub = 7.0, .hpf = 1,
                  .vcfFreq = 5.8, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 6.2,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusII = true } },

        { "Pluck", { pluck, bright, velocity },
          Patch { .pwm = 4.8, .pulse = true,
                  .vcfFreq = 3.5, .vcfRes = 5.0, .vcfEnv = 5.5, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.4, .sustain = 0.0, .release = 2.4, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 4.0 } },

        { "Sub Bass", { bass, warm, mono },
          Patch { .range = Range::sixteenFoot, .pulse = true, .saw = false, .sub = 8.7,
                  .vcfFreq = 3.7, .vcfRes = 3.0, .vcfEnv = 3.3, .vcfKybd = 4.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 3.2, .sustain = 4.0, .release = 1.3,
                  .assign = VoiceAssign::mono } },

        { "Rubber Bass", { bass, moving, mono },
          Patch { .range = Range::sixteenFoot, .sub = 3.5,
                  .vcfFreq = 2.5, .vcfRes = 7.3, .vcfEnv = 5.2, .vcfKybd = 5.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 2.5, .sustain = 1.0, .release = 1.6,
                  .assign = VoiceAssign::mono, .portamento = 4.5 } },

        { "Sea Wind", { effect, moving },
          Patch { .lfoRate = 2.1, .saw = false, .noise = 10.0,
                  .vcfFreq = 4.8, .vcfRes = 8.0, .vcfEnv = 0.0, .vcfLfo = 3.5, .vcfKybd = 0.0,
                  .vcaLevel = 4.4,
                  .attack = 7.3, .decay = 2.7, .sustain = 10.0, .release = 5.9, .chorusI = true } },

        // Pads.
        { "Analog Dawn", { pad, warm, moving },
          Patch { .lfoRate = 3.6, .pwm = 4.8, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 1.7,
                  .vcfFreq = 4.1, .vcfRes = 3.8, .vcfEnv = 3.3, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 6.4, .decay = 6.7, .sustain = 6.0, .release = 5.1, .chorusII = true,
                  .drift = 4.0 } },

        { "Dark Velvet", { pad, warm },
          Patch { .sub = 4.4,
                  .vcfFreq = 3.5, .vcfRes = 2.6, .vcfEnv = 1.9, .vcfKybd = 3.0,
                  .vcaLevel = 7.4,
                  .attack = 5.6, .decay = 5.9, .sustain = 8.0, .release = 5.1, .chorusII = true,
                  .drift = 4.0 } },

        { "Shimmer Pad", { pad, bright, moving },
          Patch { .lfoRate = 5.1, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 2,
                  .vcfFreq = 6.3, .vcfRes = 4.2, .vcfEnv = 1.4, .vcfKybd = 6.0,
                  .vcaLevel = 6.7,
                  .attack = 5.6, .decay = 4.6, .sustain = 9.0, .release = 5.1, .chorusII = true } },

        { "Choir Pad", { pad, warm },
          Patch { .lfoRate = 4.3, .pwm = 7.3, .pwmMode = PwmMode::lfo, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 4.4, .vcfRes = 5.0, .vcfEnv = 1.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 5.9, .decay = 4.6, .sustain = 9.0, .release = 4.6, .chorusI = true,
                  .drift = 2.0 } },

        { "Frozen Lake", { pad, bright, effect },
          Patch { .lfoRate = 2.7, .pwm = 8.2, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 6.5, .vcfRes = 6.4, .vcfEnv = 0.0, .vcfLfo = 1.5, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 8.0, .decay = 2.7, .sustain = 10.0, .release = 6.7, .chorusII = true } },

        { "Twilight Swell", { pad, moving },
          Patch { .sub = 1.7,
                  .vcfFreq = 2.8, .vcfRes = 5.0, .vcfEnv = 5.7, .vcfKybd = 4.0,
                  .vcaLevel = 7.2,
                  .attack = 8.0, .decay = 7.5, .sustain = 6.0, .release = 5.9, .chorusI = true,
                  .drift = 3.0 } },

        { "Reverse Glow", { pad, moving, effect },
          Patch { .pwm = 4.0, .pulse = true,
                  .vcfFreq = 6.5, .vcfRes = 4.2, .vcfPolarity = EnvelopePolarity::inverted, .vcfEnv = 4.7, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 6.4, .decay = 6.7, .sustain = 4.0, .release = 4.6, .chorusII = true } },

        { "Ensemble Pad", { pad, strings, warm },
          Patch { .lfoRate = 4.4, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 1.7,
                  .vcfFreq = 5.1, .vcfRes = 2.6, .vcfEnv = 1.4, .vcfKybd = 5.0,
                  .vcaLevel = 6.2,
                  .attack = 4.8, .decay = 4.6, .sustain = 9.0, .release = 4.6, .chorusI = true,
                  .drift = 3.0 } },

        { "Breathing Pad", { pad, moving },
          Patch { .lfoRate = 3.9, .sub = 2.6,
                  .vcfFreq = 3.9, .vcfRes = 4.6, .vcfEnv = 1.0, .vcfLfo = 2.5, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 5.6, .decay = 3.7, .sustain = 10.0, .release = 4.6, .chorusII = true,
                  .drift = 3.0 } },

        // Strings.
        { "Bright Strings", { strings, bright },
          Patch { .lfoRate = 6.1, .lfoDelay = 4.7, .dcoLfo = 0.25, .hpf = 2,
                  .vcfFreq = 6.3, .vcfRes = 1.4, .vcfEnv = 1.0, .vcfKybd = 6.0,
                  .vcaLevel = 6.9,
                  .attack = 4.3, .decay = 3.7, .sustain = 9.0, .release = 3.9, .chorusII = true,
                  .drift = 2.0 } },

        { "Chamber Strings", { strings, warm },
          Patch { .lfoRate = 6.0, .lfoDelay = 3.7, .dcoLfo = 0.2, .hpf = 1,
                  .vcfFreq = 5.3, .vcfRes = 2.2, .vcfEnv = 1.4, .vcfKybd = 6.0,
                  .vcaLevel = 6.9,
                  .attack = 4.5, .decay = 3.7, .sustain = 9.0, .release = 4.1, .chorusI = true,
                  .drift = 3.0 } },

        { "Low Strings", { strings, warm },
          Patch { .range = Range::sixteenFoot, .sub = 1.7,
                  .vcfFreq = 4.4, .vcfRes = 2.6, .vcfEnv = 1.4, .vcfKybd = 5.0,
                  .vcaLevel = 7.3,
                  .attack = 4.3, .decay = 3.7, .sustain = 9.0, .release = 4.1, .chorusI = true,
                  .drift = 3.0 } },

        { "Pizzicato", { strings, pluck, velocity },
          Patch { .vcfFreq = 5.2, .vcfRes = 2.6, .vcfEnv = 3.8, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.3, .decay = 2.7, .sustain = 0.0, .release = 2.5, .chorusI = true,
                  .velocityVca = 4.0, .velocityVcf = 3.0 } },

        { "Eighties Strings", { strings, bright, moving },
          Patch { .lfoRate = 4.6, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.6, .vcfRes = 3.0, .vcfEnv = 1.0, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 4.8, .decay = 3.7, .sustain = 9.0, .release = 4.4, .chorusII = true,
                  .drift = 2.0 } },

        // Brass.
        { "Soft Brass", { brass, warm, velocity },
          Patch { .vcfFreq = 3.0, .vcfRes = 2.2, .vcfEnv = 4.3, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 3.7, .decay = 4.1, .sustain = 6.5, .release = 2.4, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 3.0 } },

        { "Stab Brass", { brass, bright, velocity },
          Patch { .vcfFreq = 3.9, .vcfRes = 3.0, .vcfEnv = 6.2, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 1.4, .decay = 3.2, .sustain = 4.5, .release = 1.8, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 5.0 } },

        { "Horn Section", { brass, warm, velocity },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.7, .dcoLfo = 0.2, .pwm = 3.2, .pulse = true,
                  .vcfFreq = 3.5, .vcfRes = 2.6, .vcfEnv = 4.7, .vcfKybd = 6.0,
                  .vcaLevel = 7.1,
                  .attack = 3.2, .decay = 3.7, .sustain = 7.0, .release = 2.2, .chorusI = true,
                  .velocityVcf = 3.0, .aftertouchVcf = 4.0, .drift = 2.0 } },

        { "Fat Brass", { brass, bright, velocity },
          Patch { .sub = 3.5,
                  .vcfFreq = 3.0, .vcfRes = 3.8, .vcfEnv = 5.7, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 2.7, .decay = 4.1, .sustain = 5.0, .release = 2.1, .chorusII = true,
                  .velocityVcf = 4.0 } },

        // Keys.
        { "Electric Piano", { keys, warm, velocity },
          Patch { .pwm = 4.0, .pulse = true, .saw = false, .sub = 0.9, .hpf = 1,
                  .vcfFreq = 3.9, .vcfRes = 1.4, .vcfEnv = 4.3, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 5.1, .sustain = 0.0, .release = 3.7, .chorusI = true,
                  .velocityVca = 5.0, .velocityVcf = 6.0 } },

        { "Clav", { keys, pluck, bright, velocity },
          Patch { .pwm = 7.3, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 4.9, .vcfRes = 4.2, .vcfEnv = 4.7, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 0.0, .release = 1.8,
                  .velocityVca = 4.0, .velocityVcf = 5.0 } },

        { "Harpsichord", { keys, bright },
          Patch { .pwm = 6.4, .pulse = true, .hpf = 2,
                  .vcfFreq = 4.8, .vcfRes = 3.4, .vcfEnv = 4.3, .vcfKybd = 8.0,
                  .vcaLevel = 7.0,
                  .attack = 0.0, .decay = 3.2, .sustain = 0.0, .release = 2.7, .chorusII = true } },

        { "Vibraphone", { keys, pluck, warm, velocity },
          Patch { .pulse = true, .saw = false,
                  .vcfFreq = 3.7, .vcfRes = 2.6, .vcfEnv = 2.9, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.6, .sustain = 0.0, .release = 4.4, .chorusI = true, .chorusII = true,
                  .velocityVca = 5.0, .velocityVcf = 3.0 } },

        { "Music Box", { keys, pluck, bright, velocity },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.2, .vcfRes = 5.7, .vcfEnv = 1.9, .vcfKybd = 9.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.1, .sustain = 0.0, .release = 4.1, .chorusII = true,
                  .velocityVca = 3.0, .velocityVcf = 2.0 } },

        { "Funky Keys", { keys, bright, velocity },
          Patch { .pwm = 5.6, .pulse = true,
                  .vcfFreq = 3.0, .vcfRes = 5.7, .vcfEnv = 5.2, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.9, .sustain = 1.5, .release = 1.8, .chorusI = true,
                  .velocityVca = 3.0, .velocityVcf = 6.0 } },

        // Plucks.
        { "Arp Pluck", { pluck, bright },
          Patch { .pwm = 5.6, .pulse = true, .saw = false, .sub = 1.7,
                  .vcfFreq = 3.4, .vcfRes = 5.3, .vcfEnv = 5.2, .vcfKybd = 7.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.5, .sustain = 0.0, .release = 2.5, .chorusI = true } },

        { "Harp", { pluck, warm, velocity },
          Patch { .hpf = 1,
                  .vcfFreq = 3.7, .vcfRes = 2.6, .vcfEnv = 4.3, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 4.4, .sustain = 0.0, .release = 4.4, .chorusI = true,
                  .velocityVca = 5.0, .velocityVcf = 3.0 } },

        { "Kalimba", { pluck, keys, velocity },
          Patch { .range = Range::fourFoot, .pulse = true, .saw = false,
                  .vcfFreq = 3.7, .vcfRes = 6.1, .vcfEnv = 4.3, .vcfKybd = 9.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.1, .sustain = 0.0, .release = 3.1,
                  .velocityVca = 4.0, .velocityVcf = 3.0 } },

        { "Squelch Pluck", { pluck, moving, velocity },
          Patch { .vcfFreq = 3.0, .vcfRes = 7.5, .vcfEnv = 6.2, .vcfKybd = 6.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.9, .sustain = 0.0, .release = 2.9, .chorusI = true,
                  .velocityVca = 2.0, .velocityVcf = 5.0 } },

        { "Muted Guitar", { pluck, warm, velocity },
          Patch { .pwm = 4.0, .pulse = true, .hpf = 1,
                  .vcfFreq = 3.5, .vcfRes = 3.4, .vcfEnv = 3.8, .vcfKybd = 8.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.4, .sustain = 0.0, .release = 1.6,
                  .velocityVca = 4.0, .velocityVcf = 4.0 } },

        // Basses.
        { "Classic Bass", { bass, warm, velocity },
          Patch { .range = Range::sixteenFoot, .sub = 5.2,
                  .vcfFreq = 3.7, .vcfRes = 3.4, .vcfEnv = 3.8, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 5.0, .release = 1.0,
                  .velocityVcf = 3.0 } },

        { "Pulse Bass", { bass, bright, mono },
          Patch { .range = Range::sixteenFoot, .pwm = 6.4, .pulse = true, .saw = false, .sub = 3.5,
                  .vcfFreq = 3.4, .vcfRes = 4.2, .vcfEnv = 4.3, .vcfKybd = 5.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 2.7, .sustain = 4.0, .release = 1.0,
                  .assign = VoiceAssign::mono } },

        { "Acid Bass", { bass, moving, mono, velocity },
          Patch { .vcfFreq = 2.3, .vcfRes = 8.0, .vcfEnv = 6.2, .vcfKybd = 5.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 2.7, .sustain = 1.5, .release = 1.3,
                  .assign = VoiceAssign::mono, .portamento = 4.0, .velocityVcf = 5.0 } },

        { "Deep Sub", { bass, warm, mono },
          Patch { .range = Range::sixteenFoot, .saw = false, .sub = 8.7,
                  .vcfFreq = 2.7, .vcfRes = 0.0, .vcfEnv = 1.0, .vcfKybd = 3.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 3.7, .sustain = 9.0, .release = 1.3,
                  .assign = VoiceAssign::mono } },

        { "Pluck Bass", { bass, pluck, mono, velocity },
          Patch { .range = Range::sixteenFoot, .sub = 4.4,
                  .vcfFreq = 3.5, .vcfRes = 4.2, .vcfEnv = 5.2, .vcfKybd = 5.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 2.9, .sustain = 0.0, .release = 1.8,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVca = 3.0, .velocityVcf = 4.0 } },

        { "Punch Bass", { bass, bright, mono, velocity },
          Patch { .range = Range::sixteenFoot, .pwm = 4.0, .pulse = true, .sub = 4.4,
                  .vcfFreq = 2.8, .vcfRes = 3.8, .vcfEnv = 5.7, .vcfKybd = 5.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 2.0, .sustain = 2.5, .release = 0.9,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVcf = 4.0 } },

        { "PWM Bass", { bass, moving },
          Patch { .lfoRate = 4.7, .range = Range::sixteenFoot, .pwm = 6.4, .pwmMode = PwmMode::lfo, .pulse = true,
                  .saw = false, .sub = 4.4,
                  .vcfFreq = 3.5, .vcfRes = 3.4, .vcfEnv = 2.9, .vcfKybd = 4.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.2, .sustain = 5.0, .release = 1.0 } },

        { "Wobble Bass", { bass, moving, effect, mono },
          Patch { .lfoRate = 5.1, .range = Range::sixteenFoot, .sub = 3.5,
                  .vcfFreq = 2.5, .vcfRes = 6.4, .vcfEnv = 1.0, .vcfLfo = 5.0, .vcfKybd = 4.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.0,
                  .assign = VoiceAssign::mono, .portamento = 5.0 } },

        // Leads.
        { "Square Lead", { lead, warm, mono },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.2, .dcoLfo = 0.5, .pulse = true, .saw = false,
                  .vcfFreq = 4.4, .vcfRes = 3.4, .vcfEnv = 2.4, .vcfKybd = 7.0,
                  .vcaLevel = 9.5,
                  .attack = 0.3, .decay = 3.2, .sustain = 8.0, .release = 1.8, .chorusI = true,
                  .assign = VoiceAssign::mono, .portamento = 5.0 } },

        { "Resonant Lead", { lead, bright, mono },
          Patch { .lfoRate = 6.1, .lfoDelay = 4.7, .dcoLfo = 0.5,
                  .vcfFreq = 4.8, .vcfRes = 6.8, .vcfEnv = 3.3, .vcfKybd = 8.0,
                  .vcaLevel = 9.5,
                  .attack = 0.3, .decay = 3.2, .sustain = 6.0, .release = 1.8, .chorusI = true,
                  .assign = VoiceAssign::mono, .portamento = 3.5, .aftertouchVcf = 4.0 } },

        { "Soft Flute", { lead, warm, mono, velocity },
          Patch { .lfoRate = 5.9, .lfoDelay = 4.7, .dcoLfo = 0.35, .pulse = true, .saw = false, .noise = 1.5,
                  .vcfFreq = 3.5, .vcfRes = 2.6, .vcfEnv = 1.4, .vcfKybd = 8.0,
                  .vcaLevel = 9.5,
                  .attack = 2.0, .decay = 2.7, .sustain = 9.0, .release = 2.1,
                  .assign = VoiceAssign::mono, .velocityVca = 3.0 } },

        { "Reed Lead", { lead, bright, mono, velocity },
          Patch { .lfoRate = 6.0, .lfoDelay = 4.2, .dcoLfo = 0.4, .pwm = 8.6, .pulse = true, .saw = false, .hpf = 1,
                  .vcfFreq = 5.3, .vcfRes = 3.8, .vcfEnv = 1.9, .vcfKybd = 8.0,
                  .vcaLevel = 9.5,
                  .attack = 0.9, .decay = 2.7, .sustain = 8.0, .release = 1.8,
                  .assign = VoiceAssign::mono, .velocityVcf = 3.0, .aftertouchVcf = 3.0 } },

        { "Saw Lead", { lead, bright, velocity },
          Patch { .pwm = 4.8, .pulse = true, .sub = 2.6,
                  .vcfFreq = 4.8, .vcfRes = 4.2, .vcfEnv = 2.4, .vcfKybd = 7.0,
                  .vcaLevel = 7.1,
                  .attack = 0.0, .decay = 2.7, .sustain = 8.0, .release = 1.6, .chorusII = true,
                  .velocityVca = 2.0, .velocityVcf = 3.0 } },

        { "Wah Lead", { lead, moving, mono, velocity },
          Patch { .vcfFreq = 4.1, .vcfRes = 6.4, .vcfEnv = 5.2, .vcfKybd = 6.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 4.4, .sustain = 4.0, .release = 2.1,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVcf = 6.0 } },

        // Organs.
        { "Church Organ", { organ, warm },
          Patch { .pulse = true, .sub = 5.2,
                  .vcfFreq = 4.8, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 5.0,
                  .attack = 2.0, .decay = 2.7, .sustain = 10.0, .release = 3.7, .chorusI = true } },

        { "Rock Organ", { organ, bright, moving },
          Patch { .pulse = true, .sub = 6.1, .hpf = 1,
                  .vcfFreq = 6.1, .vcfRes = 1.4, .vcfEnv = 1.4, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 5.0,
                  .attack = 0.0, .decay = 1.6, .sustain = 0.0, .release = 0.0, .chorusI = true, .chorusII = true } },

        { "Harmonium", { organ, warm },
          Patch { .pwm = 7.3, .pulse = true, .saw = false, .sub = 3.5,
                  .vcfFreq = 4.1, .vcfRes = 2.6, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.2,
                  .attack = 2.3, .decay = 2.7, .sustain = 10.0, .release = 2.4, .chorusI = true } },

        // Effects.
        { "Laser", { effect, bright },
          Patch { .vcfFreq = 2.6, .vcfRes = 8.5, .vcfEnv = 7.6, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 3.2, .sustain = 0.0, .release = 2.7} },

        { "Robot Voice", { effect, moving },
          Patch { .lfoRate = 8.6, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true,
                  .vcfFreq = 3.9, .vcfRes = 6.4, .vcfEnv = 0.0, .vcfLfo = 3.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.0 } },

        { "Siren", { effect, moving },
          Patch { .lfoRate = 3.4, .dcoLfo = 10.0, .pulse = true, .saw = false,
                  .vcfFreq = 5.6, .vcfRes = 3.4, .vcfEnv = 0.0, .vcfKybd = 5.0,
                  .vcaLevel = 7.2,
                  .attack = 0.0, .decay = 2.7, .sustain = 10.0, .release = 1.6 } },

        { "Noise Hit", { effect, pluck },
          Patch { .saw = false, .noise = 10.0,
                  .vcfFreq = 6.5, .vcfRes = 3.4, .vcfEnv = 1.9, .vcfKybd = 5.0,
                  .vcaLevel = 6.5,
                  .attack = 0.0, .decay = 2.4, .sustain = 0.0, .release = 2.4 } },

        // Built on the extras: one voice or all six on a key, an envelope of
        // the filter's own, the drive, the drift, and what the hand does.
        { "Unison Lead", { lead, bright, unison },
          Patch { .lfoRate = 6.0, .lfoDelay = 5.5, .dcoLfo = 0.4, .pwm = 3.0, .pulse = true, .sub = 2.0,
                  .vcfFreq = 5.6, .vcfRes = 3.5, .vcfEnv = 2.5, .vcfKybd = 7.0,
                  .vcaLevel = 8.5,
                  .attack = 0.5, .decay = 4.0, .sustain = 7.5, .release = 2.5,
                  .assign = VoiceAssign::unison, .portamento = 4.0, .unisonDetune = 4.0, .aftertouchVcf = 4.0 } },

        { "Wide Stack", { lead, bright, unison },
          Patch { .vcfFreq = 6.5, .vcfRes = 1.5, .vcfEnv = 1.0, .vcfKybd = 6.0,
                  .vcaLevel = 8.5,
                  .attack = 1.5, .decay = 4.0, .sustain = 9.0, .release = 4.0, .chorusII = true,
                  .assign = VoiceAssign::unison, .unisonDetune = 6.0 } },

        { "Unison Bass", { bass, warm, unison },
          Patch { .range = Range::sixteenFoot, .sub = 5.0,
                  .vcfFreq = 3.2, .vcfRes = 3.5, .vcfEnv = 4.5, .vcfKybd = 4.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 3.5, .sustain = 4.0, .release = 1.5,
                  .assign = VoiceAssign::unison, .unisonDetune = 2.5, .drive = 6.5 } },

        { "Detuned Brass", { brass, bright, unison, velocity },
          Patch { .vcfFreq = 3.4, .vcfRes = 3.0, .vcfEnv = 5.5, .vcfKybd = 5.5,
                  .vcaLevel = 9.5,
                  .attack = 2.8, .decay = 4.0, .sustain = 6.0, .release = 2.2,
                  .assign = VoiceAssign::unison, .legato = false, .unisonDetune = 5.0,
                  .velocityVcf = 5.0, .aftertouchVcf = 4.0 } },

        { "Glide Lead", { lead, warm, mono },
          Patch { .lfoRate = 6.0, .lfoDelay = 6.0, .dcoLfo = 0.45, .pwm = 5.0, .pulse = true, .saw = false, .sub = 2.5,
                  .vcfFreq = 4.6, .vcfRes = 3.5, .vcfEnv = 2.8, .vcfKybd = 7.0,
                  .vcaLevel = 9.0,
                  .attack = 0.4, .decay = 3.5, .sustain = 8.0, .release = 2.0, .chorusI = true,
                  .assign = VoiceAssign::mono, .portamento = 6.0, .aftertouchVcf = 4.0 } },

        { "Theremin", { lead, effect, mono },
          Patch { .lfoRate = 6.2, .lfoDelay = 4.0, .dcoLfo = 0.6, .pulse = true, .saw = false,
                  .vcfFreq = 3.9, .vcfRes = 0.0, .vcfEnv = 0.0, .vcfKybd = 10.0,
                  .vcaLevel = 9.5,
                  .attack = 4.5, .decay = 2.7, .sustain = 10.0, .release = 4.0,
                  .assign = VoiceAssign::mono, .portamento = 7.0 } },

        { "Slide Bass", { bass, moving, mono, velocity },
          Patch { .range = Range::sixteenFoot, .pwm = 2.0, .pulse = true, .saw = false,
                  .vcfFreq = 2.6, .vcfRes = 7.5, .vcfEnv = 5.5, .vcfKybd = 5.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 3.0, .sustain = 1.0, .release = 1.5,
                  .assign = VoiceAssign::mono, .portamento = 5.0, .velocityVcf = 6.0, .drive = 7.5 } },

        { "Talking Bass", { bass, moving, mono },
          Patch { .range = Range::sixteenFoot, .sub = 4.0,
                  .vcfFreq = 2.2, .vcfRes = 6.5, .vcfEnv = 6.0, .vcfKybd = 4.0,
                  .vcaLevel = 9.5,
                  .attack = 0.0, .decay = 4.0, .sustain = 7.0, .release = 1.5,
                  .assign = VoiceAssign::mono, .legato = false,
                  .filterEnvelope = true, .filterAttack = 5.5, .filterDecay = 4.0, .filterSustain = 2.0,
                  .filterRelease = 2.0 } },

        { "Growl Bass", { bass, bright, mono, velocity },
          Patch { .range = Range::sixteenFoot, .pwm = 4.0, .pulse = true, .sub = 6.0,
                  .vcfFreq = 3.0, .vcfRes = 5.0, .vcfEnv = 4.5, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 0.0, .decay = 3.5, .sustain = 5.0, .release = 1.2,
                  .assign = VoiceAssign::mono, .legato = false, .velocityVcf = 4.0, .drive = 10.0 } },

        { "Plucked Pad", { pad, pluck, bright, velocity },
          Patch { .pwm = 4.0, .pulse = true, .sub = 1.5,
                  .vcfFreq = 3.0, .vcfRes = 4.0, .vcfEnv = 6.0, .vcfKybd = 6.0,
                  .vcaLevel = 6.8,
                  .attack = 0.5, .decay = 6.0, .sustain = 7.5, .release = 6.0, .chorusI = true,
                  .velocityVcf = 5.0,
                  .filterEnvelope = true, .filterAttack = 0.0, .filterDecay = 4.5, .filterSustain = 1.5,
                  .filterRelease = 4.0, .drift = 2.0 } },

        { "Slow Opener", { pad, warm, moving },
          Patch { .sub = 3.0,
                  .vcfFreq = 2.4, .vcfRes = 4.5, .vcfEnv = 6.0, .vcfKybd = 4.0,
                  .vcaLevel = 7.0,
                  .attack = 6.0, .decay = 2.7, .sustain = 10.0, .release = 8.0, .chorusI = true,
                  .filterEnvelope = true, .filterAttack = 9.5, .filterDecay = 8.5, .filterSustain = 5.0,
                  .filterRelease = 8.0, .drift = 4.0 } },

        { "Touch Piano", { keys, warm, velocity },
          Patch { .pwm = 3.5, .pulse = true, .saw = false, .sub = 1.0, .hpf = 1,
                  .vcfFreq = 3.4, .vcfRes = 1.5, .vcfEnv = 5.5, .vcfKybd = 7.5,
                  .vcaLevel = 7.4,
                  .attack = 0.0, .decay = 5.5, .sustain = 0.0, .release = 4.0, .chorusI = true,
                  .velocityVca = 7.0, .velocityVcf = 8.0 } },

        { "Glass Bells", { keys, pluck, bright, velocity },
          Patch { .range = Range::fourFoot, .pwm = 6.0, .pulse = true, .saw = false, .hpf = 2,
                  .vcfFreq = 5.5, .vcfRes = 7.0, .vcfEnv = 2.0, .vcfKybd = 9.0,
                  .vcaLevel = 8.5,
                  .attack = 0.0, .decay = 8.0, .sustain = 0.0, .release = 8.0, .chorusII = true,
                  .velocityVca = 5.0, .velocityVcf = 3.0, .drive = 2.0 } },

        { "Overdrive Organ", { organ, bright },
          Patch { .pulse = true, .saw = false, .sub = 7.0, .hpf = 1,
                  .vcfFreq = 5.6, .vcfRes = 2.0, .vcfEnv = 0.0, .vcfKybd = 6.0, .vcaMode = VcaMode::gate,
                  .vcaLevel = 5.0,
                  .attack = 0.0, .decay = 0.0, .sustain = 10.0, .release = 0.0, .chorusI = true,
                  .drive = 9.5 } },

        { "Tide", { pad, warm, moving },
          Patch { .lfoRate = 1.0, .pwm = 6.0, .pwmMode = PwmMode::lfo, .pulse = true, .sub = 2.0,
                  .vcfFreq = 3.6, .vcfRes = 5.0, .vcfEnv = 0.5, .vcfLfo = 4.0, .vcfKybd = 4.0,
                  .vcaLevel = 6.6,
                  .attack = 6.5, .decay = 5.0, .sustain = 10.0, .release = 8.5, .chorusII = true,
                  .drift = 5.0 } },

        { "Worn Strings", { strings, warm, moving },
          Patch { .lfoRate = 4.2, .pwm = 5.6, .pwmMode = PwmMode::lfo, .pulse = true, .hpf = 1,
                  .vcfFreq = 5.4, .vcfRes = 1.5, .vcfEnv = 0.5, .vcfKybd = 5.0,
                  .vcaLevel = 6.4,
                  .attack = 4.8, .decay = 3.7, .sustain = 8.5, .release = 4.5, .chorusI = true,
                  .drift = 8.0, .chorusDepth = 7.0, .chorusNoise = 5.0 } },
    } };
}

std::span<const FactoryPreset> factoryPresets() noexcept
{
    return presets;
}

} // namespace junomos
