#pragma once

// Section engine: ensemble strings and brass (SPEC §3.5). One key plays several
// independent players, then their sum goes through a fixed body / bell resonator.
// Our own model of how a section works, not of any product:
//
//  - Players (1..8): each a band-limited saw (strings) or pulse (brass) (BlepOscillator) with its own seeded
//    tuning offset (Intonation), slow drift, vibrato rate / depth / phase, entry
//    time (Looseness) and seat in the stereo field (Width around Position). The
//    seeds come from the key, so a chord always sounds the same.
//  - Dynamics drives level, brightness and vibrato depth together. Each player has
//    a 12 dB low-pass whose cutoff follows Dynamics (and Brightness); for Brass the
//    cutoff rises faster, the pulse narrows (a flatter spectrum, like lips buzzing
//    harder) and a soft saturator adds a little more, so loud brass gets much
//    brighter, not just louder.
//  - Attack: Strings = Attack (soft .. marcato) + Bite (bow-pressure burst of
//    brightness and noise); Brass = Attack (soft .. sforzando, with an overshoot at
//    the top), Scoop (pitch starts below and rises in 30-80 ms) and Blat (a short
//    bright burst on loud attacks).
//  - Noise: bow (strings) or breath (brass), band-passed around the note.
//  - Body / bell: a parallel bank of fixed band-pass resonators (16 for the string
//    bodies, 8 for the bells) plus some direct signal, normalised to unity overall.
//    Vibrato moves each harmonic through these fixed peaks: the shimmer of real
//    strings and the bloom of brass. Stereo (one bank per side) so the seating stays.
//  - Legato (Mono Legato voicing): the slur dips brightness and level briefly (brass: a deep
//    ~15 dB dip for ~40 ms, like the libraries' slurred joins).
//  - Brass since v0.7 (docs/BRASS-ANALYSIS.md): the brightness follows the bell, not the note
//    (0.4 octave per octave around C5); the attack slows down when soft (up to ~8x); a second
//    12 dB stage closes the top when soft; Bloom moves the timbre over the first ~250 ms
//    (settle darker / build brighter). Strings are unchanged.
//  - Strings since v0.8 (docs/STRINGS-ANALYSIS.md): the bow speaks in two stages (to about
//    -10 dB, then a swell), both slower when soft (mf ~-3 dB at 0.2-0.3 s, pp ~0.5-0.7 s; at
//    full Dynamics as before); each stroke starts with a bow scrape (broadband noise, ~120 ms,
//    not tied to the tone's level); Width also delays each player into the far channel (seat
//    based, under 1 ms at Width 0.7) and tilts the two sides' body peaks, so the section is as
//    wide as a room recording. Width 0 stays mono. Brass is bit for bit as in v0.7.
//
// No unison (the players replace it). A hard cap of 64 player oscillators per
// instance: players per note = min(Players, 64 / max voices).

#include "MathUtil.h"
#include "Oscillator.h"
#include "Params.h"

#include <array>
#include <memory>
#include <cmath>

namespace cs
{
namespace sectiondsp
{
constexpr int kMaxPlayers = 8;
constexpr int kMaxPeaks = 16;
constexpr int kPlayerBudget = 64; // per instance

struct Peak
{
    float hz, db, q;
};

struct BodyShape
{
    int count = 0;
    Peak peak[kMaxPeaks] {};
    float direct = 0.25f; // dry part inside the body output
    float norm = 1.0f;    // makes the whole response unity on average (log frequency, 100 Hz - 8 kHz)
};

// Body shapes, in SectionBody order (append only). Our own response shapes.
class Bodies
{
public:
    static const Bodies& get()
    {
        static const Bodies b;
        return b;
    }
    const BodyShape& shape (int i) const noexcept { return s[(size_t) std::clamp (i, 0, SectionBodyCount - 1)]; }

private:
    std::array<BodyShape, SectionBodyCount> s {};

    static void scaled (BodyShape& dst, const BodyShape& src, float fScale, float tiltDbPerOct, float qScale)
    {
        dst.count = src.count;
        dst.direct = src.direct;
        for (int k = 0; k < src.count; ++k)
        {
            auto p = src.peak[k];
            const float f = p.hz * fScale;
            p.db += tiltDbPerOct * std::log2 (std::max (1.0f, f / 500.0f));
            p.hz = f;
            p.q *= qScale;
            dst.peak[k] = p;
        }
    }

    Bodies()
    {
        // Violin: air mode, the main wood modes, a bridge "hill" around 2-3 kHz, dark top.
        static const Peak violin[16] = { { 275, 0, 12 }, { 405, -4, 10 }, { 470, 2, 14 }, { 550, 3, 12 },
                                         { 700, -3, 9 }, { 900, -1, 8 }, { 1150, 0, 7 }, { 1400, -2, 8 },
                                         { 1750, 0, 6 }, { 2100, 3, 5 }, { 2500, 5, 4 }, { 2950, 4, 4 },
                                         { 3500, 1, 5 }, { 4300, -2, 5 }, { 5200, -5, 4 }, { 6500, -9, 3 } };
        auto& v = s[SectionBodyViolin];
        v.count = 16;
        for (int k = 0; k < 16; ++k)
            v.peak[k] = violin[k];
        scaled (s[SectionBodyViola], v, 0.8f, -1.0f, 1.0f);
        scaled (s[SectionBodyCello], v, 0.45f, -1.5f, 0.9f);
        s[SectionBodyCello].direct = 0.35f;
        scaled (s[SectionBodyBass], v, 0.3f, -2.0f, 0.8f);
        s[SectionBodyBass].direct = 0.45f;
        // Ensemble: violin and cello modes interleaved, broader, so no one body dominates.
        {
            auto& e = s[SectionBodyEnsemble];
            e.count = 16;
            e.direct = 0.35f;
            for (int k = 0; k < 8; ++k)
            {
                auto a = v.peak[2 * k + 1], b = s[SectionBodyCello].peak[2 * k];
                a.q *= 0.55f;
                b.q *= 0.55f;
                e.peak[2 * k] = b;
                e.peak[2 * k + 1] = a;
            }
        }
        auto set8 = [this] (int i, std::initializer_list<Peak> l, float direct) {
            auto& b = s[(size_t) i];
            b.count = 0;
            b.direct = direct;
            for (const auto& p : l)
                b.peak[b.count++] = p;
        };
        // Bells: a broad formant that moves down from trumpet to horn; the mute is nasal.
        set8 (SectionBodyTrumpet, { { 180, -8, 1.0f }, { 400, -3, 1.5f }, { 800, 1, 2 }, { 1300, 5, 2.5f },
                                    { 1900, 3, 3 }, { 2800, 1, 3 }, { 4000, -2, 3 }, { 6000, -7, 2 } }, 0.2f);
        // (v0.7: the upper peaks lifted 3-5 dB: loud sampled trombones are much brassier at 2-4 kHz.)
        set8 (SectionBodyTrombone, { { 120, -3, 1.2f }, { 300, 1, 1.5f }, { 550, 4, 2 }, { 900, 3, 2.5f },
                                     { 1400, 2, 3 }, { 2200, 2, 3 }, { 3300, -1, 3 }, { 5000, -6, 2 } }, 0.25f);
        // (v0.7: 700 Hz and 1.1 kHz lifted 1-3 dB: sampled horns are less hollow above the 420 Hz peak.)
        set8 (SectionBodyHorn, { { 100, -2, 1.2f }, { 250, 2, 1.5f }, { 420, 5, 2 }, { 700, 3, 2.5f },
                                 { 1100, 1, 3 }, { 1700, -6, 3 }, { 2600, -10, 3 }, { 4000, -15, 2 } }, 0.2f);
        set8 (SectionBodyMuted, { { 200, -14, 1.0f }, { 500, -8, 2 }, { 1000, -2, 3 }, { 1700, 8, 6 },
                                  { 2300, 3, 5 }, { 3200, -1, 4 }, { 4500, -5, 3 }, { 7000, -10, 2 } }, 0.05f);
        for (auto& b : s)
            normalise (b);
    }

    // Average power of the analog prototype response over log frequency -> 1.
    static void normalise (BodyShape& b)
    {
        double sum = 0.0;
        constexpr int n = 160;
        for (int i = 0; i < n; ++i)
        {
            const double f = 100.0 * std::pow (80.0, (double) i / (n - 1));
            double re = b.direct, im = 0.0;
            for (int k = 0; k < b.count; ++k)
            {
                const auto& p = b.peak[k];
                const double g = std::pow (10.0, p.db / 20.0), x = f / p.hz, a = x / p.q;
                // H = j a / (1 - x^2 + j a)
                const double dr = 1.0 - x * x, den = dr * dr + a * a;
                re += g * (a * a) / den;
                im += g * (a * dr) / den;
            }
            sum += re * re + im * im;
        }
        b.norm = (float) (1.0 / std::sqrt (sum / n));
    }
};
} // namespace sectiondsp

class SectionEngine
{
    // Strings tuning (v0.8, against sampled sections; see docs/STRINGS-ANALYSIS.md).
    static constexpr float kSpeakSoft = 3.5f;    // first stage (to about -10 dB): x(1 + this * soft^0.9)
    static constexpr float kSwellSoft = 5.5f;    // second stage (the swell): x(1 + this * soft^0.86)
    static constexpr float kScrape = 3.5f;       // bow scrape at the start of a stroke (rises in ~8 ms, gone by ~150 ms)
    static constexpr float kLagSeat = 0.0009f;   // far-channel delay at the edge seat, Width 1 (s)
    static constexpr float kLagScatter = 0.0003f;
    static constexpr float kBodySpread = 0.25f;  // left / right body peak gains differ by up to this at Width 1
    static constexpr int kRingSize = 128, kRingMask = kRingSize - 1, kRingMax = 120;

public:
    SectionEngine() : wd (std::make_unique<WidthState>()) {}

    void setSampleRate (float sr) noexcept
    {
        sampleRate = sr;
        (void) sectiondsp::Bodies::get(); // build the shared shapes off the audio thread
        loadedBody = -1;
    }

    CS_NOINLINE void startNote (const EngineParams&, uint32_t seed) noexcept
    {
        rng.seed (seed ^ 0xC0FFEEu);
        fresh = true;
        for (auto& pl : player)
        {
            pl.amp = 0.0f;
            pl.lp1[0] = pl.lp1[1] = pl.lp2[0] = pl.lp2[1] = 0.0f;
            pl.osc.reset (rng.uni());
        }
        for (int k = 0; k < sectiondsp::kMaxPlayers; ++k)
        {
            std::fill (std::begin (wd->ring[k]), std::end (wd->ring[k]), 0.0f);
            wd->w[k] = 0;
            wd->tau[k] = -1.0f;
        }
        clearBody();
        nsv = {};
        dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0.0f;
        bellLp[0] = bellLp[1] = 0.0f;
        dynSm = -1.0f;
        slurEnv = 0.0f;
        slurT = -1.0f;
        restrike();
    }

    // Played again on a sounding voice (not legato): a new stroke, from the current level.
    void restrike() noexcept
    {
        tNote = 0;
        attackEnv = 1.0f;
        scrapeEnv = scrapeRise = 1.0f;
    }

    // Legato note change (Mono Legato): the slur.
    void slur() noexcept
    {
        slurEnv = 1.0f;
        slurT = 0.0f;
    }

    // Renders n samples (n <= kBlock) and ADDS them to outL/outR. modOut gets the mono
    // output before the engine Volume. meter (optional): [0] players, [1] body, [3] noise.
    CS_NOINLINE void render (const EngineParams& p, float notePitch, float fixedPitch, int n, int maxVoices, float* outL, float* outR,
                 float* modOut, float* meter) noexcept
    {
        if (! p.on)
            return;
        const auto& sp = p.sec;
        const bool brass = sp.family == SectionBrass;
        const float keyF = (p.keytrack ? notePitch : fixedPitch) + p.coarse + p.fine;
        const int cap = std::max (1, sectiondsp::kPlayerBudget / std::max (1, maxVoices));
        const int np = std::clamp ((int) std::lround (sp.players), 1, std::min (sectiondsp::kMaxPlayers, cap));
        if (fresh || np != lastPlayers)
            seatPlayers (keyF, np, sp);
        if (sp.body != loadedBody)
            loadBody (sp.body);

        const float invSr = 1.0f / sampleRate;
        const float dt = (float) n * invSr;
        const float t = (float) tNote * invSr;

        // --- Dynamics (smoothed: a mod wheel moves in steps) ----------------------------
        const float dynTarget = std::clamp (sp.dynamics, 0.0f, 1.0f);
        if (dynSm < 0.0f)
            dynSm = dynTarget;
        const float dyn0 = dynSm;
        dynSm += (dynTarget - dynSm) * (1.0f - std::exp (-dt / 0.02f));
        const float dyn = dynSm;

        // Envelopes of the attack (control rate).
        const float bite = std::clamp (sp.bite, 0.0f, 1.0f);
        attackEnv *= std::exp (-dt / (brass ? 0.04f : 0.05f));
        // Strings: the bow's scrape at the start of a stroke (a quick rise, then gone as the
        // string speaks: see below).
        const float scrape = brass ? 0.0f : scrapeEnv * (1.0f - scrapeRise);
        slurEnv *= std::exp (-dt / 0.045f);
        // Brass slur: a deep, short dip (8 ms down, then back with tau 40 ms), measured on
        // sampled solo trumpets / trombone (-15 .. -20 dB at the join, -3 dB again after ~50 ms).
        float slurB = 0.0f;
        if (brass && slurT >= 0.0f)
        {
            slurB = slurT < 0.008f ? slurT / 0.008f : std::exp (-(slurT - 0.008f) / 0.04f);
            slurT = slurT > 0.5f ? -1.0f : slurT + dt;
        }
        const float slurE = brass ? slurB : slurEnv;

        // Level from Dynamics: about 18 dB (strings) / 22 dB (brass) from pp to ff.
        auto level = [brass] (float d) { return std::exp2 (-(brass ? 22.0f : 18.0f) / 6.0206f * (1.0f - d)); };
        const float slurLvl = brass ? 1.0f - 0.9f * slurE : 1.0f - 0.22f * slurEnv;
        const float lv0 = level (dyn0) * slurLvl, lv1 = level (dyn) * slurLvl;

        // Bloom: the timbre (not the level) starts brighter and settles (< 0), or starts darker
        // and opens up (> 0, scaled by Dynamics: the brassy build of loud trombones / horns).
        // It moves a "timbre dynamics" that drives brightness, pulse width and drive.
        float dynT = dyn;
        if (const float bl = std::clamp (sp.bloom, -1.0f, 1.0f); std::abs (bl) > 1.0e-4f)
        {
            const float env = std::exp (-t / 0.15f);
            const float envB = bl < 0.0f ? env : std::exp (-t / 0.25f); // the build is slower
            dynT = std::clamp (dyn + (bl < 0.0f ? -bl * 0.2f * env : -bl * 0.8f * dyn * envB), 0.0f, 1.15f);
        }

        // Brightness: player low-pass cutoff in harmonics of the note. Brass: around the bell
        // (follows the note only 0.4 octave per octave around C5, as measured on sampled brass).
        const float f0 = pitchToHz (keyF);
        const float bright = std::clamp (sp.brightness, 0.0f, 1.0f) - 0.5f;
        // (Brass v0.7: closes more when soft, 7 * dyn^2 instead of 0.3 + 6.7 * dyn^1.5, with the bell shelf below.)
        float oct = brass ? 7.0f * dynT * dynT : 1.5f + 4.5f * std::pow (dynT, 0.8f);
        oct += 3.0f * bright;
        oct += (brass ? 3.0f * dyn * dyn : 2.0f) * bite * attackEnv; // blat / bite
        oct -= 1.5f * slurE;
        constexpr float kBellRef = 523.25f, kBellTrack = 0.4f;
        const float fBase = brass ? kBellRef * std::exp2 (kBellTrack * std::log2 (f0 / kBellRef)) : f0;
        const float fc = std::clamp (fBase * std::exp2 (oct), 60.0f, 0.45f * sampleRate);
        const float a = 1.0f - std::exp (-kTwoPi * fc * invSr);
        // Brass: a second 12 dB stage that opens with Dynamics, so soft brass loses its top
        // steeply (24 dB / octave) and loud brass is as before.
        const float fc2 = brass ? std::clamp (fc * std::exp2 (-0.2f + 5.2f * dynT * dynT), 60.0f, 0.45f * sampleRate) : 0.0f;
        const float a2s = brass ? 1.0f - std::exp (-kTwoPi * fc2 * invSr) : 1.0f;
        // Brass: the lips make a pulse that narrows as the player blows harder (a flat, bright
        // spectrum at ff), power-normalised so Dynamics' level curve stays in charge.
        // (v0.7: narrower when soft too, 38 % instead of a hollow square, so soft brass has its 2nd harmonic.)
        const float duty = brass ? std::max (0.06f, 0.38f - 0.30f * std::pow (dynT, 1.2f)) : 0.5f;
        const float pulseNorm = brass ? 0.577f / (2.0f * std::sqrt (duty * (1.0f - duty))) : 1.0f;
        const int wave = brass ? WaveSquare : WaveSaw;
        const float drive = brass ? 1.0f + 2.0f * dynT * dynT * (1.0f + 2.0f * bite * attackEnv) : 0.0f;
        const float driveNorm = brass ? 1.0f / softClip (std::min (3.0f, drive)) : 1.0f;

        // Player attack (per player, after its entry delay).
        const float att = std::clamp (sp.attack, 0.0f, 1.0f);
        // Strings: 180 ms .. 12 ms. Brass (v0.7): 150 ms .. 15 ms when loud (Attack 1 = the hardest
        // sampled stab), and much slower when soft (mf ~7x, as sampled brass: -3 dB at ~35 ms at ff,
        // 250-400 ms at p-mf), at most 0.3 s.
        // Strings (v0.8): the bow speaks to about -10 dB first, then the tone swells, both slower
        // when soft (sampled sections at mf: -10 dB at ~90 ms, -3 dB at ~300 ms; pp ~150 / ~450 ms).
        // At full Dynamics both stages are the old single one (v0.7), so marcato stays as it was.
        const float tb = 0.18f * std::exp2 (-3.9f * att);
        const float soft = 1.0f - dyn;
        const float tau = brass ? std::min (0.3f, 0.15f * std::exp2 (-3.3f * att) * (1.0f + 40.0f * std::pow (1.0f - dyn, 2.2f)))
                                : tb * (1.0f + kSwellSoft * std::pow (soft, 0.86f));
        const float attCoef = 1.0f - std::exp (-dt / tau);
        // Brass: the first third of the level arrives at the loud speed, the rest at the soft one
        // (sampled soft brass is -10 dB within ~50 ms, then creeps up over 300-400 ms).
        const float attCoefFast = brass ? 1.0f - std::exp (-dt / std::min (tau, 0.3f * std::exp2 (-3.3f * att)))
                                        : 1.0f - std::exp (-dt / (tb * (1.0f + kSpeakSoft * std::pow (soft, 0.9f))));
        if (! brass)
        {
            // The scrape lasts while the string is still catching: short on a quick, hard stroke,
            // ~150 ms on a slow one.
            const float speakTau = tb * (1.0f + kSpeakSoft * std::pow (soft, 0.9f));
            scrapeEnv *= std::exp (-dt / std::clamp (0.35f * speakTau, 0.012f, 0.05f));
            scrapeRise *= std::exp (-dt / 0.008f);
        }
        const float sfz = brass ? std::max (0.0f, att - 0.7f) / 0.3f * 0.6f * dyn : 0.0f;
        // Brass held notes lean in and settle: about +2.5 dB around 0.35 s when soft, back by ~1.5 s
        // (all the sampled brass pads), nothing at full Dynamics.
        const float lean = brass ? 0.5f * (1.0f - dyn) : 0.0f;

        // Vibrato (cents) and its fade-in.
        const float vd = std::clamp (sp.vibDepth, 0.0f, 1.0f) * (brass ? 14.0f : 28.0f) * (0.55f + 0.45f * dyn);
        const float vdelay = std::max (0.0f, sp.vibDelay);
        const float fade = vdelay <= 0.0f ? 1.0f : std::clamp ((t - 0.3f * vdelay) / vdelay, 0.0f, 1.0f);
        const float vrate = 4.0f + 3.0f * std::clamp (sp.vibRate, 0.0f, 1.0f);
        const float into = std::clamp (sp.intonation, 0.0f, 1.0f);
        const float scoopCents = brass ? -300.0f * std::clamp (sp.scoop, 0.0f, 1.0f) : 0.0f;
        const float scoopTau = (0.03f + 0.05f * (1.0f - dyn)) / 3.0f;

        // Seating (control rate, so Width / Position can be modulated): equal power.
        const float width = std::clamp (sp.width, 0.0f, 1.0f), pos = std::clamp (sp.position, -1.0f, 1.0f);
        auto panGainsEP = [] (float pan, float& l, float& r) {
            const float ang = (std::clamp (pan, -1.0f, 1.0f) + 1.0f) * (kPi * 0.25f);
            l = std::cos (ang);
            r = std::sin (ang);
        };
        float npL, npR;
        panGainsEP (pos, npL, npR);

        float dryL[kBlock] {}, dryR[kBlock] {};
        const float norm = 1.0f / std::sqrt ((float) np);

        // Pitch of every player for this block.
        float incs[sectiondsp::kMaxPlayers] {};
        for (int k = 0; k < np; ++k)
        {
            auto& pl = player[k];
            const float tp = t - pl.delay;
            // Pitch for this block.
            pl.vibPh = wrap01 (pl.vibPh + vrate * pl.vibRate * dt);
            pl.driftPh = wrap01 (pl.driftPh + pl.driftRate * dt);
            float cents = into * (7.5f * pl.detune + 3.0f * SineTable::get() (pl.driftPh));
            cents += vd * pl.vibDepth * fade * SineTable::get() (pl.vibPh);
            if (scoopCents < 0.0f && tp >= 0.0f)
                cents += scoopCents * std::exp (-tp / scoopTau);
            incs[k] = std::min (f0 * std::exp2 (cents * (1.0f / 1200.0f)) * invSr, 0.45f);
        }

        // Oscillators, low-passes and the lips' saturation, four players at a time.
        float tone[sectiondsp::kMaxPlayers + 3][kBlock];
        for (int g4 = 0; g4 < np; g4 += 4)
            renderPlayers (g4, std::min (4, np - g4), n, incs, wave, duty, pulseNorm, a, a2s, brass, drive, driveNorm, tone);

        // Level, seat and (strings) the late copy, player by player.
        for (int k = 0; k < np; ++k)
        {
            auto& pl = player[k];
            const float tp = t - pl.delay;
            // Level: rises after the entry delay, sforzando overshoot on hard brass.
            const float amp0 = pl.amp;
            if (tp >= 0.0f)
            {
                const float target = 1.0f + sfz * std::exp (-tp / 0.25f)
                                     + lean * 1.9f * (1.0f - std::exp (-tp / 0.2f)) * std::exp (-tp / 0.8f);
                pl.amp += (target - pl.amp) * (pl.amp < 0.32f ? attCoefFast : attCoef);
            }
            float g = amp0 * norm, gStep = (pl.amp - amp0) * norm / (float) n;
            float gl, gr;
            panGainsEP (pos + width * 0.85f * pl.seat, gl, gr);
            // Strings: the player reaches the far channel a little later (spaced microphones),
            // gliding to the new delay over the block when Width moves.
            const float tauNew = brass ? 0.0f : std::min (width * wd->lag[k] * sampleRate, (float) kRingMax);
            const float tau0 = wd->tau[k] < 0.0f ? tauNew : wd->tau[k];
            float tauS = tau0;
            const float tauStep = (tauNew - tau0) / (float) n;
            wd->tau[k] = tauNew;
            // (gains of the direct and the late copy into each channel)
            const bool lateLeft = wd->lagLeft[k];
            const float gLd = lateLeft ? 0.0f : gl, gLl = lateLeft ? gl : 0.0f;
            const float gRd = lateLeft ? gr : 0.0f, gRl = lateLeft ? 0.0f : gr;
            int w = wd->w[k];
            float* const ring = wd->ring[k];
            const float* const xs = tone[k];
            if (brass)
                for (int i = 0; i < n; ++i)
                {
                    const float x = xs[i] * g;
                    g += gStep;
                    dryL[i] += x * gl;
                    dryR[i] += x * gr;
                }
            else if (const int ti = (int) tau0; tauStep == 0.0f && ti + 2 + n <= kRingSize)
            {
                // The seat is still: one fixed delay for the block.
                float x[kBlock], late[kBlock];
                for (int i = 0; i < n; ++i)
                    ring[(w + i) & kRingMask] = x[i] = xs[i] * (g + gStep * (float) i);
                const float fr = tau0 - (float) ti;
                float y1 = ring[(w - ti - 1) & kRingMask];
                for (int i = 0; i < n; ++i)
                {
                    const float y0 = ring[(w + i - ti) & kRingMask];
                    late[i] = y0 + fr * (y1 - y0);
                    y1 = y0;
                }
                for (int i = 0; i < n; ++i)
                {
                    dryL[i] += x[i] * gLd + late[i] * gLl;
                    dryR[i] += x[i] * gRd + late[i] * gRl;
                }
                w = (w + n) & kRingMask;
            }
            else
                for (int i = 0; i < n; ++i)
                {
                    const float x = xs[i] * g;
                    g += gStep;
                    ring[w] = x;
                    const int ti = (int) tauS;
                    const float fr = tauS - (float) ti;
                    const float y0 = ring[(w - ti) & kRingMask], y1 = ring[(w - ti - 1) & kRingMask];
                    const float late = y0 + fr * (y1 - y0);
                    w = (w + 1) & kRingMask;
                    tauS += tauStep;
                    dryL[i] += x * gLd + late * gLl;
                    dryR[i] += x * gRd + late * gRl;
                }
            wd->w[k] = w;
        }

        // Brass: the saturated pulse is asymmetric, so block its DC (about 8 Hz). Then the bell's
        // radiation: a bell sends low frequencies out poorly, so everything below its cutoff is
        // about 16 dB down (a low shelf). The brightness then belongs to the bell, not the note:
        // low notes keep their upper harmonics and lose fundamental, as measured on sampled brass.
        if (brass)
        {
            const float cBell = 1.0f - std::exp (-kTwoPi * bellHz (sp.body) * invSr);
            constexpr float kShelf = 0.85f;
            const float rdc = 1.0f - kTwoPi * 8.0f * invSr;
            float* ch[2] = { dryL, dryR };
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < n; ++i)
                {
                    const float x = ch[c][i];
                    const float y = x - dcX[c] + rdc * dcY[c];
                    dcX[c] = x;
                    dcY[c] = y;
                    bellLp[c] += cBell * (y - bellLp[c]);
                    ch[c][i] = y - kShelf * bellLp[c];
                }
        }

        // --- noise: bow / breath around the note ------------------------------------------
        float nz[kBlock] {};
        const float noiseAmt = std::clamp (sp.noise, 0.0f, 1.0f);
        bool anyNoise = false;
        if (noiseAmt > 0.0f)
        {
            const float nf = std::clamp (f0 * (brass ? 3.0f : 2.0f), 150.0f, 0.4f * sampleRate);
            const float g = std::tan (kPi * nf * invSr), kq = brass ? 1.3f : 0.8f;
            const float a1 = 1.0f / (1.0f + g * (g + kq)), a2 = g * a1, a3 = g * a2;
            const float boost = 1.0f + 3.0f * bite * attackEnv + (brass ? -0.5f * slurE : 1.5f * slurEnv);
            const float avgAmp = player[0].amp;
            float lvl = noiseAmt * 0.35f * (0.2f + 0.8f * dyn) * boost * std::min (1.0f, avgAmp + attackEnv * 0.5f);
            // Strings: the scrape before the string speaks, not tied to the tone's level (so it
            // stands out more when soft, where the tone comes slowly). Sampled sections: 6-8 dB
            // more noise in the first 120 ms than in the sustain at mf, 13-20 dB at pp.
            if (! brass)
                lvl += noiseAmt * 0.35f * kScrape * (1.0f + 0.5f * dyn) * scrape;
            const float air = brass ? 0.12f : 0.12f + 0.5f * scrape; // the scrape is broader than the held bow noise
            for (int i = 0; i < n; ++i)
            {
                const float x = rng.bi();
                const float v3 = x - nsv.ic2;
                const float v1 = a1 * nsv.ic1 + a2 * v3;
                const float v2 = nsv.ic2 + a2 * nsv.ic1 + a3 * v3;
                nsv.ic1 = 2.0f * v1 - nsv.ic1;
                nsv.ic2 = 2.0f * v2 - nsv.ic2;
                // band around the note plus a little air above it
                nz[i] = (v1 * 0.8f + (x - kq * v1 - v2) * air) * lvl;
            }
            anyNoise = true;
        }

        // --- body / bell -----------------------------------------------------------------
        const float mix = std::clamp (sp.bodyMix, 0.0f, 1.0f);
        // (v0.7 brass: +3.5 dB, making up for the energy the bell shelf takes out of the low end.)
        const float kOut = brass ? 3.0f : 2.0f;
        // Strings: the two sides' bodies differ a little with Width (the room is not symmetric).
        if (! brass)
            for (int k = 0; k < peaks; ++k)
            {
                const float d = width * kBodySpread * ((k & 1) ? -1.0f : 1.0f); // alternate peaks lean left / right
                wd->gk[0][k] = gk[k] * (1.0f + d);
                wd->gk[1][k] = gk[k] * (1.0f - d);
            }
        float pkP = 0.0f, pkB = 0.0f, pkN = 0.0f;
        float lvl = lv0;
        const float lvStep = (lv1 - lv0) / (float) n;
        float xb[2][kBlock], bodyOut[2][kBlock];
        for (int i = 0; i < n; ++i)
        {
            xb[0][i] = dryL[i] + nz[i] * npL;
            xb[1][i] = dryR[i] + nz[i] * npR;
        }
        for (int ch = 0; ch < 2; ++ch)
        {
            const float* gch = brass ? gk : wd->gk[ch];
            for (int i = 0; i < n; ++i)
                bodyOut[ch][i] = direct * xb[ch][i];
            if (mix > 0.0f)
            {
                if (peaks > 8)
                    resonate<4> (ch, gch, xb[ch], bodyOut[ch], n);
                else
                    resonate<2> (ch, gch, xb[ch], bodyOut[ch], n);
            }
        }
        for (int i = 0; i < n; ++i)
        {
            float y[2];
            for (int ch = 0; ch < 2; ++ch)
            {
                const float body = bodyOut[ch][i] * bodyNorm;
                y[ch] = (xb[ch][i] + mix * (body - xb[ch][i])) * lvl * kOut;
                if (meter != nullptr)
                    pkB = std::max (pkB, std::abs (body * mix * lvl * kOut));
            }
            lvl += lvStep;
            outL[i] += y[0] * p.volume;
            outR[i] += y[1] * p.volume;
            modOut[i] = 0.5f * (y[0] + y[1]);
            if (meter != nullptr)
            {
                pkP = std::max (pkP, std::abs (0.5f * (dryL[i] + dryR[i])) * lvl * kOut);
                pkN = std::max (pkN, std::abs (nz[i]) * lvl * kOut);
            }
        }
        if (meter != nullptr)
        {
            const float v = std::abs (p.volume);
            meter[0] = pkP * v;
            meter[1] = pkB * v;
            meter[2] = 0.0f;
            meter[3] = anyNoise ? pkN * v : 0.0f;
        }
        tNote = std::min (tNote + n, 1 << 30);
    }

private:
    void clearBody() noexcept
    {
        for (int c = 0; c < 2; ++c)
            for (int k = 0; k < sectiondsp::kMaxPeaks; ++k)
                bpS1[c][k] = bpS2[c][k] = 0.0f;
    }

    // 4 * G resonators of one side over the block, added to out.
    template <int G>
    void resonate (int ch, const float* gains, const float* in, float* out, int n) noexcept
    {
        f4 s1[G], s2[G], b[G], a1[G], a2[G], gg[G];
        for (int j = 0; j < G; ++j)
        {
            s1[j] = f4::load (bpS1[ch] + 4 * j);
            s2[j] = f4::load (bpS2[ch] + 4 * j);
            b[j] = f4::load (b0 + 4 * j);
            a1[j] = f4::load (a1c + 4 * j);
            a2[j] = f4::load (a2c + 4 * j);
            gg[j] = f4::load (gains + 4 * j);
        }
        for (int i = 0; i < n; ++i)
        {
            const f4 x (in[i]);
            f4 sum (0.0f);
            for (int j = 0; j < G; ++j)
            {
                const f4 bx = b[j] * x, v = bx + s1[j];
                s1[j] = s2[j] - a1[j] * v;
                s2[j] = f4 (0.0f) - bx - a2[j] * v;
                sum += gg[j] * v;
            }
            out[i] += sum4 (sum);
        }
        for (int j = 0; j < G; ++j)
        {
            s1[j].store (bpS1[ch] + 4 * j);
            s2[j].store (bpS2[ch] + 4 * j);
        }
    }

    // Oscillator -> 12 dB low-pass (-> second stage -> saturation for brass) of players
    // first .. first + lanes - 1, into tone[player][sample].
    void renderPlayers (int first, int lanes, int n, const float* incs, int wave, float duty, float pulseNorm,
                        float a, float a2s, bool brass, float drive, float driveNorm,
                        float (*tone)[kBlock]) noexcept
    {
        BlepOscillator* lane[4] {};
        float in[4] {}, st[4][4] {};
        for (int k = 0; k < lanes; ++k)
        {
            auto& pl = player[first + k];
            lane[k] = &pl.osc;
            in[k] = incs[first + k];
            st[0][k] = pl.lp1[0];
            st[1][k] = pl.lp2[0];
            st[2][k] = pl.lp1[1];
            st[3][k] = pl.lp2[1];
        }
        BlepBank<f4> q;
        q.load (lane, lanes);
        f4 buf[kBlock];
        const f4 inc = f4::load (in);
        q.run (wave, duty, n, true, [&] (int) { return inc; }, buf);
        q.store (lane, lanes);
        f4 s1 = f4::load (st[0]), s2 = f4::load (st[1]), s3 = f4::load (st[2]), s4 = f4::load (st[3]);
        const f4 ca (a), ca2 (a2s), pn (pulseNorm), dr (drive), dn (driveNorm);
        for (int i = 0; i < n; ++i)
        {
            s1 += ca * (buf[i] * pn - s1);
            s2 += ca * (s1 - s2);
            f4 x = s2;
            if (brass) // second stage (closes the top when soft), then the lips' saturation
            {
                s3 += ca2 * (s2 - s3);
                s4 += ca2 * (s3 - s4);
                x = softClip4 (s4 * dr) * dn;
            }
            float out[4];
            x.store (out);
            for (int k = 0; k < 4; ++k)
                tone[first + k][i] = out[k];
        }
        s1.store (st[0]);
        s2.store (st[1]);
        s3.store (st[2]);
        s4.store (st[3]);
        for (int k = 0; k < lanes; ++k)
        {
            auto& pl = player[first + k];
            pl.lp1[0] = st[0][k];
            pl.lp2[0] = st[1][k];
            pl.lp1[1] = st[2][k];
            pl.lp2[1] = st[3][k];
        }
    }

    struct Player
    {
        BlepOscillator osc;
        float detune = 0.0f, driftRate = 0.1f, driftPh = 0.0f, vibRate = 1.0f, vibDepth = 1.0f, vibPh = 0.0f;
        float delay = 0.0f, seat = 0.0f, amp = 0.0f;
        float lp1[2] {}, lp2[2] {};
    };
    struct NoiseSvf
    {
        float ic1 = 0.0f, ic2 = 0.0f;
    };

    float sampleRate = 48000.0f;
    Player player[sectiondsp::kMaxPlayers];
    float bpS1[2][sectiondsp::kMaxPeaks] {}, bpS2[2][sectiondsp::kMaxPeaks] {}; // body states per side
    float b0[sectiondsp::kMaxPeaks] {}, a1c[sectiondsp::kMaxPeaks] {}, a2c[sectiondsp::kMaxPeaks] {}, gk[sectiondsp::kMaxPeaks] {};
    int peaks = 0, loadedBody = -1, lastPlayers = 0;
    float direct = 1.0f, bodyNorm = 1.0f;
    NoiseSvf nsv;
    float dcX[2] {}, dcY[2] {}, bellLp[2] {};
    int tNote = 0;
    bool fresh = true;
    float dynSm = -1.0f, attackEnv = 0.0f, slurEnv = 0.0f, slurT = -1.0f, scrapeEnv = 0.0f, scrapeRise = 0.0f;
    Rng rng;
    // Strings width state, outside the object (allocated with it, on the message thread) so a
    // Voice keeps its size and layout: the other engines' benchmarks stay where they were.
    struct WidthState
    {
        float ring[sectiondsp::kMaxPlayers][kRingSize] {}; // each player's late copy
        float lag[sectiondsp::kMaxPlayers] {};             // far-channel delay at Width 1 (s)
        float tau[sectiondsp::kMaxPlayers] {};             // current delay (samples), -1 = not set yet
        bool lagLeft[sectiondsp::kMaxPlayers] {};          // which channel hears it later
        int w[sectiondsp::kMaxPlayers] {};
        float gk[2][sectiondsp::kMaxPeaks] {};             // left / right body peak gains
    };
    std::unique_ptr<WidthState> wd;

    // Each player's own values, seeded from the key: a chord always sounds the same.
    void seatPlayers (float keyF, int np, const SectionParams& sp) noexcept
    {
        Rng r;
        r.seed (0x9E3779B9u ^ (uint32_t) ((int) std::lround (keyF) + 1000) * 2654435761u);
        float minDelay = 1.0e9f;
        const float loose = std::clamp (sp.looseness, 0.0f, 1.0f) * 0.04f;
        // Seats: spread evenly over the width, in a shuffled order (tuning and seat unrelated).
        int seat[sectiondsp::kMaxPlayers];
        for (int k = 0; k < np; ++k)
            seat[k] = k;
        for (int k = np - 1; k > 0; --k)
            std::swap (seat[k], seat[(int) (r.uni() * (float) (k + 1)) % (k + 1)]);
        for (int k = 0; k < np; ++k)
        {
            auto& pl = player[k];
            // Detunes spread across -1..1 (evenly, then jittered) so even few players differ.
            pl.detune = np == 1 ? 0.0f : std::clamp ((2.0f * ((float) k + 0.5f) / (float) np - 1.0f) + 0.25f * r.bi(), -1.0f, 1.0f);
            pl.driftRate = 0.05f + 0.15f * r.uni();
            pl.driftPh = r.uni();
            pl.vibRate = 1.0f + 0.08f * r.bi();
            pl.vibDepth = 0.7f + 0.6f * r.uni();
            pl.vibPh = r.uni();
            pl.delay = loose * r.uni();
            minDelay = std::min (minDelay, pl.delay);
            pl.seat = np == 1 ? 0.0f : 2.0f * (float) seat[k] / (float) (np - 1) - 1.0f;
            if (fresh || k >= lastPlayers)
                pl.amp = 0.0f;
        }
        for (int k = 0; k < np; ++k)
            player[k].delay -= minDelay; // the first player starts at once
        // Strings width: inter-channel delay from the seat plus a little scatter (its own
        // generator, so the other values are as before).
        Rng q;
        q.seed (0x51ED270Bu ^ (uint32_t) ((int) std::lround (keyF) + 1000) * 2246822519u);
        for (int k = 0; k < np; ++k)
        {
            auto& pl = player[k];
            const float lag = kLagSeat * pl.seat + kLagScatter * q.bi();
            wd->lag[k] = std::abs (lag);
            wd->lagLeft[k] = lag > 0.0f; // seated right: the left microphone hears it later
        }
        lastPlayers = np;
        fresh = false;
    }

    // Where each bell starts to radiate well (the low shelf's corner).
    static float bellHz (int body) noexcept
    {
        switch (body)
        {
            case SectionBodyTrumpet: return 1100.0f;
            case SectionBodyTrombone: return 650.0f;
            case SectionBodyHorn: return 900.0f;
            case SectionBodyMuted: return 1400.0f;
            default: return 800.0f;
        }
    }

    void loadBody (int bodyIndex) noexcept
    {
        const auto& shape = sectiondsp::Bodies::get().shape (bodyIndex);
        peaks = shape.count;
        direct = shape.direct;
        bodyNorm = shape.norm;
        for (int k = 0; k < peaks; ++k)
        {
            const auto& pk = shape.peak[k];
            const float w = kTwoPi * std::min (pk.hz, 0.45f * sampleRate) / sampleRate;
            const float alpha = std::sin (w) / (2.0f * pk.q);
            const float a0 = 1.0f + alpha;
            b0[k] = alpha / a0;
            a1c[k] = -2.0f * std::cos (w) / a0;
            a2c[k] = (1.0f - alpha) / a0;
            gk[k] = std::pow (10.0f, pk.db / 20.0f);
        }
        loadedBody = bodyIndex;
    }
};
} // namespace cs
