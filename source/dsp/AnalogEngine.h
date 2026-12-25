#pragma once

// Analog engine: 3 band-limited oscillators, hard sync (osc 2 -> osc 1),
// linear FM into osc 1 and 2 from the modulator (osc 3 <-> noise crossfade),
// coloured noise, unison (Classic / Chord / Super) and per-note drift.
// One instance per voice.

#include "Oscillator.h"
#include "Unison.h"

namespace cs
{
class AnalogEngine
{
public:
    void setSampleRate (float sr) noexcept
    {
        sampleRate = sr;
        noise.setSampleRate (sr);
    }

    // Called when an idle voice starts a note: re-seeds drift and phases.
    void startNote (const EngineParams& p, uint32_t seed) noexcept
    {
        rng.seed (seed);
        noise.seed (seed * 2654435761u + 1u);
        const bool randomPhase = p.drift > 0.0f || (p.unisonOn && unison::unisonCount (p) > 1);
        for (int u = 0; u < kMaxUnison; ++u)
            for (int o = 0; o < kNumOscs; ++o)
            {
                driftOffset[u][o] = rng.bi();
                osc[u][o].reset (randomPhase ? rng.uni() : 0.0f);
            }
        activeUnison = unison::unisonCount (p);
    }

    // Renders n samples (n <= kBlock) and ADDS them into outL/outR.
    // notePitch: played pitch in semitones incl. glide/bend/transpose.
    // fixedPitch: 60 + bend/transpose, used when key tracking is off.
    // extMod: if non-null, the other engine's output replaces the Osc3/Noise modulator.
    // modOut: receives this engine's mono output before its Volume (for cross-mod).
    // meter: if non-null, receives the peak output of Osc 1..3 and the noise
    // (after their volumes and the engine volume) in meter[0..3].
    void render (const EngineParams& p, float notePitch, float fixedPitch,
                 int n, float* outL, float* outR, const float* extMod, float* modOut, float* meter = nullptr) noexcept
    {
        if (! p.on)
            return;

        // --- unison layout -------------------------------------------------
        const int count = unison::unisonCount (p);
        if (count > activeUnison) // newly enabled sub-voices start at random phases
            for (int u = activeUnison; u < count; ++u)
                for (int o = 0; o < kNumOscs; ++o)
                    osc[u][o].reset (rng.uni());
        activeUnison = count;

        float offset[kMaxUnison], panL[kMaxUnison], panR[kMaxUnison];
        unison::layoutUnison (p, count, offset, panL, panR);

        // --- per-oscillator increments (control rate) -----------------------
        const float enginePitch = (p.keytrack ? notePitch : fixedPitch) + p.coarse + p.fine;
        const float driftSemis = p.drift * 0.15f; // up to +/-15 cents
        float inc[kMaxUnison][kNumOscs];
        float duty[kNumOscs];
        for (int o = 0; o < kNumOscs; ++o)
        {
            const auto& op = p.osc[(size_t) o];
            duty[o] = 0.5f + (std::clamp (op.width, 0.0f, 1.0f) - 0.5f) * 0.96f;
            float base = enginePitch + op.coarse;
            if (o > 0)
            {
                base += op.fine;
                if (! op.keytrack)
                    base -= (p.keytrack ? notePitch : fixedPitch) - 60.0f;
            }
            for (int u = 0; u < count; ++u)
            {
                const float pitch = base + offset[u] + driftSemis * driftOffset[u][o];
                inc[u][o] = std::min (pitchToHz (pitch) / sampleRate, 0.45f);
            }
        }

        // --- which oscillators actually need computing ----------------------
        const float vol1 = p.osc[0].volume, vol2 = p.osc[1].volume, vol3 = p.osc[2].volume;
        const float fm1 = 8.0f * p.osc[0].fm * p.osc[0].fm;
        const float fm2 = 8.0f * p.osc[1].fm * p.osc[1].fm;
        const bool usesFm = fm1 > 0.0f || fm2 > 0.0f;
        const float modNoise = std::clamp (p.modSource, 0.0f, 1.0f);
        const bool need3 = vol3 > 0.0f || (usesFm && extMod == nullptr && modNoise < 1.0f);
        const bool need2 = vol2 > 0.0f;
        const bool need1 = vol1 > 0.0f || (need2 && p.sync);
        const bool needNoise = p.noiseVolume > 0.0f || (usesFm && extMod == nullptr && modNoise > 0.0f);
        if (needNoise)
            noise.setColour (p.noiseColor);

        const float gainNorm = unison::unisonNorm (p, count);
        const float engVol = p.volume;

        BlockInfo k;
        k.n = n;
        k.need[0] = need1;
        k.need[1] = need2;
        k.need[2] = need3;
        k.fm[0] = fm1;
        k.fm[1] = fm2;
        k.sync = need2 && p.sync;
        k.usesFm = usesFm;
        k.modNoise = modNoise;
        k.extMod = extMod;
        k.metering = meter != nullptr;
        for (int o = 0; o < kNumOscs; ++o)
        {
            k.wave[o] = p.osc[(size_t) o].wave;
            k.duty[o] = duty[o];
        }
        k.vol[0] = vol1;
        k.vol[1] = vol2;
        k.vol[2] = vol3;
        if (needNoise)
            for (int i = 0; i < n; ++i)
                k.nz[i] = noise.tick();
        // Four unison voices at a time (a single one alone), one oscillator after the other.
        for (int g = 0; g < count; g += 4)
        {
            const int lanes = std::min (4, count - g);
            if (lanes == 1)
                renderVoices<f1> (k, g, 1, inc, panL, panR);
            else
                renderVoices<f4> (k, g, lanes, inc, panL, panR);
        }

        for (int i = 0; i < n; ++i)
        {
            const float nOut = k.nz[i] * p.noiseVolume;
            const float l = k.sumL[i] * gainNorm + nOut, r = k.sumR[i] * gainNorm + nOut;
            outL[i] += l * engVol;
            outR[i] += r * engVol;
            modOut[i] = 0.5f * (l + r);
        }
        float pk1 = 0.0f, pk2 = 0.0f, pk3 = 0.0f, pkN = 0.0f;
        if (meter != nullptr)
            for (int i = 0; i < n; ++i)
            {
                pk1 = std::max (pk1, std::abs (k.each[0][i]));
                pk2 = std::max (pk2, std::abs (k.each[1][i]));
                pk3 = std::max (pk3, std::abs (k.each[2][i]));
                pkN = std::max (pkN, std::abs (k.nz[i]));
            }
        if (meter != nullptr)
        {
            // Unison sub-voices are panned; about 0.7 of the sum reaches each side.
            const float g = gainNorm * std::abs (engVol) * 0.7071f;
            meter[0] = pk1 * std::abs (vol1) * g;
            meter[1] = pk2 * std::abs (vol2) * g;
            meter[2] = pk3 * std::abs (vol3) * g;
            meter[3] = pkN * std::abs (p.noiseVolume * engVol);
        }
    }

private:
    struct BlockInfo
    {
        int n = 0, wave[kNumOscs] {};
        bool need[kNumOscs] {}, sync = false, usesFm = false, metering = false;
        float duty[kNumOscs] {}, vol[kNumOscs] {}, fm[2] {}, modNoise = 0.0f;
        const float* extMod = nullptr;
        float nz[kBlock] {};                              // the noise
        float sumL[kBlock] {}, sumR[kBlock] {};           // out: the panned mix
        float each[kNumOscs][kBlock] {};                  // out: each oscillator over unison (meters)
    };

    // Unison voices first .. first + lanes - 1.
    template <typename V>
    void renderVoices (BlockInfo& k, int first, int lanes, const float (&inc)[kMaxUnison][kNumOscs],
                       const float* panL, const float* panR) noexcept
    {
        constexpr int W = kLanes<V>;
        const int n = k.n;
        V out[kNumOscs][kBlock], mod[kBlock], wrap[kBlock];
        auto runOsc = [&] (int o, V* wrapOut, const V* syncIn) {
            float in[W] {};
            BlepOscillator* lane[W] {};
            for (int j = 0; j < lanes; ++j)
            {
                in[j] = inc[first + j][o];
                lane[j] = &osc[first + j][o];
            }
            BlepBank<V> bank;
            bank.load (lane, lanes);
            const V base = V::load (in);
            if (const float fm = o < 2 ? k.fm[o] : 0.0f; fm > 0.0f)
                bank.run (k.wave[o], k.duty[o], n, false, [&] (int i) {
                    return min4 (max4 (base * (V (1.0f) + V (fm) * mod[i]), V (0.0f)), V (0.45f));
                }, out[o], wrapOut, syncIn);
            else
                bank.run (k.wave[o], k.duty[o], n, true, [&] (int) { return base; }, out[o], wrapOut, syncIn);
            bank.store (lane, lanes);
        };
        if (k.need[2])
            runOsc (2, nullptr, nullptr);
        if (k.usesFm) // the modulator: the other engine, or Osc 3 <-> noise
            for (int i = 0; i < n; ++i)
            {
                const V o3 = k.need[2] ? out[2][i] : V (0.0f);
                mod[i] = k.extMod != nullptr ? V (k.extMod[i]) : o3 + V (k.modNoise) * (V (k.nz[i]) - o3);
            }
        if (k.need[0])
            runOsc (0, k.sync ? wrap : nullptr, nullptr);
        if (k.need[1])
            runOsc (1, nullptr, k.sync ? wrap : nullptr); // hard sync: restarts exactly where Osc 1 wraps

        float pl[W] {}, pr[W] {}, on[W] {};
        for (int j = 0; j < lanes; ++j)
        {
            pl[j] = panL[first + j];
            pr[j] = panR[first + j];
            on[j] = 1.0f;
        }
        const V pL = V::load (pl), pR = V::load (pr);
        V mix[kBlock];
        for (int i = 0; i < n; ++i)
            mix[i] = V (0.0f);
        for (int o = 0; o < kNumOscs; ++o)
            if (k.need[o])
            {
                const V vol (k.vol[o]);
                for (int i = 0; i < n; ++i)
                    mix[i] += out[o][i] * vol;
                if (k.metering)
                {
                    const V used = V::load (on);
                    for (int i = 0; i < n; ++i)
                        k.each[o][i] += sum4 (out[o][i] * used);
                }
            }
        for (int i = 0; i < n; ++i)
        {
            k.sumL[i] += sum4 (mix[i] * pL);
            k.sumR[i] += sum4 (mix[i] * pR);
        }
    }

    float sampleRate = 48000.0f;
    BlepOscillator osc[kMaxUnison][kNumOscs];
    float driftOffset[kMaxUnison][kNumOscs] {};
    ColourNoise noise;
    Rng rng;
    int activeUnison = 1;

};
} // namespace cs
