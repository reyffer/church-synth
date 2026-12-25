#include "SynthCore.h"

#include <cstring>

namespace cs
{
void SynthCore::setSampleRate (float sr) noexcept
{
    sampleRate = sr;
    limRelease = 1.0f - std::exp (-1.0f / (0.15f * sr)); // 150 ms limiter release
    dcCoeff = 1.0f - std::exp (-6.2831853f * 8.0f / sr);
    idleAfter = (int) (0.25f * sr);                        // a quarter second of silence
    seq.setSampleRate (sr);
    for (auto& v : voices)
        v.setSampleRate (sr);
    reset();
}

void SynthCore::reset() noexcept
{
    for (auto& v : voices)
        v.kill();
    for (auto& row : vmNoteStep)
        for (auto& x : row)
            x = -1;
    for (int k = 0; k < kNumLfos; ++k)
        gLfo[k].reset (params.lfo[(size_t) k], gRng);
    for (auto& f : gFunc)
        f.reset();
    for (auto& r : gRand)
        r.reset (gRng);
    dcL = dcR = 0.0f;
    numHeld = 0;
    sustainPedal = false;
    bend = 0.0f;
    organPerc[0] = organPerc[1] = 0.0f;
    organPercTrigger = false;
    seq.reset();
    for (auto& k : keyDown)
        k = false;
}

void SynthCore::computeUsedSources() noexcept
{
    bool* used = global.used;
    for (int s = 0; s < NumModSources; ++s)
        used[s] = false;
    auto mark = [used] (int s) { if (s >= 0 && s < NumModSources) used[s] = true; };

    for (int r = 0; r < routing.count; ++r)
        if (routing.slotOf[r] >= 0)
        {
            mark (routing.routes[r].source);
            if (std::abs (routing.routes[r].amount) > 0.0f)
                mark (routing.routes[r].sidechain);
        }
    if (params.ampVelocity > 0.0f)
        mark (params.ampModSource);

    // Follow dependencies until nothing new is marked.
    for (int pass = 0; pass < 6; ++pass)
    {
        bool changed = false;
        auto markDep = [&] (int s) {
            if (s >= 0 && s < NumModSources && ! used[s]) { used[s] = true; changed = true; }
        };
        auto retrigDep = [&] (int retrig) {
            if (retrig >= RetrigLfo1 && retrig <= RetrigLfo3) markDep (SrcLfo1 + retrig - RetrigLfo1);
        };
        for (int k = 0; k < kNumCombs; ++k)
            if (used[SrcComb1 + k])
            {
                markDep (params.comb[(size_t) k].source);
                markDep (params.comb[(size_t) k].mod);
            }
        for (int k = 0; k < kNumRandoms; ++k)
            if (used[SrcRand1 + k])
            {
                if (params.random[(size_t) k].type == RandSampleHold) markDep (params.random[(size_t) k].shSource);
                retrigDep (params.random[(size_t) k].retrig);
            }
        for (int k = 0; k < kNumLfos; ++k)
            if (used[SrcLfo1 + k]) retrigDep (params.lfo[(size_t) k].retrig);
        for (int k = 0; k < kNumFuncs; ++k)
            if (used[SrcFunc1 + k]) retrigDep (params.func[(size_t) k].retrig);
        if (used[SrcEnv2] && params.env2Retrig >= EnvRetrigLfo1) markDep (SrcLfo1 + params.env2Retrig - EnvRetrigLfo1);
        if (used[SrcEnv3] && params.env3Retrig >= EnvRetrigLfo1) markDep (SrcLfo1 + params.env3Retrig - EnvRetrigLfo1);
        if (! changed)
            break;
    }
}

void SynthCore::tickGlobalSources (int n, double blockPpq) noexcept
{
    bool anyGate = false;
    for (const auto& v : voices)
        anyGate = anyGate || v.isGateOn();

    global.transport = transport;
    global.transport.ppq = blockPpq;

    auto triggered = [this] (int retrig) {
        return (retrig == RetrigMonoKbd && monoTrigger) || (retrig == RetrigLegatoKbd && legatoTrigger);
    };

    for (int k = 0; k < kNumLfos; ++k)
    {
        const auto& lp = params.lfo[(size_t) k];
        global.lfoIsGlobal[k] = retrigIsGlobal (lp.retrig);
        if (! global.lfoIsGlobal[k] || ! global.used[SrcLfo1 + k])
            continue;
        if (triggered (lp.retrig))
            gLfo[k].reset (lp, gRng);
        // Free-running + synced + host playing: lock the phase to the song position.
        float phaseOverride = -1.0f;
        if (lp.retrig == RetrigFreeRun && lp.rate.sync && transport.playing)
        {
            const double beats = kSyncDivs[std::clamp (lp.rate.div, 0, kNumSyncDivs - 1)].beats;
            const double ph = blockPpq / beats + (double) lp.phase;
            phaseOverride = (float) (ph - std::floor (ph));
        }
        gLfo[k].tick (lp, rateToHz (lp.rate, transport), n, sampleRate, gRng, phaseOverride);
        global.lfo[k] = gLfo[k].value;
        global.lfoWrap[k] = gLfo[k].wrapped || triggered (lp.retrig);
    }
    for (int k = 0; k < kNumFuncs; ++k)
    {
        const auto& fp = params.func[(size_t) k];
        global.funcIsGlobal[k] = retrigIsGlobal (fp.retrig);
        if (! global.funcIsGlobal[k] || ! global.used[SrcFunc1 + k])
            continue;
        if (triggered (fp.retrig))
            gFunc[k].reset();
        gFunc[k].tick (fp, rateToHz (fp.rate, transport), anyGate, n, sampleRate);
        global.func[k] = gFunc[k].value;
    }
    float globalSrc[NumModSources] {};
    globalSrc[SrcModWheel] = modWheel;
    globalSrc[SrcAftertouch] = channelPressure;
    globalSrc[SrcExpression] = expression;
    for (int k = 0; k < kNumLfos; ++k) globalSrc[SrcLfo1 + k] = global.lfo[k];
    for (int k = 0; k < kNumFuncs; ++k) globalSrc[SrcFunc1 + k] = global.func[k];
    for (int k = 0; k < 4; ++k) globalSrc[SrcMacro1 + k] = params.macro[(size_t) k];
    for (int k = 0; k < kNumRandoms; ++k)
    {
        const auto& rp = params.random[(size_t) k];
        global.randIsGlobal[k] = retrigIsGlobal (rp.retrig);
        if (! global.randIsGlobal[k] || rp.type == RandVoiceMod || ! global.used[SrcRand1 + k])
            continue;
        if (triggered (rp.retrig))
            gRand[k].reset (gRng);
        gRand[k].tick (rp, rateToHz (rp.rate, transport), n, sampleRate, gRng, globalSrc, 0);
        global.rnd[k] = gRand[k].value;
    }
    monoTrigger = legatoTrigger = false;
}

// Organ engine: the tonewheel clock, and the shared percussion decay per engine slot
// (one per instance, like the original's single percussion circuit).
void SynthCore::tickOrgan (int n) noexcept
{
    global.organClock = organClock;
    organClock += (double) n / (double) sampleRate;
    for (int e = 0; e < kNumEngines; ++e)
    {
        const auto& ep = params.engine[(size_t) e];
        if (organPercTrigger)
            organPerc[e] = 1.0f;
        global.organPerc[e][0] = organPerc[e];
        if (organPerc[e] > 0.0f)
        {
            const float tau = ep.org.percSlow ? 0.42f : 0.13f; // seconds
            organPerc[e] *= std::exp (-(float) n / (tau * sampleRate));
            if (organPerc[e] < 1.0e-5f)
                organPerc[e] = 0.0f;
        }
        global.organPerc[e][1] = organPerc[e];
    }
    organPercTrigger = false;
}

int SynthCore::activeVoiceCount() const noexcept
{
    int c = 0;
    for (const auto& v : voices)
        c += v.isActive() ? 1 : 0;
    return c;
}

float SynthCore::glideFrom (bool otherKeysHeld) const noexcept
{
    if (params.glide <= 0.0f || (params.glideLegato && ! otherKeysHeld))
        return -1.0f; // no glide
    return lastPitch;
}

void SynthCore::pushHeld (int note, float vel) noexcept
{
    removeHeld (note);
    if (numHeld < 128)
    {
        heldNotes[numHeld] = note;
        heldVel[numHeld] = vel;
        ++numHeld;
    }
}

void SynthCore::removeHeld (int note) noexcept
{
    for (int i = 0; i < numHeld; ++i)
        if (heldNotes[i] == note)
        {
            for (int j = i; j < numHeld - 1; ++j)
            {
                heldNotes[j] = heldNotes[j + 1];
                heldVel[j] = heldVel[j + 1];
            }
            --numHeld;
            return;
        }
}

void SynthCore::setPolyPressure (int note, float v) noexcept
{
    for (auto& voice : voices)
        if (voice.isActive() && voice.getNote() == note)
            voice.polyPressure = v;
}

float SynthCore::debugSourceValue (int source) const noexcept
{
    return voices[lastStarted].sourceValue (source);
}

void SynthCore::assignVoiceModSteps (Voice& v, int note) noexcept
{
    int steps[kNumRandoms];
    for (int k = 0; k < kNumRandoms; ++k)
    {
        const auto& rp = params.random[(size_t) k];
        const int count = std::clamp (rp.vmVoices, 1, 8);
        switch (rp.vmMode)
        {
            case VmReassign:
                if (vmNoteStep[k][note] < 0)
                    vmNoteStep[k][note] = vmCounter[k]++ % count;
                steps[k] = vmNoteStep[k][note] % count;
                break;
            case VmRandom:
                steps[k] = (int) (gRng.uni() * (float) count) % count;
                break;
            case VmCycle:
            default:
                steps[k] = vmCounter[k]++ % count;
                break;
        }
    }
    v.setVoiceModSteps (steps);
}

void SynthCore::noteOn (int note, float velocity) noexcept
{
    note = std::clamp (note, 0, 127);
    velocity = std::clamp (velocity, 0.0f, 1.0f);
    keyDown[note] = true;
    keyVel[note] = velocity;
    if (params.seq.on)
    {
        seq.keyDown (note, velocity, params.hold, sustainPedal);
        return;
    }
    playNoteOn (note, velocity, false);
}

void SynthCore::noteOff (int note) noexcept
{
    note = std::clamp (note, 0, 127);
    keyDown[note] = false;
    if (params.seq.on)
    {
        seq.keyUp (note, params.hold, sustainPedal);
        return;
    }
    playNoteOff (note, false);
}

void SynthCore::playNoteOn (int note, float velocity, bool fromSeq) noexcept
{
    ++stamp;
    monoTrigger = true;
    if (numHeld == 0)
    {
        legatoTrigger = true;
        organPercTrigger = true; // organ percussion restarts only after every key is up
    }
    if (isMono())
        monoNoteOn (note, velocity);
    else
        polyNoteOn (note, velocity);
    lastPitch = (float) note;
    // Chord arp: voices the arp starts play single notes (it spreads the chord itself).
    for (auto& v : voices)
        if (v.getAge() == stamp)
            v.singleUnison = fromSeq && chordArp;
}

void SynthCore::playNoteOff (int note, bool ignoreSustain) noexcept
{
    const bool sustain = sustainActive() && ! ignoreSustain;
    if (isMono())
    {
        removeHeld (note);
        auto& v = voices[0];
        if (! v.isActive() || ! v.isGateOn())
            return;
        if (numHeld > 0)
        {
            monoNoteOffFallback();
            return;
        }
        if (sustain)
            v.sustained = true;
        else
            v.release();
        return;
    }
    removeHeld (note);
    for (auto& v : voices)
        if (v.isActive() && v.isGateOn() && v.getNote() == note)
        {
            if (sustain)
                v.sustained = true;
            else
                v.release();
        }
}

void SynthCore::SeqSink::seqNoteOn (int note, float velocity, int slideFrom, float slideSeconds) noexcept
{
    if (slideFrom >= 0)
        for (auto& v : core.voices)
            if (v.isActive() && v.isGateOn() && ! v.isStealing() && v.getNote() == slideFrom)
            {
                // Slide: the sounding voice glides to the new note without retriggering.
                ++core.stamp;
                core.removeHeld (slideFrom);
                core.pushHeld (note, velocity);
                v.retarget (core.params, note, velocity, false, true, core.stamp, slideSeconds);
                v.singleUnison = core.chordArp;
                core.lastPitch = (float) note;
                return;
            }
    core.playNoteOn (note, velocity, true);
}

void SynthCore::SeqSink::seqNoteOff (int note) noexcept
{
    core.playNoteOff (note, true);
}

// Seq/Arp switched on or off, Hold released, chord arp: keep everything consistent.
void SynthCore::updateSeqState() noexcept
{
    const bool on = params.seq.on;
    if (on != seqWasOn)
    {
        if (on)
        {
            // Keys already down now drive the sequencer instead of the voices.
            for (auto& v : voices)
                if (v.isActive() && v.isGateOn())
                    v.release();
            numHeld = 0;
            for (int n = 0; n < 128; ++n)
                if (keyDown[n])
                    seq.keyDown (n, keyVel[n], params.hold, sustainPedal);
        }
        else
        {
            seq.stop (seqSink);
            seq.reset();
            for (int n = 0; n < 128; ++n)
                if (keyDown[n])
                    playNoteOn (n, keyVel[n], false);
        }
        seqWasOn = on;
    }
    if (on && holdWas && ! params.hold)
        seq.pedalChanged (false, sustainPedal);
    holdWas = params.hold;

    // Chord arp: an engine in Unison Chord mode gives the arp its chord.
    chordArp = false;
    if (on && params.seq.mode == SeqModeArp)
        for (const auto& e : params.engine)
            if (e.on && e.type < EngineOrgan && e.unisonOn && e.unisonMode == UnisonChord)
            {
                int iv[kMaxUnison];
                const int count = unison::chordIntervals (e, iv);
                seq.setChord (iv, count);
                chordArp = true;
                break;
            }
    if (! chordArp)
        seq.setChord (nullptr, 0);
}

void SynthCore::setSustain (bool down) noexcept
{
    sustainPedal = down;
    if (params.seq.on)
    {
        seq.pedalChanged (params.hold, down); // the pedal latches the sequencer's keys
        return;
    }
    if (sustainActive())
        return;
    for (auto& v : voices)
        if (v.sustained)
            v.release();
    if (isMono() && numHeld == 0 && voices[0].isGateOn())
        voices[0].release();
}

void SynthCore::allNotesOff() noexcept
{
    seq.reset();
    for (auto& k : keyDown)
        k = false;
    numHeld = 0;
    for (auto& v : voices)
        if (v.isActive())
            v.release();
}

// ---------------------------------------------------------------------------
void SynthCore::polyNoteOn (int note, float vel) noexcept
{
    pushHeld (note, vel);
    const int limit = std::clamp (params.maxVoices, 1, kMaxVoices);
    const bool others = numHeld > 1;
    const float from = glideFrom (others);
    const float startPitch = from < 0.0f ? (float) note : from;

    // Reassign mode: reuse the voice that last played this note.
    if (params.voicing == VoicingPolyReassign)
    {
        for (int i = 0; i < limit; ++i)
        {
            auto& v = voices[i];
            if (v.getNote() == note && v.isActive() && ! v.isStealing())
            {
                v.retarget (params, note, vel, true, from >= 0.0f, stamp);
                return;
            }
        }
    }

    // A free voice (round-robin from the last one used in Rotate mode).
    for (int k = 0; k < limit; ++k)
    {
        const int i = (params.voicing == VoicingPolyRotate) ? (rotateIndex + 1 + k) % limit : k;
        if (! voices[i].isActive())
        {
            assignVoiceModSteps (voices[i], note);
            voices[i].start (params, note, vel, startPitch, stamp, nextSeed());
            lastStarted = i;
            rotateIndex = i;
            return;
        }
    }

    // Steal: prefer the oldest released voice, otherwise the oldest held one.
    const int s = findVoiceToSteal (limit);
    assignVoiceModSteps (voices[s], note);
    voices[s].steal (note, vel, startPitch, stamp, nextSeed());
    lastStarted = s;
    rotateIndex = s;
}

int SynthCore::findVoiceToSteal (int limit) const noexcept
{
    int best = 0;
    bool bestReleased = false;
    uint64_t bestAge = ~0ull;
    for (int i = 0; i < limit; ++i)
    {
        const auto& v = voices[i];
        const bool rel = v.isReleasing() || v.sustained;
        if ((rel && ! bestReleased) || (rel == bestReleased && v.getAge() < bestAge))
        {
            best = i;
            bestReleased = rel;
            bestAge = v.getAge();
        }
    }
    return best;
}

// ---------------------------------------------------------------------------
void SynthCore::monoNoteOn (int note, float vel) noexcept
{
    const bool wasHeld = numHeld > 0;
    pushHeld (note, vel);
    auto& v = voices[0];
    const float from = glideFrom (wasHeld);

    lastStarted = 0;
    if (! v.isActive())
    {
        assignVoiceModSteps (v, note);
        v.start (params, note, vel, from < 0.0f ? (float) note : from, stamp, nextSeed());
        return;
    }
    const bool legato = params.voicing == VoicingMonoLegato && wasHeld && v.isGateOn();
    v.retarget (params, note, vel, ! legato, from >= 0.0f, stamp);
}

// Mono: a key was released while others are held -> fall back to the most
// recent one still held (legato, no retrigger).
void SynthCore::monoNoteOffFallback() noexcept
{
    auto& v = voices[0];
    const int prev = heldNotes[numHeld - 1];
    if (prev != v.getNote())
    {
        const float from = glideFrom (true);
        v.retarget (params, prev, heldVel[numHeld - 1], false, from >= 0.0f, stamp);
        lastPitch = (float) prev;
    }
}

// ---------------------------------------------------------------------------
void SynthCore::render (float* outL, float* outR, int n) noexcept
{
    if (! transport.hostTempo)
        transport.bpm = std::clamp ((double) params.seq.bpm, 20.0, 400.0); // standalone: our own tempo
    gParams = &modulatedGlobalParams();
    updateSeqState();

    // (An arp / sequence with no key held has nothing to do either; it finds its place
    // again from the song position, or starts at step 1, when a key goes down.)
    if (! seq.busy() && (! params.seq.on || seq.numKeys() == 0))
    {
        // Idle: no voice sounding and the output (FX tails included) has been below
        // -80 dBFS for a while (longer with echoes on) -> skip the voices and FX entirely. A note-on wakes it.
        if (silentSamples >= idleAfter && ! anyVoiceActive())
        {
            std::memset (outL, 0, sizeof (float) * (size_t) n);
            if (outR != nullptr)
                std::memset (outR, 0, sizeof (float) * (size_t) n);
            if (uiActive.load (std::memory_order_relaxed)) // keep the editor's LFO traces moving
                for (int pos = 0; pos < n; pos += kBlock)
                    tickGlobalSources (std::min (kBlock, n - pos), transport.ppq + transport.bpm / 60.0 / (double) sampleRate * pos);
            transport.ppq += transport.bpm / 60.0 / (double) sampleRate * n;
            organClock += (double) n / (double) sampleRate;
            uiVoices.store (0, std::memory_order_relaxed);
            renderEpoch.fetch_add (1, std::memory_order_acq_rel); // the rack isn't touched: retired effects can go
            ++idleBlocks;
            return;
        }
        // Process in chunks that fit the bus buffers.
        for (int off = 0; off < n; off += kMaxChunk)
            renderChunk (outL + off, outR + off, std::min (kMaxChunk, n - off));
        trackSilence (outL, outR, n);
        return;
    }
    silentSamples = 0;
    // Sequencer: render up to each of its events, then play them.
    for (int off = 0; off < n;)
    {
        const int len = seq.run (std::min (kMaxChunk, n - off), gParams->seq, transport, seqSink);
        renderChunk (outL + off, outR + off, len);
        off += len;
    }
}

bool SynthCore::anyVoiceActive() const noexcept
{
    for (const auto& v : voices)
        if (v.isActive())
            return true;
    return false;
}

// Below this the tail is inaudible under anything (-80 dBFS after the master volume).
static constexpr float kSilence = 1.0e-4f;

void SynthCore::trackSilence (const float* outL, const float* outR, int n) noexcept
{
    float pk = 0.0f;
    for (int i = 0; i < n; ++i)
        pk = std::max (pk, std::abs (outL[i]));
    if (outR != nullptr)
        for (int i = 0; i < n; ++i)
            pk = std::max (pk, std::abs (outR[i]));
    if (pk < kSilence && ! anyVoiceActive())
    {
        if (silentSamples == 0)
        {
            // An echo can be silent between two repeats: wait at least that long.
            fx::FxContext ctx;
            ctx.bpm = transport.bpm;
            idleAfter = (int) ((0.25f + fxRack.longestGap (gParams->fx, ctx)) * sampleRate);
        }
        silentSamples = std::min (silentSamples + n, 1 << 30);
    }
    else
        silentSamples = 0;
}

void SynthCore::renderChunk (float* outL, float* outR, int n) noexcept
{
    for (auto& b : bus)
        for (auto& ch : b)
            std::memset (ch, 0, sizeof (float) * (size_t) n);

    // Voices above the current polyphony limit are released.
    const int limit = isMono() ? 1 : std::clamp (params.maxVoices, 1, kMaxVoices);
    for (int i = limit; i < kMaxVoices; ++i)
        if (voices[i].isGateOn())
            voices[i].release();

    const float bendSemis = bend >= 0.0f ? bend * params.bendUp : bend * params.bendDown;
    constexpr float kVoiceGain = 0.25f; // headroom for chords

    computeUsedSources();
    const bool meter = uiActive.load (std::memory_order_relaxed);
    for (auto& v : voices)
        v.setMetering (meter);
    global.modWheel = modWheel;
    global.aftertouch = channelPressure;
    global.expression = expression;
    const double ppqPerSample = transport.bpm / 60.0 / (double) sampleRate;

    for (int pos = 0; pos < n; pos += kBlock)
    {
        const int len = std::min (kBlock, n - pos);
        tickGlobalSources (len, transport.ppq + ppqPerSample * pos);
        tickOrgan (len);
        VoiceOut vo;
        for (int b = 0; b < NumVoiceBuses; ++b)
        {
            vo.l[b] = bus[b][0] + pos;
            vo.r[b] = bus[b][1] + pos;
        }
        for (auto& v : voices)
            v.render (params, global, routing, bendSemis, len, vo);
    }
    transport.ppq += ppqPerSample * n; // keeps free-running sync coherent if the host doesn't update it

    // FX section: buses (scaled for headroom) -> A / B / Aux -> master.
    for (auto& b : bus)
        for (auto& ch : b)
            for (int i = 0; i < n; ++i)
                ch[i] *= kVoiceGain;
    const fx::FxInputs in { bus[BusMain][0], bus[BusMain][1], bus[BusFxA][0], bus[BusFxA][1],
                            bus[BusFxB][0], bus[BusFxB][1], bus[BusDirect][0], bus[BusDirect][1] };
    fx::FxContext ctx;
    ctx.bpm = transport.bpm;
    fxRack.process (gParams->fx, in, outL, outR, n, ctx);
    // Output: +6 dB make-up after the FX (the voices run with headroom for the
    // effects), master volume, then a safety limiter so big chords never clip.
    constexpr float kOutputGain = 2.0f;
    const float g = params.masterVolume * kOutputGain;
    // Width: scale the side signal; the Mono check (editor button, never saved) folds to mono.
    const float sideGain = monoCheck.load (std::memory_order_relaxed) ? 0.0f : std::clamp (params.masterWidth, 0.0f, 1.0f);
    for (int i = 0; i < n; ++i)
    {
        // Pulse waves, hard sync and asymmetric drive carry a DC offset: inaudible, but it
        // eats headroom and moves the subs. An 8 Hz one-pole high-pass removes it.
        dcL += dcCoeff * (outL[i] - dcL);
        dcR += dcCoeff * (outR[i] - dcR);
        float l = (outL[i] - dcL) * g, r = (outR[i] - dcR) * g;
        if (sideGain < 1.0f)
        {
            const float mid = 0.5f * (l + r), side = 0.5f * (l - r) * sideGain;
            l = mid + side;
            r = mid - side;
        }
        const float pk = std::max (std::abs (l), std::abs (r));
        limEnv = pk > limEnv ? pk : limEnv + limRelease * (pk - limEnv);
        const float gr = limEnv > kLimitThreshold ? kLimitThreshold / limEnv : 1.0f;
        l *= gr;
        r *= gr;
        // Anything the limiter's instant attack lets through is rounded off below full scale.
        outL[i] = std::abs (l) > 0.95f ? std::copysign (0.95f + 0.05f * std::tanh ((std::abs (l) - 0.95f) * 20.0f), l) : l;
        outR[i] = std::abs (r) > 0.95f ? std::copysign (0.95f + 0.05f * std::tanh ((std::abs (r) - 0.95f) * 20.0f), r) : r;
    }
    renderEpoch.fetch_add (1, std::memory_order_acq_rel);

    if (uiActive.load (std::memory_order_relaxed))
    {
        int active = 0;
        for (const auto& v : voices)
            active += v.isActive() ? 1 : 0;
        uiVoices.store (active, std::memory_order_relaxed);
        float pk[NumMeters] {};
        for (auto& v : voices)
            v.takeMeters (pk);
        uint64_t newest = 0;
        for (const auto& v : voices)
            newest = std::max (newest, v.getAge());
        for (int i = 0; i < kMaxVoices; ++i)
        {
            const auto& v = voices[i];
            auto& u = uiVoice[i];
            if (! v.isActive())
            {
                u.age.store (-1, std::memory_order_relaxed);
                continue;
            }
            // Rank by age: 1000000 - distance from the newest note (fits an int, newer = larger).
            u.age.store ((int) std::max<int64_t> (0, 1000000 - (int64_t) (newest - v.getAge())), std::memory_order_relaxed);
            for (int k = 0; k < 3; ++k)
            {
                const bool computed = k == 0 || global.used[k == 1 ? SrcEnv2 : SrcEnv3];
                u.env[k].store (computed ? v.envPosition (k) : -1.0f, std::memory_order_relaxed);
                u.envLevel[k].store (v.envLevel (k), std::memory_order_relaxed);
            }
            for (int k = 0; k < kNumLfos; ++k)
                u.lfo[k].store (! global.used[SrcLfo1 + k] ? -1.0f : global.lfoIsGlobal[k] ? gLfo[k].getPhase() : v.lfoPhase (k),
                                std::memory_order_relaxed);
            for (int k = 0; k < kNumFuncs; ++k)
                u.func[k].store (! global.used[SrcFunc1 + k] ? -1.0f : global.funcIsGlobal[k] ? gFunc[k].getPosition() : v.funcPosition (k),
                                 std::memory_order_relaxed);
        }
        for (int m = 0; m < NumMeters; ++m)
            if (pk[m] > uiMeter[m].load (std::memory_order_relaxed))
                uiMeter[m].store (pk[m], std::memory_order_relaxed);
        // Per-voice sources show the newest voice (0 when nothing plays).
        const bool anyVoice = voices[lastStarted].isActive();
        for (int s2 = 0; s2 < NumModSources; ++s2)
        {
            const bool generator = s2 >= SrcLfo1 && s2 <= SrcComb3;
            float v = (anyVoice || isGlobalSource (s2) || generator) ? globalSourceValue (s2) : 0.0f;
            uiSource[s2].store (std::isfinite (v) ? v : 0.0f, std::memory_order_relaxed);
        }
    }
}

float SynthCore::globalSourceValue (int s) const noexcept
{
    switch (s)
    {
        case SrcModWheel: return modWheel;
        case SrcAftertouch: return channelPressure;
        case SrcExpression: return expression;
        default: break;
    }
    if (s >= SrcMacro1 && s <= SrcMacro4) return params.macro[(size_t) (s - SrcMacro1)];
    if (s >= SrcLfo1 && s <= SrcLfo3 && global.lfoIsGlobal[s - SrcLfo1]) return global.lfo[s - SrcLfo1];
    if (s >= SrcFunc1 && s <= SrcFunc3 && global.funcIsGlobal[s - SrcFunc1]) return global.func[s - SrcFunc1];
    if (s >= SrcRand1 && s <= SrcRand3 && global.randIsGlobal[s - SrcRand1]) return global.rnd[s - SrcRand1];
    // Per-voice sources: follow the most recently played voice.
    return voices[lastStarted].sourceValue (s);
}

// FX and Seq parameters are global, so routes to them are evaluated once per
// render call (per-voice sources follow the most recently played note).
const SynthParams& SynthCore::modulatedGlobalParams() noexcept
{
    const auto& dests = modDestinations();
    bool any = false;
    for (int r = 0; r < routing.count && ! any; ++r)
        any = routing.slotOf[r] >= 0 && dests[(size_t) routing.routes[r].dest].global;
    if (! any)
        return params;

    fxScratch = params;
    float add[kMaxRoutes] {};
    for (int r = 0; r < routing.count; ++r)
    {
        const int slot = routing.slotOf[r];
        const auto& rt = routing.routes[r];
        if (slot < 0 || ! dests[(size_t) rt.dest].global)
            continue;
        float v = globalSourceValue (rt.source) * rt.amount;
        if (rt.sidechain >= 0)
            v *= 1.0f - rt.scAmount + rt.scAmount * globalSourceValue (rt.sidechain);
        add[slot] += v;
    }
    for (int i = 0; i < routing.numTouched; ++i)
    {
        const auto& dest = dests[(size_t) routing.touched[i]];
        if (! dest.global)
            continue;
        float& f = dest.ref (fxScratch);
        f = dest.fromNorm (dest.toNorm (f) + add[i]);
    }
    return fxScratch;
}
} // namespace cs
