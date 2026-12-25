#pragma once

// Band-limited virtual-analog oscillator.
//
// Discontinuities (steps) and corners (slope changes) are corrected with
// two-sample polyBLEP / polyBLAMP residuals. To apply the residual to the
// sample *before* an event, the oscillator runs with one sample of latency.
// This lets hard sync and through-segment events be handled exactly.

#include "MathUtil.h"
#include "Params.h"
#include "Simd4.h"

namespace cs
{
class BlepOscillator
{
public:
    void reset (float startPhase) noexcept
    {
        phase = wrap01 (startPhase);
        held = 0.0f;
        heldCorr = 0.0f;
        curCorr = 0.0f;
        lastWrapD = -1.0f;
    }

    // inc: phase increment per sample (cycles), must be in [0, 0.5).
    // syncD: if >= 0, a master oscillator wrapped this sample; value is how
    //        far (in samples, 0..1) the current sample lies after that wrap.
    float tick (float inc, int wave, float duty, float syncD = -1.0f) noexcept
    {
        lastWrapD = -1.0f;
        curCorr = 0.0f;

        if (inc <= 1.0e-9f)
            inc = 1.0e-9f;

        if (syncD < 0.0f)
        {
            const float a = phase;
            const float b = phase + inc;
            scan (a, b, inc, 0.0f, wave, duty);
            phase = b >= 1.0f ? b - 1.0f : b;
        }
        else
        {
            const float pre = 1.0f - syncD;
            const float a = phase;
            const float mid = phase + inc * pre;
            scan (a, mid, inc, syncD, wave, duty);

            const float pm = wrap01 (mid);
            const float jump = naive (0.0f, wave, duty) - naive (pm, wave, duty);
            addStep (jump, syncD);
            if (wave == WaveTriangle)
                addRamp ((slope (0.0f, duty) - slope (pm, duty)) * inc, syncD);

            const float b = inc * syncD;
            scan (0.0f, b, inc, 0.0f, wave, duty);
            phase = b;
            lastWrapD = syncD;
        }

        const float out = held + heldCorr;
        held = naive (phase, wave, duty) + curCorr;
        heldCorr = 0.0f;
        return out;
    }

    // Distance (0..1 samples) after the most recent wrap in the last tick, or -1.
    float lastWrapD = -1.0f;

    float getPhase() const noexcept { return phase; }

private:
    template <typename V> friend struct BlepBank;
    float phase = 0.0f;
    float held = 0.0f;     // naive value of the delayed sample (+ its own residual)
    float heldCorr = 0.0f; // residual still to be added to the delayed sample
    float curCorr = 0.0f;  // residual for the sample being computed

    static float naive (float p, int wave, float duty) noexcept
    {
        switch (wave)
        {
            case WaveSine:
                return SineTable::get() (p);
            case WaveTriangle:
                return p < duty ? -1.0f + 2.0f * p / duty
                                : 1.0f - 2.0f * (p - duty) / (1.0f - duty);
            case WaveSaw:
                return 1.0f - 2.0f * p;
            case WaveRamp:
                return 2.0f * p - 1.0f;
            case WaveSquare:
            default:
                return (p < duty ? 1.0f : -1.0f) - (2.0f * duty - 1.0f);
        }
    }

    static float slope (float p, float duty) noexcept // triangle slope per cycle
    {
        return p < duty ? 2.0f / duty : -2.0f / (1.0f - duty);
    }

    // Step of height j, d samples before the current sample.
    void addStep (float j, float d) noexcept
    {
        heldCorr += j * 0.5f * d * d;
        curCorr += j * (d - 0.5f * d * d - 0.5f);
    }

    // Slope change of s (output units per sample), d samples before the current sample.
    void addRamp (float s, float d) noexcept
    {
        const float e = 1.0f - d;
        heldCorr += s * d * d * d * (1.0f / 6.0f);
        curCorr += s * e * e * e * (1.0f / 6.0f);
    }

    // Find events with a < c <= b (unwrapped phase). tail = how far the end of
    // this segment lies before the current sample.
    void scan (float a, float b, float inc, float tail, int wave, float duty) noexcept
    {
        if (wave == WaveSine)
            return;

        const float invInc = 1.0f / inc;
        auto dist = [&] (float c) { return std::min ((b - c) * invInc + tail, 0.9999f); };

        const bool wraps = a < 1.0f && b >= 1.0f;
        if (wraps)
            lastWrapD = dist (1.0f);

        switch (wave)
        {
            case WaveSaw:
                if (wraps) addStep (2.0f, dist (1.0f));
                break;
            case WaveRamp:
                if (wraps) addStep (-2.0f, dist (1.0f));
                break;
            case WaveSquare:
                if (wraps) addStep (2.0f, dist (1.0f));
                if (a < duty && b >= duty) addStep (-2.0f, dist (duty));
                if (a < 1.0f + duty && b >= 1.0f + duty) addStep (-2.0f, dist (1.0f + duty));
                break;
            case WaveTriangle:
            {
                const float k = (2.0f / duty + 2.0f / (1.0f - duty)) * inc;
                if (wraps) addRamp (k, dist (1.0f));
                if (a < duty && b >= duty) addRamp (-k, dist (duty));
                if (a < 1.0f + duty && b >= 1.0f + duty) addRamp (-k, dist (1.0f + duty));
                break;
            }
            default:
                break;
        }
    }
};

// Several BlepOscillators at once (same maths): V = f4 for four unison voices or Section
// players, f1 for one. Load the state, run a block, store it back; the objects stay the
// owners of their state. Unused lanes just run silently.
template <typename V>
struct BlepBank
{
    static constexpr int W = kLanes<V>;
    V phase, held;

    void load (const BlepOscillator* const* o, int lanes) noexcept
    {
        float p[W] {}, h[W] {};
        for (int k = 0; k < lanes; ++k)
        {
            p[k] = o[k]->phase;
            h[k] = o[k]->held;
        }
        phase = V::load (p);
        held = V::load (h);
    }

    void store (BlepOscillator* const* o, int lanes) const noexcept
    {
        float p[W], h[W];
        phase.store (p);
        held.store (h);
        for (int k = 0; k < lanes; ++k)
        {
            o[k]->phase = p[k];
            o[k]->held = h[k];
        }
    }

    // n samples; inc (i) = the increments of sample i, constant if incFixed.
    // wrapOut: if non-null, where each lane wrapped in each sample (BlepOscillator::lastWrapD).
    // syncIn: if non-null, the master's wrapOut: hard sync.
    template <typename Inc>
    void run (int wave, float duty, int n, bool incFixed, Inc&& inc, V* out, V* wrapOut = nullptr, const V* syncIn = nullptr) noexcept
    {
        if (syncIn != nullptr)
            pick<true> (wave, duty, n, incFixed, inc, out, wrapOut, syncIn);
        else
            pick<false> (wave, duty, n, incFixed, inc, out, wrapOut, syncIn);
    }

private:
    template <bool sync, typename Inc>
    void pick (int wave, float duty, int n, bool incFixed, Inc& inc, V* out, V* wrapOut, const V* syncIn) noexcept
    {
        switch (wave)
        {
            case WaveSine: runWave<WaveSine, sync> (duty, n, incFixed, inc, out, wrapOut, syncIn); break;
            case WaveTriangle: runWave<WaveTriangle, sync> (duty, n, incFixed, inc, out, wrapOut, syncIn); break;
            case WaveSaw: runWave<WaveSaw, sync> (duty, n, incFixed, inc, out, wrapOut, syncIn); break;
            case WaveRamp: runWave<WaveRamp, sync> (duty, n, incFixed, inc, out, wrapOut, syncIn); break;
            default: runWave<WaveSquare, sync> (duty, n, incFixed, inc, out, wrapOut, syncIn); break;
        }
    }

    template <int wave>
    static V naive (V p, float duty) noexcept
    {
        const V one (1.0f), two (2.0f);
        if constexpr (wave == WaveSine)
        {
            float x[W], s[W];
            p.store (x);
            const auto& t = SineTable::get();
            for (int k = 0; k < W; ++k)
                s[k] = t (x[k]);
            return V::load (s);
        }
        else if constexpr (wave == WaveSaw)
            return one - two * p;
        else if constexpr (wave == WaveRamp)
            return two * p - one;
        else if constexpr (wave == WaveSquare)
            return select4 (lt4 (p, V (duty)), one, V (-1.0f)) - V (2.0f * duty - 1.0f);
        else
            return select4 (lt4 (p, V (duty)), V (2.0f / duty) * p - one, one - V (2.0f / (1.0f - duty)) * (p - V (duty)));
    }

    template <int wave, bool sync, typename Inc>
    void runWave (float duty, int n, bool incFixed, Inc& incAt, V* out, V* wrapOut, const V* syncIn) noexcept
    {
        const V zero (0.0f), one (1.0f), half (0.5f), two (2.0f), last (0.9999f), tiny (1.0e-9f), sixth (1.0f / 6.0f);
        const V du (duty), du1 (1.0f + duty);
        const V slopeSum (2.0f / duty + 2.0f / (1.0f - duty));
        const V start = naive<wave> (zero, duty);
        V ph = phase, h = held;
        V inc = max4 (incAt (0), tiny), inv = one / inc;
        for (int i = 0; i < n; ++i)
        {
            if (! incFixed)
            {
                inc = max4 (incAt (i), tiny);
                if (wave != WaveSine || wrapOut != nullptr || sync)
                    inv = one / inc;
            }
            V heldCorr (0.0f), cur (0.0f);
            // The residuals of addStep / addRamp, only where the event happens. d = samples
            // between the event and the current sample.
            auto step = [&] (V mask, V j, V d) {
                const V dd = half * d * d;
                heldCorr += maskOf (mask, j * dd);
                cur += maskOf (mask, j * (d - dd - half));
            };
            auto ramp = [&] (V mask, V s, V d) {
                const V e = one - d;
                heldCorr += maskOf (mask, s * d * d * d * sixth);
                cur += maskOf (mask, s * e * e * e * sixth);
            };

            // With sync: up to the master's wrap, then on from phase 0. Lanes that don't
            // sync in this sample have tail 0, so the first part is the whole step.
            V synced = zero, tail = zero, b = ph + inc;
            const V a = ph;
            if constexpr (sync)
            {
                synced = ge4 (syncIn[i], zero);
                tail = maskOf (synced, syncIn[i]);
                b = ph + inc * (one - tail);
            }
            auto dist = [&] (V c) {
                if constexpr (sync)
                    return min4 ((b - c) * inv + tail, last);
                else
                    return min4 ((b - c) * inv, last);
            };
            const V wraps = ge4 (b, one);
            if constexpr (wave == WaveSaw || wave == WaveRamp)
                step (wraps, wave == WaveSaw ? two : V (-2.0f), dist (one));
            else if constexpr (wave == WaveSquare)
            {
                step (wraps, two, dist (one));
                step (both4 (lt4 (a, du), ge4 (b, du)), V (-2.0f), dist (du));
                step (ge4 (b, du1), V (-2.0f), dist (du1));
            }
            else if constexpr (wave == WaveTriangle)
            {
                const V k = slopeSum * inc;
                ramp (wraps, k, dist (one));
                ramp (both4 (lt4 (a, du), ge4 (b, du)), zero - k, dist (du));
                ramp (ge4 (b, du1), zero - k, dist (du1));
            }
            if (wrapOut != nullptr)
                wrapOut[i] = select4 (wraps, wave == WaveSine ? V (-1.0f) : dist (one), V (-1.0f)); // (a sine never syncs)
            ph = b - maskOf (wraps, one);

            if constexpr (sync)
            {
                step (synced, start - naive<wave> (ph, duty), tail);
                if constexpr (wave == WaveTriangle)
                    ramp (both4 (synced, ge4 (ph, du)), slopeSum * inc, tail); // falling -> rising
                const V b2 = inc * tail;
                if constexpr (wave == WaveSquare || wave == WaveTriangle)
                {
                    const V hit = both4 (synced, ge4 (b2, du)), d2 = min4 ((b2 - du) * inv, last);
                    if constexpr (wave == WaveSquare)
                        step (hit, V (-2.0f), d2);
                    else
                        ramp (hit, zero - slopeSum * inc, d2);
                }
                ph = select4 (synced, b2, ph);
            }
            out[i] = h + heldCorr;
            h = naive<wave> (ph, duty) + cur;
        }
        phase = ph;
        held = h;
    }
};

// Colour-able noise: -1 = red (dark), 0 = white, +1 = blue (bright).
class ColourNoise
{
public:
    void setSampleRate (float sr) noexcept { sampleRate = sr; }
    void seed (uint32_t s) noexcept { rng.seed (s); }

    void setColour (float c) noexcept
    {
        colour = std::clamp (c, -1.0f, 1.0f);
        if (colour < 0.0f)
        {
            const float fc = 20000.0f * std::pow (0.01f, -colour); // down to 200 Hz
            coef = 1.0f - std::exp (-kTwoPi * std::min (fc, 0.45f * sampleRate) / sampleRate);
            makeup = 1.0f + 3.0f * -colour;
        }
        else
        {
            const float fc = 20.0f * std::pow (250.0f, colour); // up to 5 kHz
            coef = 1.0f - std::exp (-kTwoPi * fc / sampleRate);
            makeup = 1.0f + colour;
        }
    }

    float tick() noexcept
    {
        const float w = rng.bi();
        lp += coef * (w - lp);
        return (colour < 0.0f ? lp : w - lp) * makeup;
    }

private:
    Rng rng;
    float sampleRate = 48000.0f;
    float colour = 0.0f, coef = 1.0f, makeup = 1.0f, lp = 0.0f;
};
} // namespace cs
