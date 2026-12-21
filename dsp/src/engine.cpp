#include "junomos/engine.h"
#include "junomos/panel_laws.h"

#include <algorithm>

namespace junomos
{

namespace
{
    // Service Notes p. 9: R23, R21 and R37+R24 load the mixer at DC.
    // C5 connects R14 and R5 to it for audio. D1 and D2 conduct on the
    // negative halves, through R22+R30 and R25+R28 respectively. All
    // resistances in kilohms. Treat the noise source as low impedance.
    constexpr double dcLoad = 1.0 / (1.0 / 10 + 1.0 / 39 + 1.0 / 83);
    constexpr double filterPath = (vcf_circuit::inputResistor + vcf_circuit::stageShunt) / 1000.0;
    constexpr double resonancePath = (vcf_circuit::resonanceInputResistor + vcf_circuit::resonanceShunt) / 1000.0;
    constexpr double acLoad = 1.0 / (1.0 / dcLoad + 1.0 / filterPath + 1.0 / resonancePath);
    constexpr double subLoad = acLoad / (47 + 33);
    constexpr double pulseLoad = acLoad / (56 + 39);

    constexpr double smoothingSeconds = 0.005;

    /** Full scale against the filter's unit. Set so that the loudest thing
        the panel does at LEVEL 7 stays under full scale: six low notes with
        sawtooth, pulse and sub oscillator through the open filter and chorus
        I (checked in engine_tests.cpp). One voice with a
        sawtooth then peaks near -27 dBFS. Above LEVEL 7 such a chord goes
        over, as it overdrives what follows the instrument. Was 0.17 until
        the chorus's delayed copy was measured 1.6 dB louder, and 0.155 until
        the sub oscillator was (both 2026-12-20). */
    constexpr double outputScale = 0.142;

    /** How far the LFO moves the pitch each way with its slider at 10: 228
        cents on the recorded instrument (456 from peak to peak,
        docs/against-the-instrument.md). Service Notes p. 14 give the LFO's
        range on the master oscillator as 300 cents each way; the adjustment
        procedure has no trim for it, and a second instrument does not reach
        it either. What the slider does on the way there is
        panel_laws::lfoDepth; the bender's 700 are there too. */
    constexpr double lfoCentsAtTen = 228.0;

    /** Item 8-7 with patch 87: LFO at 10 sweeps the cutoff between 40-50 Hz
        and 4-5 kHz, a hundredfold, which is 3.32 octaves each way. The same
        course along the slider. */
    constexpr double lfoOctavesAtTen = 3.32;

    /** An estimate: the notes do not say how far the bender moves the cutoff.
        Taken equal to the LFO's reach, and straight along its slider. */
    constexpr double bendOctavesPerUnit = 0.332;

    // What the envelope's sliders give is in panel_laws.h.
    using panel_laws::attackSeconds;
    using panel_laws::decaySeconds;
    using panel_laws::releaseSeconds;

    /** Attack stops at 1. Decay and release have twice the time in which
        the VCA falls to 10 %, which it does while the envelope is still a
        little higher. */
    const double attackTimeConstants = std::log (Envelope::attackTarget / (Envelope::attackTarget - 1.0));
    const double decayTimeConstants = -2.0 * std::log (levels::vcaOpens + 0.1 * (1.0 - levels::vcaOpens));

    // The extras are our own; none of these comes from the notes.

    /** PORTAMENTO from 3 ms at 0.1 to 3 s at 10, exponential like the
        envelope's sliders, counted to 1 % of the way left. */
    double glideSeconds (double slider) noexcept { return 0.003 * std::pow (1000.0, slider / 10.0); }
    constexpr double glideTimeConstants = 4.605; // ln (100)

    /** DETUNE at 10 puts the outer voices of UNISON 25 cents either way. */
    constexpr double unisonCentsPerUnit = 2.5;

    /** UNISON sounds six voices where one would; spread apart they add up in
        power, so this keeps one key in UNISON about as loud as one voice. */
    constexpr double unisonGain = 0.408; // 1 / sqrt (6)

    /** The modulation wheel turned all the way gives a vibrato of 50 cents
        each way, a quarter tone. */
    constexpr double wheelCentsAtFull = 50.0;

    /** Aftertouch at 10, pressed all the way, opens the cutoff three octaves. */
    constexpr double pressureOctavesPerUnit = 0.3;

    /** DRIVE: the mixer's level into the filter, a quarter at 0 and four
        times at 10 (12 dB either way), the circuit's own at 5. */
    double driveGain (double slider) noexcept { return std::pow (4.0, (slider - 5.0) / 5.0); }

    /** How much of DRIVE's change in level the filter's output gives back,
        as a power of the gain: at 0.5 half of it in dB. With all of it
        given back a self-oscillating filter, which DRIVE does not touch,
        would grow 12 dB louder as DRIVE goes down; with none the sound only
        gets louder as it gets rougher. Set by measurement, see
        docs/extras.md. */
    constexpr double driveMakeupPower = 0.5;

    /** DRIFT's wander takes about this long to move: the time constant of
        its low-pass. */
    constexpr double driftSeconds = 1.5;

    // LFO 2 with DEPTH at 10, each way unless it says otherwise. On the pitch
    // the depth is squared, for a fine vibrato at the low end of the slider.
    constexpr double lfo2Octaves = 4.0;     // on the cutoff
    constexpr double lfo2Resonance = 0.5;   // of the whole of RES
    constexpr double lfo2Cents = 1200.0;    // on the pitch
    constexpr double lfo2Narrows = 0.45;    // of the cycle, one way: from the slider's width to a needle
    constexpr double lfo2RateOctaves = 2.0; // on the first LFO's speed

    /** Takes the corners off SQUARE, the saws and RANDOM, so that a jump of
        the volume does not click. */
    constexpr double lfo2SmoothingSeconds = 0.002;

    double onePole (double hz, double sampleRate) noexcept
    {
        return 1.0 - std::exp (-2.0 * pi * hz / sampleRate);
    }
}

void Engine::prepare (double sampleRate)
{
    hostRate = sampleRate;
    const int oversampling = Decimator::factorFor (sampleRate);
    voiceRate = sampleRate * oversampling;
    decimator.prepare (oversampling);
    smoothingCoefficient = 1.0 - std::exp (-pieceLength / (smoothingSeconds * hostRate));

    // The loop analysis is worked out on first use; do that here and not on
    // the audio thread.
    (void) vcfLoop();

    for (int i = 0; i < maxVoices; ++i)
        voices[static_cast<size_t> (i)].prepare (i);

    nextChannel = 0;
    noteCounter = 0;
    noiseSource = Random (0xC0FFEEu);

    // White noise of standard deviation 1 through a low-pass with step a
    // comes out with sqrt (a / (2 - a)); the scale brings it back to 1.
    noiseLowStep = onePole (levels::noiseLowPassHz, voiceRate);
    noiseScale = std::sqrt ((2.0 - noiseLowStep) / noiseLowStep);
    noiseLow = 0.0;

    topStep = onePole (output_circuit::topCornerHz, voiceRate);
    top = 0.0;

    keyVelocity.fill (1.0);
    latestVelocity = 1.0;
    assign = patch.assign;
    monoOrder.fill (0);
    monoNote = -1;
    pressure = 0.0;
    modWheel = 0.0;

    keysDown.reset();
    keysKept.reset();
    holdPedal = false;
    holding = false;
    arpeggiating = false;
    arpeggiator = {};
    songClock = {};
    samplesSinceClock = 0;
    songBeat = 0.0;

    control = {};
    control.sampleRate = voiceRate;

    // GATE on the VCA (CPU board, PDF p. 3): TR7 charges C9 (0.22 uF)
    // through R47 (5.6k) while C9 feeds the VCA through R45 (12k), so it
    // charges with the two in parallel. With the key up it empties through
    // R45 alone.
    constexpr double gateCapacitor = 0.22e-6;
    constexpr double gateOpenOhms = 5.6e3 * 12.0e3 / (5.6e3 + 12.0e3);
    constexpr double gateCloseOhms = 12.0e3;
    control.gateOpenCoefficient = 1.0 - std::exp (-1.0 / (gateOpenOhms * gateCapacitor * voiceRate));
    control.gateCloseCoefficient = 1.0 - std::exp (-1.0 / (gateCloseOhms * gateCapacitor * voiceRate));

    // 10 uF into about 15k before the filter, 1 uF into 66k after it.
    control.inputCouplingCoefficient = onePole (1.0, voiceRate);
    control.outputCouplingCoefficient = onePole (2.4, voiceRate);

    // The low-pass of DRIFT's wander, one step per piece. White noise of
    // standard deviation 1 through it comes out with sqrt (a / (2 - a)).
    control.driftCoefficient = 1.0 - std::exp (-pieceLength / (driftSeconds * hostRate));
    control.driftNormal = 1.0 / std::sqrt (control.driftCoefficient / (2.0 - control.driftCoefficient));

    controlPrimed = false;
    attackSlider = decaySlider = releaseSlider = -1.0;
    filterAttackSlider = filterDecaySlider = filterReleaseSlider = -1.0;

    lfo.reset();
    lfoDelay.reset();
    lfoButton = false;
    bend = 0.0;
    pitchRatio = 1.0;
    pwmLfo = 0.5;

    lfo2.reset();
    lfo2Smoothing = 1.0 - std::exp (-pieceLength / (lfo2SmoothingSeconds * hostRate));

    hpf.reset();
    chorus.prepare (sampleRate);
    pending = 0;
}

void Engine::setPatch (const Patch& newPatch) noexcept
{
    patch = newPatch;
}

void Engine::setPerformance (const Performance& newPerformance) noexcept
{
    performance = newPerformance;

    // At once and not with the next piece: keys of this moment count on it.
    followVoices();
}

void Engine::setSongClock (const SongClock& clock) noexcept
{
    songClock = clock;

    if (! (songClock.beatsPerMinute > 0.0))
        songClock.beatsPerMinute = SongClock().beatsPerMinute;

    // What is still waiting to be handed out was rendered before this
    // moment; the next piece starts that many samples into the song's
    // stretch.
    samplesSinceClock = pending;
}

void Engine::setHoldPedal (bool down) noexcept
{
    holdPedal = down;
}

void Engine::setBend (double lever) noexcept
{
    bend = std::clamp (lever, -1.0, 1.0);
}

void Engine::setLfoTrigger (bool held) noexcept
{
    lfoButton = held;
}

void Engine::setPressure (double newPressure) noexcept
{
    pressure = std::clamp (newPressure, 0.0, 1.0);
}

void Engine::setModWheel (double position) noexcept
{
    modWheel = std::clamp (position, 0.0, 1.0);
}

double Engine::envelopeCoefficient (double seconds, double timeConstants) const noexcept
{
    return 1.0 - std::exp (-timeConstants / (seconds * voiceRate));
}

void Engine::readPatch() noexcept
{
    const double drive = driveGain (std::clamp (patch.drive, 0.0, 10.0));
    sawLevel.target = patch.saw ? levels::sawPeak * drive : 0.0;
    pulseLevel.target = patch.pulse ? levels::pulsePeak * drive : 0.0;
    subLevel.target = levels::subPeakAtTen * patch.sub / 10.0 * drive;
    // Fraction of mixer conductance added when each diode is forward
    // biased. Ease D1 in over the first fifth of SUB (estimate), so a
    // vanishing signal cannot switch the other waves abruptly.
    subLoading.target = subLoad * std::clamp (patch.sub / 2.0, 0.0, 1.0);
    pulseLoading.target = patch.pulse ? pulseLoad : 0.0;
    noiseLevel.target = levels::noiseAtTen * patch.noise / 10.0 * drive;
    driveMakeup.target = std::pow (drive, -driveMakeupPower);

    // PWM at 0 is a square, at 10 the pulse is 95 % one way (items 9-1, 9-2).
    pwmDepth.target = panel_laws::pulseNarrowing.straight (patch.pwm);

    cutoffOctaves.target = (panel_laws::filterFrequency (patch.vcfFreq) - vcf_panel::referenceSlider) * vcf_panel::octavesPerUnit;
    envelopeOctaves.target = (patch.vcfPolarity == EnvelopePolarity::normal ? 1.0 : -1.0)
                             * panel_laws::filterEnvelope (patch.vcfEnv) * vcf_panel::envelopeOctaves;
    keyFollow.target = panel_laws::keyFollow (patch.vcfKybd);
    resonance.target = vcf_calibration::resonanceAtTen * panel_laws::resonance.straight (patch.vcfRes) / 10.0;
    sustain.target = patch.sustain / 10.0;

    lfoCents.target = lfoCentsAtTen * panel_laws::lfoDepth (patch.dcoLfo);
    lfoOctaves.target = lfoOctavesAtTen * panel_laws::lfoDepth (patch.vcfLfo);
    bendCents.target = panel_laws::bendCents (patch.bendDco) * bend;
    bendOctaves.target = bendOctavesPerUnit * patch.bendVcf * bend;

    hpfCorner.target = output_circuit::corners[std::clamp (patch.hpf, 0, 3)];
    outputGain.target = outputScale * output_circuit::levelGain (patch.vcaLevel)
                        * (patch.assign == VoiceAssign::unison ? unisonGain : 1.0);

    unisonCents.target = patch.assign == VoiceAssign::unison ? unisonCentsPerUnit * patch.unisonDetune : 0.0;
    velocityToLevel.target = std::clamp (patch.velocityVca / 10.0, 0.0, 1.0);
    velocityToEnvelope.target = std::clamp (patch.velocityVcf / 10.0, 0.0, 1.0);
    pressureOctaves.target = pressureOctavesPerUnit * patch.aftertouchVcf * pressure;
    wheelCents.target = wheelCentsAtFull * modWheel;

    for (int i = 0; i < lfo2TargetCount; ++i)
        lfo2Depth[static_cast<size_t> (i)].target = static_cast<Lfo2Target> (i) == patch.lfo2Target
                                                        ? std::clamp (patch.lfo2Depth / 10.0, 0.0, 1.0) : 0.0;

    control.glideCoefficient = patch.portamento > 0.0
                                   ? 1.0 - std::exp (-glideTimeConstants * pieceLength / (glideSeconds (patch.portamento) * hostRate))
                                   : 1.0;
    filterSustain.target = patch.filterSustain / 10.0;
    drift.target = std::clamp (patch.drift / 10.0, 0.0, 1.0);
    control.filterEnvelope = patch.filterEnvelope;

    chorus.setButtons (patch.chorusI, patch.chorusII);
    chorus.setDepth (std::clamp (patch.chorusDepth / 10.0, 0.0, 1.0));
    chorus.setNoise (std::clamp (patch.chorusNoise / 10.0, 0.0, 1.0));

    control.transpose = patch.range == Range::sixteenFoot ? -12 : (patch.range == Range::fourFoot ? 12 : 0);
    control.gateVca = patch.vcaMode == VcaMode::gate;
    control.pwmMode = patch.pwmMode;

    if (patch.attack != attackSlider)
    {
        attackSlider = patch.attack;
        control.attackCoefficient = envelopeCoefficient (attackSeconds (patch.attack), attackTimeConstants);
    }

    if (patch.decay != decaySlider)
    {
        decaySlider = patch.decay;
        control.decayCoefficient = envelopeCoefficient (decaySeconds (patch.decay), decayTimeConstants);
    }

    if (patch.release != releaseSlider)
    {
        releaseSlider = patch.release;
        control.releaseCoefficient = envelopeCoefficient (releaseSeconds (patch.release), decayTimeConstants);
    }

    // ENV 2 has the same sliders, so the same times.
    if (patch.filterAttack != filterAttackSlider)
    {
        filterAttackSlider = patch.filterAttack;
        control.filterAttackCoefficient = envelopeCoefficient (attackSeconds (patch.filterAttack), attackTimeConstants);
    }

    if (patch.filterDecay != filterDecaySlider)
    {
        filterDecaySlider = patch.filterDecay;
        control.filterDecayCoefficient = envelopeCoefficient (decaySeconds (patch.filterDecay), decayTimeConstants);
    }

    if (patch.filterRelease != filterReleaseSlider)
    {
        filterReleaseSlider = patch.filterRelease;
        control.filterReleaseCoefficient = envelopeCoefficient (releaseSeconds (patch.filterRelease), decayTimeConstants);
    }
}

void Engine::noteOn (int note, double velocity) noexcept
{
    if (note < 0 || note >= Arpeggiator::keyCount)
        return;

    latestVelocity = std::clamp (velocity, 0.0, 1.0);
    keyVelocity[static_cast<size_t> (note)] = latestVelocity;

    // With HOLD on, a key played after all were let go starts a new
    // arpeggio rather than joining the one that is kept. How the instrument
    // does this is not in the notes; it is how a held arpeggio is expected
    // to follow the hands.
    if (holding && arpeggiating && keysDown.none())
    {
        keysKept.reset();

        if (const int sounding = arpeggiator.stop(); sounding >= 0)
            releaseVoice (sounding);
    }

    keysDown.set (static_cast<size_t> (note));
    keysKept.set (static_cast<size_t> (note));

    if (! arpeggiating)
        startVoice (note, latestVelocity);
}

void Engine::noteOff (int note) noexcept
{
    if (note < 0 || note >= Arpeggiator::keyCount)
        return;

    keysDown.reset (static_cast<size_t> (note));

    if (holding)
        return;

    keysKept.reset (static_cast<size_t> (note));

    if (! arpeggiating)
        releaseVoice (note);
}

void Engine::followPerformance() noexcept
{
    // Where the song is at this piece. While it stands still the beat runs
    // on at the song's tempo, so that the arpeggio can be tried without
    // starting the song.
    const double beatsPerSample = songClock.beatsPerMinute / (60.0 * hostRate);

    if (songClock.running)
        songBeat = songClock.beats + samplesSinceClock * beatsPerSample;
    else
        songBeat += pieceLength * beatsPerSample;

    samplesSinceClock += pieceLength;

    followAssign();

    const bool hold = performance.hold || holdPedal;

    if (holding && ! hold)
    {
        // Let go of what only HOLD was keeping.
        for (int note = 0; note < Arpeggiator::keyCount; ++note)
        {
            const auto key = static_cast<size_t> (note);

            if (keysKept[key] && ! keysDown[key])
            {
                keysKept.reset (key);

                if (! arpeggiating)
                    releaseVoice (note);
            }
        }
    }

    holding = hold;

    if (performance.arpeggio != arpeggiating)
    {
        arpeggiating = performance.arpeggio;

        // Switched on, the chord makes way for the arpeggio; switched off,
        // the keys that count sound together again.
        if (const int sounding = arpeggiator.stop(); sounding >= 0)
            releaseVoice (sounding);

        for (int note = 0; note < Arpeggiator::keyCount; ++note)
        {
            if (keysKept[static_cast<size_t> (note)])
            {
                if (arpeggiating)
                    releaseVoice (note);
                else
                    startVoice (note, keyVelocity[static_cast<size_t> (note)]);
            }
        }
    }

    if (arpeggiating)
    {
        const double gate = Arpeggiator::gateLength (performance.arpGate);
        const auto step = performance.arpClock == ArpClock::internal
                              ? arpeggiator.advance (pieceLength / hostRate, Arpeggiator::rateHz (performance.arpRate),
                                                     gate, keysKept, performance.arpMode, performance.arpRange)
                              : arpeggiator.follow (songBeat, Arpeggiator::stepBeats (performance.arpClock),
                                                    gate, keysKept, performance.arpMode, performance.arpRange);

        if (step.stop >= 0)
            releaseVoice (step.stop);

        // An arpeggio's notes are not all keys that were struck: they play
        // as hard as the last key was.
        if (step.start >= 0)
            startVoice (step.start, latestVelocity);
    }
}

void Engine::followVoices() noexcept
{
    const int wanted = std::clamp (performance.voices, voiceCount, maxVoices);

    // With fewer than before, the channels that are left out let go.
    for (int channel = wanted; channel < voicesInUse; ++channel)
        if (auto& voice = voices[static_cast<size_t> (channel)]; voice.held())
            voice.noteOff();

    voicesInUse = wanted;
    nextChannel %= voicesInUse;
}

void Engine::followAssign() noexcept
{
    if (patch.assign == assign)
        return;

    // What sounds stops, and the keys that count start again in the new way.
    assign = patch.assign;

    if (const int sounding = arpeggiator.stop(); sounding >= 0)
        releaseVoice (sounding);

    for (auto& voice : voices)
        if (voice.held())
            voice.noteOff();

    monoOrder.fill (0);
    monoNote = -1;

    if (! arpeggiating)
        for (int note = 0; note < Arpeggiator::keyCount; ++note)
            if (keysKept[static_cast<size_t> (note)])
                startVoice (note, keyVelocity[static_cast<size_t> (note)]);
}

void Engine::startVoice (int note, double velocity) noexcept
{
    ++noteCounter;
    keyVelocity[static_cast<size_t> (note)] = velocity;

    // The LFO delay starts over when a key goes down with none held: it
    // hangs on the line that says "any key is down" (TOTAL GATE).
    if (std::none_of (voices.begin(), voices.end(), [] (const Voice& voice) { return voice.held(); }))
        lfoDelay.keyDown();

    if (assign == VoiceAssign::poly)
        startPolyVoice (note);
    else
        startMonoNote (note);
}

void Engine::releaseVoice (int note) noexcept
{
    if (assign != VoiceAssign::poly)
    {
        releaseMonoNote (note);
        return;
    }

    for (auto& voice : voices)
        if (voice.held() && voice.note() == note)
            voice.noteOff();
}

void Engine::startPolyVoice (int note) noexcept
{
    const double velocity = keyVelocity[static_cast<size_t> (note)];

    // A key that is already down keeps its channel.
    for (auto& voice : voices)
    {
        if (voice.held() && voice.note() == note)
        {
            voice.noteOn (note, noteCounter, velocity);
            return;
        }
    }

    // Channels are handed out in turn (Service Notes p. 14, "Key assignment").
    for (int offset = 0; offset < voicesInUse; ++offset)
    {
        const int channel = (nextChannel + offset) % voicesInUse;
        auto& voice = voices[static_cast<size_t> (channel)];

        if (! voice.held())
        {
            voice.noteOn (note, noteCounter, velocity);
            nextChannel = (channel + 1) % voicesInUse;
            return;
        }
    }

    // All are down: the next key takes the one played first.
    auto oldest = std::min_element (voices.begin(), voices.begin() + voicesInUse,
                                    [] (const Voice& a, const Voice& b) { return a.order() < b.order(); });
    oldest->noteOn (note, noteCounter, velocity);
}

void Engine::startMonoNote (int note) noexcept
{
    // With LEGATO a key played while another sounds only moves the pitch.
    const bool another = monoNote >= 0 && monoNote != note;
    monoOrder[static_cast<size_t> (note)] = noteCounter;
    playMono (note, ! (patch.legato && another));
}

void Engine::releaseMonoNote (int note) noexcept
{
    if (note < 0 || note >= Arpeggiator::keyCount || monoOrder[static_cast<size_t> (note)] == 0)
        return;

    monoOrder[static_cast<size_t> (note)] = 0;

    if (note != monoNote)
        return;

    // Back to the latest key that is still on.
    const auto latest = std::max_element (monoOrder.begin(), monoOrder.end());

    if (*latest > 0)
    {
        playMono (static_cast<int> (latest - monoOrder.begin()), ! patch.legato);
        return;
    }

    for (auto& voice : voices)
        if (voice.held())
            voice.noteOff();

    monoNote = -1;
}

void Engine::playMono (int note, bool restartEnvelope) noexcept
{
    const int channels = assign == VoiceAssign::unison ? voiceCount : 1;
    const double velocity = keyVelocity[static_cast<size_t> (note)];

    for (int channel = 0; channel < channels; ++channel)
    {
        auto& voice = voices[static_cast<size_t> (channel)];

        if (restartEnvelope || ! voice.held())
            voice.noteOn (note, noteCounter, velocity);
        else
            voice.changeNote (note);
    }

    monoNote = note;
}

void Engine::allNotesOff() noexcept
{
    keysDown.reset();
    keysKept.reset();
    arpeggiator.reset();
    monoOrder.fill (0);
    monoNote = -1;

    for (auto& voice : voices)
        if (voice.held())
            voice.noteOff();
}

void Engine::allSoundOff() noexcept
{
    keysDown.reset();
    keysKept.reset();
    arpeggiator.reset();
    monoOrder.fill (0);
    monoNote = -1;

    for (auto& voice : voices)
        voice.silence();

    top = 0.0;
    decimator.reset();
    hpf.reset();
    chorus.silence();

    // What is left of the piece that is being handed out.
    for (int i = pieceLength - pending; i < pieceLength; ++i)
        pieceLeft[static_cast<size_t> (i)] = pieceRight[static_cast<size_t> (i)] = 0.0f;
}

double Engine::tailSeconds (double releaseSlider) noexcept
{
    // At ENV the VCA shuts when the envelope passes levels::vcaOpens; at
    // GATE it shuts sooner. The slowest channel is 3 % slower, and up to 12 %
    // more with DRIFT; the filters behind the voices add a few milliseconds.
    const double timeConstants = -std::log (levels::vcaOpens) / decayTimeConstants;
    return 1.03 * 1.12 * timeConstants * releaseSeconds (releaseSlider) + 0.05;
}

int Engine::channelOf (int note) const noexcept
{
    for (int i = 0; i < maxVoices; ++i)
        if (voices[static_cast<size_t> (i)].held() && voices[static_cast<size_t> (i)].note() == note)
            return i;

    return -1;
}

int Engine::heldChannels() const noexcept
{
    return static_cast<int> (std::count_if (voices.begin(), voices.end(), [] (const Voice& voice) { return voice.held(); }));
}

void Engine::process (float* left, float* right, int numSamples) noexcept
{
    int done = 0;

    while (done < numSamples)
    {
        if (pending == 0)
        {
            renderPiece();
            pending = pieceLength;
        }

        const int take = std::min (pending, numSamples - done);
        const int from = pieceLength - pending;

        for (int i = 0; i < take; ++i)
        {
            left[done + i] = pieceLeft[static_cast<size_t> (from + i)];
            right[done + i] = pieceRight[static_cast<size_t> (from + i)];
        }

        pending -= take;
        done += take;
    }
}

void Engine::renderPiece() noexcept
{
    followPerformance();
    readPatch();

    const std::array<Smoothed*, 26> smoothed { &sawLevel, &pulseLevel, &subLevel, &noiseLevel, &pwmDepth,
                                                &subLoading, &pulseLoading,
                                                &cutoffOctaves, &envelopeOctaves, &keyFollow, &resonance,
                                                &sustain, &lfoCents, &lfoOctaves, &bendCents, &bendOctaves,
                                                &hpfCorner, &outputGain, &unisonCents, &velocityToLevel,
                                                &velocityToEnvelope, &pressureOctaves, &wheelCents,
                                                &filterSustain, &drift, &driveMakeup };

    for (auto* value : smoothed)
    {
        if (controlPrimed)
            value->step (smoothingCoefficient);
        else
            value->jump();
    }

    for (auto& depth : lfo2Depth)
    {
        if (controlPrimed)
            depth.step (smoothingCoefficient);
        else
            depth.jump();
    }

    const double seconds = pieceLength / hostRate;

    if (const double length = Lfo2::cycleBeats (patch.lfo2Clock); length > 0.0)
        lfo2.follow (songBeat, length);
    else
        lfo2.advance (seconds, Lfo2::rateHz (patch.lfo2Rate));

    lfo2Value += (controlPrimed ? lfo2Smoothing : 1.0) * (lfo2.value (patch.lfo2Wave) - lfo2Value);

    const auto depthOn = [this] (Lfo2Target target) noexcept { return lfo2Depth[static_cast<size_t> (target)].value; };
    const double pitchDepth = depthOn (Lfo2Target::pitch);

    const LfoWave wave = lfo.advance (seconds, Lfo::rateHz (patch.lfoRate)
                                                   * std::exp2 (lfo2RateOctaves * depthOn (Lfo2Target::lfoRate) * lfo2Value));
    const double open = lfoDelay.advance (seconds, patch.lfoDelay, patch.lfoTrigger == LfoTrigger::manual, lfoButton);
    const double modulation = wave.rounded * open;

    // The wheel's vibrato is the hand's: it takes the LFO from before its
    // delay, so it does not wait for DELAY TIME or LFO TRIG.
    const double newPitchRatio = std::exp2 ((lfoCents.value * modulation + bendCents.value
                                             + wheelCents.value * wave.rounded
                                             + lfo2Cents * pitchDepth * pitchDepth * lfo2Value) / 1200.0);

    // The PWM switch takes the triangle from before the delay VCA, lifted to
    // one polarity (R109, R110, R113 on panel board A; the schematic draws a
    // triangle from 0 to 6 V there). So PWM by the LFO does not wait for the
    // delay or for LFO TRIG, and sweeps between a square and the slider's
    // width.
    const double newPwmLfo = 0.5 + 0.5 * wave.triangle;

    // LFO 2 on the pulse and the volume works one way, down from where the
    // panel has them.
    const double down = 0.5 - 0.5 * lfo2Value;
    const double newNarrowing = lfo2Narrows * depthOn (Lfo2Target::pulseWidth) * down;
    const double newGain = 1.0 - depthOn (Lfo2Target::volume) * down;
    const double newPan = depthOn (Lfo2Target::pan) * lfo2Value;

    if (! controlPrimed)
    {
        pitchRatio = newPitchRatio;
        pwmLfo = newPwmLfo;
        lfo2Narrowing = newNarrowing;
        lfo2Gain = newGain;
        lfo2Pan = newPan;
        controlPrimed = true;
    }

    control.pitchRatioStart = pitchRatio;
    control.pitchRatioEnd = pitchRatio = newPitchRatio;
    control.pwmLfoStart = pwmLfo;
    control.pwmLfoEnd = pwmLfo = newPwmLfo;
    control.pwmDepth = pwmDepth.value;
    control.narrowingStart = lfo2Narrowing;
    control.narrowingEnd = lfo2Narrowing = newNarrowing;
    control.modulationOctaves = lfoOctaves.value * modulation + bendOctaves.value + pressureOctaves.value
                                + lfo2Octaves * depthOn (Lfo2Target::cutoff) * lfo2Value;
    control.unisonCents = unisonCents.value;
    control.velocityToLevel = velocityToLevel.value;
    control.velocityToEnvelope = velocityToEnvelope.value;

    control.sawLevel = sawLevel.value;
    control.pulseLevel = pulseLevel.value;
    control.subLevel = subLevel.value;
    control.noiseLevel = noiseLevel.value;
    control.subLoad = subLoading.value;
    control.pulseLoad = pulseLoading.value;
    control.cutoffOctaves = cutoffOctaves.value;
    control.envelopeOctaves = envelopeOctaves.value;
    control.keyFollow = keyFollow.value;
    control.resonance = std::clamp (resonance.value
                                        + lfo2Resonance * vcf_calibration::resonanceAtTen * depthOn (Lfo2Target::resonance) * lfo2Value,
                                    0.0, vcf_calibration::resonanceAtTen);
    control.sustain = sustain.value;
    control.filterSustain = filterSustain.value;
    control.drift = drift.value;
    control.driveMakeup = driveMakeup.value;
    control.keepFiltersRunning = control.resonance > 0.85 * vcfLoop().criticalResonance;

    const int oversampling = decimator.oversampling();
    const int count = pieceLength * oversampling;

    for (int i = 0; i < count; ++i)
    {
        mix[static_cast<size_t> (i)] = 0.0;

        // The noise source with its colour: see levels::noiseLowPassHz.
        noiseLow += noiseLowStep * (noiseSource.gaussian() - noiseLow);
        noise[static_cast<size_t> (i)] = noiseScale * noiseLow;
    }

    for (int channel = 0; channel < maxVoices; ++channel)
    {
        auto& voice = voices[static_cast<size_t> (channel)];

        // A channel out of use rings out and then rests.
        if (channel < voicesInUse || voice.sounding())
            voice.render (mix.data(), noise.data(), count, control);
        else
            voice.rest();
    }

    // The top of the instrument (output_circuit::topCornerHz), here and not
    // behind the decimator so that it is the same curve at every host rate.
    for (int i = 0; i < count; ++i)
    {
        top += topStep * (mix[static_cast<size_t> (i)] - top);

        if (std::abs (top) < 1.0e-12)
            top = 0.0;

        mix[static_cast<size_t> (i)] = top;
    }

    const double hpfCoefficient = Hpf::coefficient (hpfCorner.value, hostRate);

    const double gainStep = (newGain - lfo2Gain) / pieceLength;
    const double panStep = (newPan - lfo2Pan) / pieceLength;

    for (int i = 0; i < pieceLength; ++i)
    {
        lfo2Gain += gainStep;
        lfo2Pan += panStep;

        const double summed = decimator.process (mix.data() + i * oversampling);
        const double levelled = lfo2Gain * outputGain.value * hpf.process (summed, hpfCoefficient);

        double left = 0.0, right = 0.0;
        chorus.process (levelled, left, right);

        // Behind the chorus, at the same power everywhere: 3 dB up on the
        // side it is on, silent on the other.
        pieceLeft[static_cast<size_t> (i)] = static_cast<float> (left * std::sqrt (std::max (0.0, 1.0 - lfo2Pan)));
        pieceRight[static_cast<size_t> (i)] = static_cast<float> (right * std::sqrt (std::max (0.0, 1.0 + lfo2Pan)));
    }

    lfo2Gain = newGain;
    lfo2Pan = newPan;
}

} // namespace junomos
