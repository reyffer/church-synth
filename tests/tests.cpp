// Sanity tests for the DSP core. Plain asserts, no framework.
// Run: ./cs_tests  (exit code 0 = pass)

#include "Patches.h"
#include "dsp/SynthCore.h"
#include "dsp/WavetableEngine.h"
#include "dsp/OrganEngine.h"
#include "dsp/fx/Effects.h"
#include "dsp/ModMatrix.h"
#include "dsp/ModSources.h"
#include "dsp/fx/FxHost.h"
#include "dsp/SeqArp.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>
#include <tuple>
#include <string>

using namespace cs;

static int failures = 0;
#define CHECK(cond, msg)                                         \
    do {                                                         \
        if (! (cond)) {                                          \
            std::printf ("FAIL: %s  (%s:%d)\n", msg, __FILE__, __LINE__); \
            ++failures;                                          \
        }                                                        \
    } while (0)

struct Stats
{
    float peak = 0, rms = 0, dc = 0;
    bool finite = true;
};

static Stats renderStats (SynthCore& s, int frames, int block = 128)
{
    std::vector<float> l ((size_t) block), r ((size_t) block);
    Stats st;
    double sum2 = 0, sum = 0;
    for (int pos = 0; pos < frames; pos += block)
    {
        const int n = std::min (block, frames - pos);
        s.render (l.data(), r.data(), n);
        for (int i = 0; i < n; ++i)
        {
            if (! std::isfinite (l[(size_t) i]) || ! std::isfinite (r[(size_t) i]))
                st.finite = false;
            st.peak = std::max ({ st.peak, std::abs (l[(size_t) i]), std::abs (r[(size_t) i]) });
            sum2 += l[(size_t) i] * l[(size_t) i];
            sum += l[(size_t) i];
        }
    }
    st.rms = (float) std::sqrt (sum2 / frames);
    st.dc = (float) (sum / frames);
    return st;
}

static void testOscillatorsBoundedAndCentred()
{
    for (int w = 0; w < WaveCount; ++w)
        for (float width : { 0.1f, 0.5f, 0.9f })
            for (int note : { 24, 60, 96, 120 })
            {
                auto sPtr = std::make_unique<SynthCore>();
                SynthCore& s = *sPtr;
                s.setSampleRate (48000.0f);
                s.params.engine[0].osc[0].wave = w;
                s.params.engine[0].osc[0].width = width;
                s.params.filter[0].on = false;
                s.noteOn (note, 1.0f);
                renderStats (s, 2400); // skip attack
                const auto st = renderStats (s, 48000);
                char msg[128];
                std::snprintf (msg, sizeof msg, "osc wave %d width %.1f note %d", w, width, note);
                CHECK (st.finite, msg);
                CHECK (st.peak < 0.6f, msg);   // 1 voice * 0.25 gain * 0.8 master * ~1.2 overshoot
                CHECK (st.rms > 0.02f, msg);   // actually makes sound
                CHECK (std::abs (st.dc) < 0.02f, msg);
            }
}

static void testFiltersStable()
{
    for (int mode = 0; mode < ClassicModeCount; ++mode)
        for (float reso : { 0.0f, 0.7f, 1.0f })
            for (bool analog : { false, true })
            {
                auto sPtr = std::make_unique<SynthCore>();
                SynthCore& s = *sPtr;
                s.setSampleRate (48000.0f);
                auto& f = s.params.filter[0];
                f.mode = mode;
                f.reso = reso;
                f.analog = analog;
                f.drive = 0.5f;
                s.noteOn (48, 1.0f);
                // Sweep cutoff across the whole range while rendering.
                Stats worst;
                for (int k = 0; k < 40; ++k)
                {
                    f.cutoff = 20.0f * std::pow (1000.0f, (float) k / 39.0f);
                    const auto st = renderStats (s, 1200);
                    worst.finite = worst.finite && st.finite;
                    worst.peak = std::max (worst.peak, st.peak);
                }
                char msg[128];
                std::snprintf (msg, sizeof msg, "filter mode %d reso %.1f analog %d", mode, reso, (int) analog);
                CHECK (worst.finite, msg);
                CHECK (worst.peak < 4.0f, msg);
            }
}

static void testPolyphonyLimitAndRelease()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params.maxVoices = 8;
    s.params.ampEnv.release = 0.05f;
    for (int n = 0; n < 20; ++n)
    {
        s.noteOn (40 + n, 0.8f);
        renderStats (s, 256);
    }
    CHECK (s.activeVoiceCount() <= 8, "never more than maxVoices active");
    for (int n = 0; n < 20; ++n)
        s.noteOff (40 + n);
    renderStats (s, 48000);
    CHECK (s.activeVoiceCount() == 0, "all voices free after release");
}

static void testStealIsRespectedOnQuickRelease()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params.maxVoices = 1;
    s.params.voicing = VoicingPolyRotate;
    s.params.ampEnv.release = 0.02f;
    s.noteOn (60, 1.0f);
    renderStats (s, 4800);
    s.noteOn (64, 1.0f); // steals voice 0
    s.noteOff (64);      // released before the steal fade finished
    renderStats (s, 48000);
    CHECK (s.activeVoiceCount() == 0, "stolen note released during fade does not hang");
}

static void testSustainPedal()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params.ampEnv.release = 0.05f;
    s.setSustain (true);
    s.noteOn (60, 1.0f);
    renderStats (s, 480);
    s.noteOff (60);
    renderStats (s, 24000);
    CHECK (s.activeVoiceCount() == 1, "sustain holds the note");
    s.setSustain (false);
    renderStats (s, 24000);
    CHECK (s.activeVoiceCount() == 0, "pedal up releases");
}

static void testMonoLegato()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params.voicing = VoicingMonoLegato;
    s.params.ampEnv.release = 0.05f;
    s.noteOn (60, 1.0f);
    s.noteOn (67, 1.0f);
    renderStats (s, 4800);
    CHECK (s.activeVoiceCount() == 1, "mono uses one voice");
    s.noteOff (67);
    renderStats (s, 4800);
    CHECK (s.activeVoiceCount() == 1, "falls back to held note");
    s.noteOff (60);
    renderStats (s, 48000);
    CHECK (s.activeVoiceCount() == 0, "mono releases");
}

// Regression: a legato note with a different velocity used to step the amp gain
// at once (a click on mono basses). The gain is now smoothed per sample.
static void testLegatoVelocityNoClick()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    auto& p = s.params;
    p.voicing = VoicingMonoLegato;
    p.glide = 0.04f;
    p.glideLegato = true;
    p.engine[0].osc[0].wave = WaveSine;
    p.engine[0].osc[0].volume = 0.9f;
    p.engine[0].osc[1].volume = 0.0f;
    p.engine[0].osc[2].volume = 0.0f;
    p.engine[0].volume = 1.0f;
    p.filter[0].on = false;
    p.ampVelocity = 1.0f;
    std::vector<float> l (48000), r (48000);
    s.noteOn (36, 0.4f);
    s.render (l.data(), r.data(), 9600);
    s.noteOn (43, 1.0f); // legato, much louder
    s.render (l.data() + 9600, r.data() + 9600, 9600);
    auto worst = [&] (int a, int b) {
        float m = 0.0f;
        for (int i = a; i < b; ++i)
            m = std::max (m, std::abs (l[(size_t) i + 1] - l[(size_t) i]));
        return m;
    };
    const float steady = worst (16000, 19000);
    const float change = worst (9400, 10400);
    CHECK (change < steady * 1.5f, "legato velocity change is smooth"); // a step would jump ~0.5
}

// Sound LEDs: metering reports each part, and never changes the audio.
static void testMetersAndDots()
{
    auto render = [] (bool metering, std::vector<float>& out, float* meters, float* envPos) {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params = patches::pad();
        auto& p = s.params;
        p.engine[0].osc[0].volume = 0.8f;
        p.engine[0].osc[1].volume = 0.0f;
        p.engine[0].osc[2].volume = 0.05f; // quiet
        p.engine[0].noiseVolume = 0.0f;
        p.ampEnv.attack = 0.1f;
        p.ampEnv.decay = 0.2f;
        p.ampEnv.sustain = 0.5f;
        p.ampEnv.release = 0.3f;
        s.uiActive.store (metering);
        std::vector<float> l (48000), r (48000);
        s.noteOn (60, 0.8f);
        s.render (l.data(), r.data(), 2400); // 50 ms: in the attack
        for (const auto& u : s.uiVoice)
            if (u.age.load() >= 0)
                envPos[0] = u.env[0].load();
        for (int m = 0; m < NumMeters; ++m)
            meters[m] = s.uiMeter[m].exchange (0.0f);
        s.render (l.data() + 2400, r.data() + 2400, 24000); // 0.55 s: sustain
        for (const auto& u : s.uiVoice)
            if (u.age.load() >= 0)
                envPos[1] = u.env[0].load();
        s.noteOff (60);
        s.render (l.data() + 26400, r.data() + 26400, 4800); // 0.1 s into the release
        for (const auto& u : s.uiVoice)
            if (u.age.load() >= 0)
                envPos[2] = u.env[0].load();
        out = l;
    };
    std::vector<float> a, b;
    float m[NumMeters] {}, mOff[NumMeters] {}, pos[3] { -9.0f, -9.0f, -9.0f }, posOff[3] {};
    render (true, a, m, pos);
    render (false, b, mOff, posOff);
    CHECK (a == b, "metering doesn't change the audio");
    CHECK (m[MeterE1Osc1] > 0.01f, "Osc 1 meter lights");
    CHECK (m[MeterE1Osc3] > 0.0f && m[MeterE1Osc3] < m[MeterE1Osc1] * 0.2f, "quiet Osc 3 meter is faint");
    CHECK (m[MeterE1Osc2] == 0.0f, "silent Osc 2 meter stays dark");
    CHECK (m[MeterEngine1] > 0.01f, "engine meter lights");
    CHECK (mOff[MeterE1Osc1] == 0.0f, "no metering without the editor");
    CHECK (pos[0] >= 0.0f && pos[0] < 1.0f, "env dot in the attack");
    CHECK (pos[1] == 2.5f, "env dot at the sustain");
    CHECK (pos[2] >= 3.0f && pos[2] < 4.0f, "env dot in the release");
}

static void testHeavyPatchSane()
{
    for (auto p : { patches::pad(), patches::supersaw(), patches::worstCase() })
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (44100.0f);
        s.params = p;
        for (int n : { 48, 55, 60, 64, 67, 71, 74, 79 })
            s.noteOn (n, 0.9f);
        const auto st = renderStats (s, 44100 * 2);
        CHECK (st.finite, "heavy patch finite");
        CHECK (st.peak < 2.0f, "heavy patch level sane");
        CHECK (st.rms > 0.01f, "heavy patch audible");
    }
}

// Regression: drive used to jump +3 dB at the first touch, then get quieter.
// Since feedback round 2 it gets a few dB louder on purpose, smoothly.
static void testDriveLevelIsSmooth()
{
    auto levelDb = [] (float drive) {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.filter[0].mode = LP24;
        s.params.filter[0].cutoff = 3000.0f;
        s.params.filter[0].drive = drive;
        s.noteOn (48, 1.0f);
        renderStats (s, 24000);
        return 20.0f * std::log10 (renderStats (s, 24000).rms);
    };
    const float base = levelDb (0.0f);
    float prev = base;
    for (int i = 1; i <= 50; ++i)
    {
        const float d = (float) i / 50.0f;
        const float lv = levelDb (d);
        CHECK (std::abs (lv - prev) < 0.75f, "drive: no level jumps between neighbouring settings");
        CHECK (lv - base > -1.5f && lv - base < 5.0f, "drive: level rises at most ~5 dB (pushing the filter)");
        prev = lv;
    }
}

// Drive is audible even with the filter closed: harmonics above the cutoff go up.
static void testDriveAddsHarmonics()
{
    auto hfRatioDb = [] (float drive) {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.filter[0].mode = LP12;
        s.params.filter[0].cutoff = 700.0f;
        s.params.filter[0].drive = drive;
        s.params.masterVolume = 0.2f;
        s.noteOn (48, 1.0f);
        std::vector<float> l (48000), r (48000);
        s.render (l.data(), r.data(), 48000);
        const double f0 = 440.0 * std::pow (2.0, (48 - 69) / 12.0);
        double lo = 0.0, hi = 0.0;
        for (int h = 1; h < 40; ++h)
        {
            double re = 0.0, im = 0.0;
            for (int i = 24000; i < 48000; ++i)
            {
                const double ph = 2.0 * 3.14159265358979 * f0 * h * i / 48000.0;
                re += l[(size_t) i] * std::cos (ph);
                im -= l[(size_t) i] * std::sin (ph);
            }
            (h <= 7 ? lo : hi) += re * re + im * im;
        }
        return 10.0 * std::log10 (hi / lo);
    };
    CHECK (hfRatioDb (1.0f) - hfRatioDb (0.0f) > 4.0, "drive: brighter above the cutoff at full drive");
}


// v0.4 effects: Vintage Chorus stays full in mono (its wet doesn't cancel), I + II is
// mono; Super Unison decorrelates the sides above the bass and keeps the bass centred;
// the Reverb's Brightness lifts the tail's highs.
static void testFxV04Character()
{
    auto runFx = [] (int type, std::initializer_list<std::pair<int, float>> knobs, std::vector<float>& l, std::vector<float>& r) {
        auto e = fx::makeEffect (type, 48000.0f);
        float p[fx::kFxParams] {};
        const auto& d = fx::fxInfo (type).defaults;
        for (int k = 0; k < fx::kFxParams; ++k) p[k] = d[(size_t) k];
        for (const auto& kv : knobs) p[kv.first] = kv.second;
        fx::FxContext fc;
        for (size_t i = 0; i < l.size(); i += 256)
            e->process (l.data() + i, r.data() + i, (int) std::min<size_t> (256, l.size() - i), p, false, fc);
    };
    const int n = 48000 * 3;
    Rng rng;
    std::vector<float> noise ((size_t) n);
    for (auto& v : noise) v = 0.3f * rng.bi();
    auto onePoleLp = [] (const std::vector<float>& x, float hz) {
        std::vector<float> y (x.size());
        const float a = 1.0f - std::exp (-2.0f * 3.14159265f * hz / 48000.0f);
        float z = 0.0f;
        for (size_t i = 0; i < x.size(); ++i) y[i] = z += a * (x[i] - z);
        return y;
    };
    auto corr = [] (const std::vector<float>& a, const std::vector<float>& b, size_t from) {
        double ab = 0, aa = 0, bb = 0;
        for (size_t i = from; i < a.size(); ++i) { ab += (double) a[i] * b[i]; aa += (double) a[i] * a[i]; bb += (double) b[i] * b[i]; }
        return ab / std::sqrt (aa * bb + 1e-30);
    };
    {
        // Mode I at 100 % wet: the mono sum still carries the chorus (old sum/difference cancelled it).
        auto l = noise, r = noise;
        runFx (fx::FxVintageChorus, { { 0, 0.0f }, { 4, 1.0f } }, l, r);
        double m = 0, x = 0;
        for (size_t i = 24000; i < l.size(); ++i) { const double s2 = 0.5 * (l[i] + r[i]); m += s2 * s2; x += (double) noise[i] * noise[i]; }
        CHECK (10.0 * std::log10 (m / x) > -12.0, "Vintage Chorus: the wet survives in mono");
        CHECK (corr (l, r, 24000) < 0.9, "Vintage Chorus mode I is stereo");
        auto l2 = noise, r2 = noise;
        runFx (fx::FxVintageChorus, { { 0, 0.9f } }, l2, r2);
        float diff = 0.0f;
        for (size_t i = 0; i < l2.size(); ++i) diff = std::max (diff, std::abs (l2[i] - r2[i]));
        CHECK (diff < 1.0e-6f, "Vintage Chorus I + II is mono");
    }
    {
        auto l = noise, r = noise;
        runFx (fx::FxSuperUnison, { { 6, 1.0f } }, l, r);
        auto lowL = onePoleLp (onePoleLp (l, 80.0f), 80.0f), lowR = onePoleLp (onePoleLp (r, 80.0f), 80.0f);
        std::vector<float> hiL (l.size()), hiR (r.size());
        auto lpL = onePoleLp (l, 1000.0f), lpR = onePoleLp (r, 1000.0f);
        for (size_t i = 0; i < l.size(); ++i) { hiL[i] = l[i] - lpL[i]; hiR[i] = r[i] - lpR[i]; }
        CHECK (std::abs (corr (hiL, hiR, 24000)) < 0.25, "Super Unison: decorrelated sides at full width");
        CHECK (corr (lowL, lowR, 24000) > 0.8, "Super Unison: centred bass");
    }
    {
        auto hfShare = [&] (float bright) {
            std::vector<float> l ((size_t) n, 0.0f), r ((size_t) n, 0.0f);
            for (int i = 0; i < 4800; ++i) l[(size_t) i] = r[(size_t) i] = noise[(size_t) i];
            runFx (fx::FxReverb, { { 7, 1.0f }, { 10, bright } }, l, r);
            auto lp = onePoleLp (l, 3000.0f);
            double hi = 0, lo = 0;
            for (size_t i = 24000; i < l.size(); ++i) { const double h = l[i] - lp[i]; hi += h * h; lo += (double) lp[i] * lp[i]; }
            return 10.0 * std::log10 (hi / lo);
        };
        CHECK (hfShare (1.0f) - hfShare (0.0f) > 3.0, "Reverb: Brightness lifts the tail's highs");
    }
}

// Rotary: on Fast the horn spins at about 6.7 Hz (level wobble on a high tone at that
// rate); Slow is much slower; it ramps between the two instead of jumping.
static void testRotarySpeeds()
{
    auto wobbleHz = [] (float speedKnob, int seconds) {
        auto e = fx::makeEffect (fx::FxRotary, 48000.0f);
        float p[fx::kFxParams] {};
        const auto& d = fx::fxInfo (fx::FxRotary).defaults;
        for (int k = 0; k < fx::kFxParams; ++k) p[k] = d[(size_t) k];
        p[0] = speedKnob;
        const int n = 48000 * seconds;
        std::vector<float> l ((size_t) n), r ((size_t) n);
        for (int i = 0; i < n; ++i) l[(size_t) i] = r[(size_t) i] = 0.3f * std::sin (2.0f * 3.14159265f * 3000.0f * (float) i / 48000.0f);
        fx::FxContext fc;
        for (int i = 0; i < n; i += 256) e->process (l.data() + i, r.data() + i, 256, p, false, fc);
        // envelope of the left channel, last 2 s, in 5 ms frames; find the strongest wobble rate
        std::vector<float> env;
        for (int i = n - 96000; i + 240 <= n; i += 240)
        {
            double s2 = 0.0;
            for (int k = 0; k < 240; ++k) s2 += l[(size_t) (i + k)] * l[(size_t) (i + k)];
            env.push_back ((float) std::sqrt (s2 / 240.0));
        }
        float mean = 0.0f;
        for (float v : env) mean += v;
        mean /= (float) env.size();
        float bestHz = 0.0f, best = 0.0f;
        for (float hz = 0.25f; hz < 12.0f; hz += 0.05f)
        {
            double re = 0.0, im = 0.0;
            for (size_t k = 0; k < env.size(); ++k)
            {
                const double ph = 2.0 * 3.14159265 * hz * (double) k * 0.005;
                re += (env[k] - mean) * std::cos (ph);
                im += (env[k] - mean) * std::sin (ph);
            }
            const float m = (float) (re * re + im * im);
            if (m > best) { best = m; bestHz = hz; }
        }
        return bestHz;
    };
    const float fast = wobbleHz (1.0f, 4), slow = wobbleHz (0.0f, 6);
    CHECK (fast > 5.5f && fast < 8.0f, "rotary: fast horn about 6-7 Hz");
    CHECK (slow > 0.4f && slow < 1.4f, "rotary: slow horn below 1.5 Hz");
}


// Sequencer Generate: pitches stay in the scale, the first step plays the root,
// density changes how busy it is, and a new seed gives a new pattern.
static void testSeqGenerate()
{
    SeqParams sp;
    sp.scale = 10; // Major Pentatonic
    SeqGenerateSettings g;
    int onSparse = 0, onBusy = 0, differs = 0;
    for (uint32_t seed = 1; seed < 40; ++seed)
    {
        SeqPattern pat;
        g.density = 0.3f;
        seqGenerate (pat, sp, seed, g);
        CHECK (pat.steps[0].on && pat.steps[0].pitch == 0, "generate: first step is the root");
        for (const auto& st : pat.steps)
        {
            CHECK (kSeqScales[10].weights[(size_t) (st.pitch % 12)] > 0.0f, "generate: pitches in the scale");
            CHECK (st.pitch >= 0 && st.pitch <= 12 && std::abs (st.octave) <= 1, "generate: ranges");
            onSparse += st.on ? 1 : 0;
        }
        SeqPattern busy, other;
        g.density = 0.9f;
        seqGenerate (busy, sp, seed, g);
        seqGenerate (other, sp, seed + 100, g);
        for (int c = 0; c < kSeqSteps; ++c)
        {
            onBusy += busy.steps[(size_t) c].on ? 1 : 0;
            differs += busy.steps[(size_t) c].pitch != other.steps[(size_t) c].pitch ? 1 : 0;
        }
    }
    CHECK (onBusy > onSparse + 100, "generate: density matters");
    CHECK (differs > 200, "generate: new seed, new pattern");
}


// A 0 ms attack is instant (no ramp); width 0 and the mono check fold to mono.
static void testInstantAttackAndWidth()
{
    auto firstRms = [] (float attack) {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.ampEnv.attack = attack;
        s.params.masterVolume = 0.25f;
        s.noteOn (60, 1.0f);
        std::vector<float> l (48), r (48);
        s.render (l.data(), r.data(), 48);
        double e = 0.0;
        for (int i = 0; i < 24; ++i) e += l[(size_t) i] * l[(size_t) i];
        return std::sqrt (e / 24.0);
    };
    CHECK (firstRms (0.0f) > 3.0 * firstRms (0.002f), "attack 0: full level from the start");

    auto sideRatio = [] (float width, bool mono) {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.engine[0].unisonOn = true;
        s.params.engine[0].unisonVoices = 4;
        s.params.masterVolume = 0.25f;
        s.params.masterWidth = width;
        s.monoCheck.store (mono);
        s.noteOn (60, 1.0f);
        std::vector<float> l (9600), r (9600);
        s.render (l.data(), r.data(), 9600);
        double side = 0.0, all = 0.0;
        for (size_t i = 4800; i < l.size(); ++i)
        {
            side += (l[i] - r[i]) * (l[i] - r[i]);
            all += l[i] * l[i] + r[i] * r[i];
        }
        return side / all;
    };
    CHECK (sideRatio (1.0f, false) > 0.01, "width 1: stereo");
    CHECK (sideRatio (0.0f, false) < 1.0e-9, "width 0: mono");
    CHECK (sideRatio (1.0f, true) < 1.0e-9, "mono check: mono");
}



// Regression (found by the threaded stress test): swapping the noise for a shorter
// one while a looping note plays, with a high Tune, read past the sample's end.
static void testNoiseSwapMidNote()
{
    auto& lib = ContentLibrary::get();
    int longest = 0, shortest = 0;
    size_t lmax = 0, lmin = SIZE_MAX;
    for (int k = 0; k < lib.numFactoryNoises(); ++k)
    {
        const auto len = lib.factoryNoise (k)->length();
        if (len > lmax) { lmax = len; longest = k; }
        if (len < lmin) { lmin = len; shortest = k; }
    }
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    auto& u = s.params.utility;
    u.noise[0].on = true;
    u.noise[0].volume = 0.5f;
    u.noise[0].loop = true;
    u.noise[0].randomPhase = true;
    u.noise[0].sample = lib.factoryNoise (longest);
    s.noteOn (60, 1.0f);
    std::vector<float> l (512), r (512);
    s.render (l.data(), r.data(), 512);
    u.noise[0].sample = lib.factoryNoise (shortest);
    u.noise[0].tune = 36.0f;
    u.noise[0].keytrack = true;
    s.noteOn (108, 1.0f);
    bool finite = true;
    for (int i = 0; i < 200; ++i)
    {
        s.render (l.data(), r.data(), 512);
        for (float v : l) finite = finite && std::isfinite (v);
    }
    CHECK (finite, "noise swap mid-note stays in bounds");
}

// --- Milestone 2 ----------------------------------------------------------

static void testFactoryWavetablesPlay()
{
    auto& lib = ContentLibrary::get();
    for (int t = 0; t < lib.numFactoryWavetables(); ++t)
        for (float pos : { 0.0f, 0.5f, 1.0f })
        {
            auto sPtr = std::make_unique<SynthCore>();
            SynthCore& s = *sPtr;
            s.setSampleRate (48000.0f);
            auto& e = s.params.engine[0];
            e.type = EngineWavetable;
            e.wt.table = lib.factoryWavetable (t);
            e.wt.position = pos;
            s.params.filter[0].on = false;
            s.noteOn (57, 1.0f);
            renderStats (s, 1200);
            const auto st = renderStats (s, 9600);
            char msg[160];
            std::snprintf (msg, sizeof msg, "wavetable %d (%s) pos %.1f", t, lib.wavetableEntry (t).name, pos);
            CHECK (st.finite, msg);
            CHECK (st.rms > 0.005f, msg);
            CHECK (st.peak < 0.6f, msg);
        }
}

// Spectrum check: a high saw from the wavetable must not alias (mip-mapping works).
static void testWavetableNoAliasing()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    auto& e = s.params.engine[0];
    e.type = EngineWavetable;
    e.wt.table = ContentLibrary::get().factoryWavetable (1); // Saw to Square, frame 0 = saw
    e.wt.position = 0.0f;
    e.wt.morph = false;
    s.params.filter[0].on = false;
    s.params.ampVelocity = 0.0f;
    s.noteOn (100, 1.0f); // ~2637 Hz: harmonics above 9 would alias without mip-mapping
    renderStats (s, 4800);
    constexpr int n = 16384;
    std::vector<float> l (n), r (n);
    s.render (l.data(), r.data(), n);
    std::vector<std::complex<double>> b (n);
    for (int i = 0; i < n; ++i)
    {
        const double w = 0.42 - 0.5 * std::cos (2 * 3.141592653589793 * i / n) + 0.08 * std::cos (4 * 3.141592653589793 * i / n);
        b[(size_t) i] = l[(size_t) i] * w;
    }
    content::fft (b, false);
    const double f0 = 440.0 * std::pow (2.0, (100 - 69) / 12.0);
    double peak = 0.0, worstAlias = 0.0;
    for (int k = 1; k < n / 2; ++k)
    {
        const double hz = k * 48000.0 / n, mag = std::abs (b[(size_t) k]);
        peak = std::max (peak, mag);
        const double h = std::round (hz / f0);
        if (std::abs (hz - h * f0) > 80.0 && hz > 100.0 && hz < 16000.0)
            worstAlias = std::max (worstAlias, mag);
    }
    const double db = 20.0 * std::log10 (worstAlias / peak);
    CHECK (db < -45.0, "wavetable aliasing below -45 dB at 2.6 kHz");
}

static void testPhaseTransformAndFoldRanges()
{
    for (int shape = 0; shape < PdCount; ++shape)
        for (int i = 0; i <= 100; ++i)
            for (float a : { 0.0f, 0.3f, 1.0f })
            {
                const float p = WavetableEngine::transformPhase ((float) i / 101.0f, shape, a);
                CHECK (p >= 0.0f && p < 1.0f, "phase transform stays within one cycle");
            }
    for (int shape = 0; shape < FoldCount; ++shape)
        for (int i = -100; i <= 100; ++i)
        {
            const float y = WavetableEngine::fold ((float) i / 100.0f, shape, 1.0f);
            CHECK (std::isfinite (y) && std::abs (y) <= 1.01f, "fold output bounded");
        }
}

static void testAllWavetableFeatures()
{
    auto& lib = ContentLibrary::get();
    for (int fm = 0; fm < FmTypeCount; ++fm)
        for (int rt = 0; rt < RetrigCount; ++rt)
            for (int pd = 0; pd < PdCount; ++pd)
                for (int mw : { (int) ModSine, (int) ModSquare, (int) ModPinkNoise })
                {
                    auto sPtr = std::make_unique<SynthCore>();
                    SynthCore& s = *sPtr;
                    s.setSampleRate (44100.0f);
                    auto& e = s.params.engine[0];
                    e.type = EngineWavetable;
                    e.wt.table = lib.factoryWavetable (pd % lib.numFactoryWavetables());
                    e.wt.position = 0.6f;
                    e.wt.fmType = fm;
                    e.wt.fmAmount = 0.6f;
                    e.wt.pmAmount = 0.5f;
                    e.wt.retrig = rt;
                    e.wt.pdShape = pd;
                    e.wt.pdAmount = 0.5f;
                    e.wt.pdMod = 0.5f;
                    e.wt.foldShape = pd % FoldCount;
                    e.wt.foldAmount = 0.5f;
                    e.wt.foldMod = 0.5f;
                    e.wt.modWave = mw;
                    e.wt.modTuneMode = pd % ModTuneCount;
                    e.wt.modVolume = 0.3f;
                    e.unisonOn = true;
                    e.unisonMode = pd % UnisonModeCount;
                    s.noteOn (40 + pd * 5, 1.0f);
                    const auto st = renderStats (s, 4410);
                    CHECK (st.finite, "wavetable feature combination finite");
                    CHECK (st.peak < 2.0f, "wavetable feature combination bounded");
                }
}

static void testNoisesAndUtility()
{
    auto& lib = ContentLibrary::get();
    for (int k = 0; k < lib.numFactoryNoises(); ++k)
        for (bool loop : { true, false })
        {
            auto sPtr = std::make_unique<SynthCore>();
            SynthCore& s = *sPtr;
            s.setSampleRate (48000.0f);
            s.params.engine[0].on = false;
            auto& u = s.params.utility;
            u.noise[0].sample = lib.factoryNoise (k);
            u.noise[0].volume = 1.0f;
            u.noise[0].loop = loop;
            u.noise[0].length = 0.5f;
            u.noise[0].keytrack = true;
            u.noise[0].filter = (k % 3) - 1.0f;
            u.oscVolume = 0.3f;
            u.oscRoute = k % RouteCount;
            s.noteOn (36 + k, 1.0f);
            const auto st = renderStats (s, 48000 * 3);
            char msg[128];
            std::snprintf (msg, sizeof msg, "noise %d (%s) loop %d", k, lib.noiseEntry (k).name, (int) loop);
            CHECK (st.finite, msg);
            CHECK (st.peak < 1.5f, msg);
            CHECK (st.rms > 0.001f, msg);
        }
}

static void testCrossModBothWays()
{
    auto p = patches::crossMod();
    for (int mode = 0; mode < 3; ++mode)
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params = p;
        s.params.engine[1].modFromEngine = mode >= 1; // mode 2: both directions
        s.params.engine[1].osc[0].fm = 0.5f;
        s.params.engine[0].modFromEngine = mode != 1;
        s.params.engine[1].volume = 0.4f;
        s.noteOn (60, 1.0f);
        s.noteOn (67, 1.0f);
        const auto st = renderStats (s, 48000);
        CHECK (st.finite && st.peak < 2.0f && st.rms > 0.005f, "cross-mod renders");
    }
}

static void testEngineTypeSwitchWhileHeld()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.noteOn (60, 1.0f);
    renderStats (s, 4800);
    s.params.engine[0].type = EngineWavetable;
    s.params.engine[0].wt.table = ContentLibrary::get().factoryWavetable (0);
    const auto st = renderStats (s, 4800);
    CHECK (st.finite && st.rms > 0.01f, "switching engine type on a held note keeps sounding");
    s.params.engine[0].wt.table = nullptr; // content still loading: silent, not a crash
    CHECK (renderStats (s, 4800).finite, "missing wavetable is safe");
}

static void testWavImportSlicing()
{
    std::vector<float> x (2048 * 3 + 100);
    for (size_t i = 0; i < x.size(); ++i)
    {
        const size_t frame = i / 2048;
        x[i] = (float) std::sin (2.0 * 3.141592653589793 * (double) ((frame + 1) * (i % 2048)) / 2048.0);
    }
    auto wt = Wavetable::fromSamples ("test", x.data(), x.size());
    CHECK (wt->getNumFrames() == 3, "WAV import makes one frame per 2048 samples");
    const float* f0 = wt->frame (0, 0);
    double err = 0.0;
    for (int i = 0; i < 2048; ++i)
        err = std::max (err, std::abs ((double) f0[i] - std::sin (2.0 * 3.141592653589793 * i / 2048.0)));
    CHECK (err < 1.0e-3, "imported frame reproduces the source cycle");
}

// --- Milestone 3: modulation ------------------------------------------------

// RMS of consecutive chunks; returns (max - min) in dB across chunks.
static float levelSwingDb (SynthCore& s, int chunks, int chunk)
{
    std::vector<float> l ((size_t) chunk), r ((size_t) chunk);
    float lo = 1.0e9f, hi = -1.0e9f;
    for (int c = 0; c < chunks; ++c)
    {
        s.render (l.data(), r.data(), chunk);
        double e = 0.0;
        for (float v : l) e += v * v;
        const float db = 10.0f * std::log10 ((float) (e / chunk) + 1.0e-12f);
        lo = std::min (lo, db);
        hi = std::max (hi, db);
    }
    return hi - lo;
}

static void addRoute (ModRouting& r, int src, const char* dest, float amount, int sc = -1, float scAmt = 1.0f)
{
    r.routes[r.count++] = { src, findModDest (dest), amount, sc, scAmt };
}

static void testLfoBasics()
{
    LfoParams p;
    p.rate.hz = 2.0f;
    Lfo lfo;
    Rng rng;
    lfo.reset (p, rng);
    int wraps = 0;
    float lo = 1, hi = -1;
    for (int i = 0; i < 48000 / kBlock; ++i)
    {
        lfo.tick (p, 2.0f, kBlock, 48000.0f, rng);
        wraps += lfo.wrapped ? 1 : 0;
        lo = std::min (lo, lfo.value);
        hi = std::max (hi, lfo.value);
    }
    CHECK (wraps >= 1 && wraps <= 3, "2 Hz LFO wraps twice a second");
    CHECK (lo < -0.95f && hi > 0.95f, "bipolar LFO spans -1..1");

    for (int w = 0; w < LfoWaveCount; ++w)
        for (float sym : { 0.1f, 0.5f, 0.9f })
        {
            p.wave = w;
            p.symmetry = sym;
            p.bipolar = false;
            for (int i = 0; i < 2000; ++i)
            {
                lfo.tick (p, 7.0f, kBlock, 48000.0f, rng);
                CHECK (lfo.value >= -1.0e-4f && lfo.value <= 1.0001f, "unipolar LFO stays in 0..1");
            }
        }

    Transport t;
    t.bpm = 120.0;
    RateParams r { 1.0f, true, 7 }; // 1/4
    CHECK (std::abs (rateToHz (r, t) - 2.0f) < 1.0e-4f, "1/4 at 120 BPM = 2 Hz");
    r.div = 12; // 1/8 T
    CHECK (std::abs (rateToHz (r, t) - 6.0f) < 1.0e-3f, "1/8 triplet at 120 BPM = 6 Hz");
}

static void testFunctionsAndPresets()
{
    for (int k = 0; k < kNumFunctionPresets; ++k)
        for (int i = 0; i <= 200; ++i)
        {
            const float v = functionPreset (k).eval ((float) i / 200.0f);
            CHECK (v >= -1.0e-4f && v <= 1.0001f, "function preset stays in 0..1");
        }
    for (int k = 0; k < kNumRemapShapes; ++k)
        CHECK (std::isfinite (remapShape (k).eval (0.37f)), "remap shape evaluates");

    // Envelope mode holds at the sustain point while the gate is on, then finishes.
    FunctionParams fp;
    fp.shape = &functionPreset (8); // Rise & Fall, sustain at point 2 (y = 1)
    fp.mode = FuncEnvelope;
    fp.rate.hz = 4.0f;
    FunctionGen fg;
    fg.reset();
    for (int i = 0; i < 48000 / kBlock; ++i)
        fg.tick (fp, 4.0f, true, kBlock, 48000.0f);
    CHECK (std::abs (fg.value - 1.0f) < 0.02f, "function envelope holds at sustain");
    for (int i = 0; i < 48000 / kBlock; ++i)
        fg.tick (fp, 4.0f, false, kBlock, 48000.0f);
    CHECK (fg.value < 0.02f, "function envelope finishes after release");
}

static void testRandomGenerators()
{
    Rng rng;
    for (int type = 0; type < RandTypeCount; ++type)
    {
        RandomParams rp;
        rp.type = type;
        rp.smooth = 0.5f;
        rp.jitter = 0.5f;
        RandomGen g;
        g.reset (rng);
        float src[NumModSources] {};
        for (int i = 0; i < 6000; ++i)
        {
            src[SrcLfo1] = std::sin ((float) i * 0.01f);
            g.tick (rp, 20.0f, kBlock, 48000.0f, rng, src, i % 8);
            CHECK (std::isfinite (g.value) && g.value >= -1.0001f && g.value <= 1.0001f, "random generator bounded");
        }
    }

    // Turing with flip 0 repeats with the chosen length.
    RandomParams tp;
    tp.type = RandTuring;
    tp.flip = 0.0f;
    tp.length = 5;
    RandomGen tg;
    tg.reset (rng);
    std::vector<float> seq;
    for (int i = 0; i < 4000 && seq.size() < 15; ++i)
    {
        tg.tick (tp, 50.0f, kBlock, 48000.0f, rng, nullptr, 0);
        if (tg.wrapped)
            seq.push_back (tg.value);
    }
    bool repeats = seq.size() >= 15;
    for (size_t i = 5; i < seq.size(); ++i)
        repeats = repeats && std::abs (seq[i] - seq[i - 5]) < 1.0e-6f;
    CHECK (repeats, "Turing at flip 0 loops with its length");

    // Binary probability.
    RandomParams bp;
    bp.type = RandBinary;
    bp.probability = 0.5f;
    bp.bipolar = false;
    RandomGen bg;
    bg.reset (rng);
    int ones = 0, steps = 0;
    for (int i = 0; i < 200000 && steps < 2000; ++i)
    {
        bg.tick (bp, 100.0f, kBlock, 48000.0f, rng, nullptr, 0);
        if (bg.wrapped) { ++steps; ones += bg.value > 0.5f ? 1 : 0; }
    }
    CHECK (steps == 2000 && ones > 850 && ones < 1150, "Binary at 50 % gives about half ones");
}

static void testCombinators()
{
    CombParams c;
    float lag = 0.0f;
    c.amount = 0.5f;
    c.type = CombSum;      CHECK (std::abs (combine (c, 0.2f, 0.4f, lag, 0, 0.001f) - 0.4f) < 1e-5f, "comb sum");
    c.type = CombDiff;     CHECK (std::abs (combine (c, 0.2f, 0.4f, lag, 0, 0.001f) - 0.0f) < 1e-5f, "comb diff");
    c.type = CombMultiply; CHECK (std::abs (combine (c, 0.5f, 0.5f, lag, 0, 0.001f) - 0.375f) < 1e-5f, "comb multiply");
    c.type = CombCrossfade;CHECK (std::abs (combine (c, 0.0f, 1.0f, lag, 0, 0.001f) - 0.5f) < 1e-5f, "comb crossfade");
    c.type = CombThreshold;CHECK (std::abs (combine (c, -0.5f, 0.0f, lag, 0, 0.001f) - 0.0f) < 1e-5f, "comb threshold");
    c.type = CombOffset;   CHECK (std::abs (combine (c, -0.5f, 0.0f, lag, 0, 0.001f) - 0.5f) < 1e-5f, "comb offset");
    c.type = CombDivide;   CHECK (std::isfinite (combine (c, 1.0f, -0.5f, lag, 0, 0.001f)), "comb divide is safe at zero");
    c.type = CombLag;
    lag = 0.0f;
    float v = 0.0f;
    for (int i = 0; i < 100; ++i) v = combine (c, 1.0f, 0.0f, lag, 0, 0.001f);
    CHECK (v > 0.0f && v < 0.5f, "comb lag rises slowly");
    c.type = CombRemap;
    c.remapShape = 7; // Invert
    c.amount = 1.0f;
    CHECK (std::abs (combine (c, 0.6f, 0.0f, lag, 0, 0.001f) + 0.6f) < 0.02f, "comb remap invert");
}

static void testRoutingModulates()
{
    // LFO -> cutoff makes the level move; no route keeps it steady.
    for (bool routed : { false, true })
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.filter[0].mode = LP24;
        s.params.filter[0].cutoff = 600.0f;
        s.params.lfo[0].rate.hz = 3.0f;
        ModRouting r;
        if (routed) addRoute (r, SrcLfo1, "f1_cutoff", 0.4f);
        s.setRouting (r);
        s.noteOn (48, 1.0f);
        renderStats (s, 4800);
        const float swing = levelSwingDb (s, 40, 1200);
        CHECK (routed ? swing > 6.0f : swing < 1.5f, routed ? "LFO->cutoff modulates" : "no route, no modulation");
    }

    // Sidechain: mod wheel at 0 disables the route, at 1 enables it.
    for (float wheel : { 0.0f, 1.0f })
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.lfo[0].rate.hz = 4.0f;
        ModRouting r;
        addRoute (r, SrcLfo1, "e1_vol", -0.6f, SrcModWheel, 1.0f);
        s.setRouting (r);
        s.setModWheel (wheel);
        s.noteOn (60, 1.0f);
        renderStats (s, 4800);
        const float swing = levelSwingDb (s, 40, 1200);
        CHECK (wheel > 0.5f ? swing > 6.0f : swing < 1.5f, "sidechain scales the route");
    }

    // Amp mod with an LFO as source makes a tremolo.
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.ampModSource = SrcLfo1;
        s.params.ampVelocity = 0.8f;
        s.params.lfo[0].rate.hz = 5.0f;
        s.noteOn (60, 1.0f);
        renderStats (s, 4800);
        CHECK (levelSwingDb (s, 40, 600) > 6.0f, "amp mod by LFO = tremolo");
    }
}

static void testGlobalVersusPolySources()
{
    for (int retrig : { (int) RetrigPolyKbd, (int) RetrigFreeRun })
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.voicing = VoicingPolyReassign;
        s.params.lfo[0].rate.hz = 1.3f;
        s.params.lfo[0].retrig = retrig;
        ModRouting r;
        addRoute (r, SrcLfo1, "voice_pan", 0.5f);
        s.setRouting (r);
        s.noteOn (60, 1.0f);   // voice 0
        renderStats (s, 14400); // 0.3 s later
        s.noteOn (64, 1.0f);   // voice 1
        renderStats (s, 4800);
        const float a = s.voiceSourceValue (0, SrcLfo1), b = s.voiceSourceValue (1, SrcLfo1);
        CHECK (retrig == RetrigFreeRun ? std::abs (a - b) < 1.0e-5f : std::abs (a - b) > 0.1f,
               retrig == RetrigFreeRun ? "free-running LFO is shared by voices" : "poly LFO restarts per voice");
    }
}

static void testVoiceModulatorCycles()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params.random[0].type = RandVoiceMod;
    s.params.random[0].vmMode = VmCycle;
    s.params.random[0].vmVoices = 4;
    s.params.random[0].vmSteps = { 0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f, 0.7f, 0.8f };
    ModRouting r;
    addRoute (r, SrcRand1, "voice_pan", 0.5f);
    s.setRouting (r);
    s.params.voicing = VoicingPolyReassign;
    for (int k = 0; k < 4; ++k)
    {
        s.noteOn (60 + k, 1.0f);
        renderStats (s, 256);
    }
    bool ok = true;
    for (int k = 0; k < 4; ++k)
        ok = ok && std::abs (s.voiceSourceValue (k, SrcRand1) - 0.1f * (float) (k + 1)) < 1.0e-5f;
    CHECK (ok, "voice modulator hands out steps in order");
}

static void testModQuantize()
{
    const int rootFifth = (1 << 0) | (1 << 7);
    CHECK (quantizeSemitones (4.2f, rootFifth) == 7.0f, "4 snaps to the fifth");
    CHECK (quantizeSemitones (2.0f, rootFifth) == 0.0f, "2 snaps to the root");
    CHECK (quantizeSemitones (-4.0f, rootFifth) == -5.0f, "-4 snaps to the fifth below");
    CHECK (quantizeSemitones (3.4f, 0xFFF) == 3.0f, "full mask just rounds");
}

static void testModulatedPatchSane()
{
    ModRouting r;
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params = patches::modulatedPad (r);
    s.setRouting (r);
    s.setModWheel (1.0f);
    for (int n : { 48, 55, 60, 64, 67, 71, 74, 79 })
        s.noteOn (n, 0.8f);
    const auto st = renderStats (s, 48000 * 2);
    CHECK (st.finite && st.peak < 2.0f && st.rms > 0.01f, "modulated pad renders sanely");
}

// --- Milestone 4: filters ----------------------------------------------------

static void testAllFilterTypesStable()
{
    for (int type = 0; type < FilterTypeCount; ++type)
        for (int sub = 0; sub < 7; ++sub)
            for (float reso : { 0.0f, 1.0f })
                for (float drive : { 0.0f, 1.0f })
                    for (float fm : { 0.0f, 0.8f })
                    {
                        if (type == FilterClassicType && sub > 0)
                            continue; // classic slopes are covered by testFiltersStable
                        auto sPtr = std::make_unique<SynthCore>();
                        SynthCore& s = *sPtr;
                        s.setSampleRate (48000.0f);
                        auto& e = s.params.engine[0];
                        e.noiseVolume = 0.5f;
                        auto& f = s.params.filter[0];
                        f.type = type;
                        f.submode = sub;
                        f.reso = reso;
                        f.drive = drive;
                        f.fm = fm;
                        f.fmSource = sub % FmSrcCount;
                        f.a = 0.3f + 0.1f * (float) sub;
                        f.b = 0.7f;
                        f.c = 0.4f;
                        s.noteOn (40, 1.0f);
                        Stats worst;
                        for (int k = 0; k < 16; ++k)
                        {
                            f.cutoff = 20.0f * std::pow (1000.0f, (float) k / 15.0f);
                            const auto st = renderStats (s, 1200);
                            worst.finite = worst.finite && st.finite;
                            worst.peak = std::max (worst.peak, st.peak);
                        }
                        char msg[160];
                        std::snprintf (msg, sizeof msg, "filter type %d sub %d reso %.0f drive %.0f fm %.1f", type, sub, reso, drive, fm);
                        CHECK (worst.finite, msg);
                        CHECK (worst.peak < 8.0f, msg);
                    }
}

// Level of white noise (low-pass test) or a low saw (high-pass test) through one filter setting.
static float filteredLevelDb (int type, int sub, float a, float cutoff, bool noise)
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    auto& e = s.params.engine[0];
    if (noise)
    {
        e.osc[0].volume = 0.0f;
        e.noiseVolume = 1.0f;
    }
    auto& f = s.params.filter[0];
    f.type = type;
    f.submode = sub;
    f.a = a;
    f.cutoff = cutoff;
    f.reso = 0.1f;
    s.noteOn (36, 1.0f);
    renderStats (s, 4800);
    return 20.0f * std::log10 (renderStats (s, 24000).rms + 1.0e-9f);
}

static void testFilterResponses()
{
    struct Case { int type, sub; float a; bool lowpass; const char* name; };
    const Case cases[] = {
        { FilterLadder, 0, 0.5f, true, "Ladder" },
        { FilterSallenKey, 0, 0.5f, true, "Sallen-Key LP" },
        { FilterOta, 0, 0.5f, true, "OTA LP24" },
        { FilterOta, 1, 0.5f, true, "OTA LP12" },
        { FilterMultimode, 0, 0.5f, true, "Multimode LP24" },
        { FilterMultimode, 4, 0.5f, false, "Multimode HP24" },
        { FilterMultimode, 5, 0.5f, false, "Multimode HP12" },
        { FilterSvfMorph, 0, 0.1f, true, "SVF Morph LP" },
        { FilterSvfMorph, 0, 1.0f, false, "SVF Morph HP" },
        { FilterSurgeon, 0, 0.5f, true, "Surgeon LP" },
        { FilterSurgeon, 1, 0.5f, false, "Surgeon HP" },
        { FilterDrive, 1, 0.5f, true, "Drive" },
        { FilterSallenKey, 1, 0.5f, false, "Sallen-Key HP" },
    };
    for (const auto& c : cases)
    {
        // Low-pass: noise is much quieter at a low cutoff. High-pass: a low saw is much quieter at a high cutoff.
        const float lo = filteredLevelDb (c.type, c.sub, c.a, 300.0f, c.lowpass);
        const float hi = filteredLevelDb (c.type, c.sub, c.a, 8000.0f, c.lowpass);
        char msg[128];
        std::snprintf (msg, sizeof msg, "%s filters in the right direction (%.1f vs %.1f dB)", c.name, lo, hi);
        CHECK (c.lowpass ? hi - lo > 8.0f : lo - hi > 8.0f, msg);
    }
}

static void testLowpassGateCloses()
{
    for (int sub = 0; sub < 3; ++sub)
    {
        const float open = filteredLevelDb (FilterLpg, sub, 1.0f, 1000.0f, true);
        const float closed = filteredLevelDb (FilterLpg, sub, 0.0f, 1000.0f, true);
        CHECK (open - closed > 20.0f, "lowpass gate closes at level 0");
    }
}

static void testSplitRoutingKeepsBothFilters()
{
    // Split sends F1 and F2 to separate buses; summed output must still contain both.
    for (int mode = 0; mode < RoutingModeCount; ++mode)
    {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.filterOutput = mode;
        s.params.filter[1].on = true;
        s.params.engine[0].filterMix = 0.5f;
        s.noteOn (60, 1.0f);
        renderStats (s, 2400);
        const auto st = renderStats (s, 24000);
        CHECK (st.finite && st.rms > 0.02f, "filter output routing renders");
    }
}

// --- Milestone 5: FX ---------------------------------------------------------

struct FxRig
{
    std::unique_ptr<SynthCore> core = std::make_unique<SynthCore>();
    fx::FxHost host { core->getFxRack() };
    int types[fx::kNumFxSlots] {};

    explicit FxRig (float sr = 48000.0f) { core->setSampleRate (sr); }
    void setSlot (int slot, int type)
    {
        types[slot] = type;
        auto& sp = core->params.fx.slot[(size_t) slot];
        sp.type = type;
        const auto& info = fx::fxInfo (type);
        for (int k = 0; k < fx::kFxParams; ++k)
            sp.p[(size_t) k] = info.defaults[(size_t) k];
        host.rebuild (types, 48000.0f);
    }
};

static void testEveryEffectRenders()
{
    for (int type = 1; type < fx::FxTypeCount; ++type)
        for (int variant = 0; variant < 4; ++variant)
        {
            FxRig rig;
            auto& s = *rig.core;
            rig.setSlot (0, type);
            auto& sp = s.params.fx.slot[0];
            Rng rng;
            rng.seed ((uint32_t) (type * 31 + variant));
            if (variant > 0) // random settings, including extremes
                for (auto& v : sp.p)
                    v = variant == 3 ? (rng.uni() < 0.5f ? 0.0f : 1.0f) : rng.uni();
            sp.sync = variant == 2;
            s.params.engine[0].noiseVolume = 0.3f;
            s.noteOn (48, 1.0f);
            s.noteOn (55, 1.0f);
            const auto st = renderStats (s, 48000);
            s.allNotesOff();
            const auto tail = renderStats (s, 96000);
            char msg[128];
            std::snprintf (msg, sizeof msg, "effect %s variant %d", fx::fxInfo (type).name, variant);
            CHECK (st.finite && tail.finite, msg);
            CHECK (st.peak < 8.0f && tail.peak < 8.0f, msg);
        }
}

// Inserting an echo, reverb, chorus or EQ at its default settings must not
// change the loudness much (no surprise level drops when building a sound live).
static void testFxDefaultsKeepLevel()
{
    auto loudnessDb = [] (int type)
    {
        FxRig rig;
        auto& s = *rig.core;
        s.params = patches::pad();
        rig.setSlot (0, type);
        for (int n : { 48, 55, 60, 64, 67, 71, 74, 79 })
            s.noteOn (n, 0.85f);
        std::vector<float> l (48000 * 3), r (48000 * 3);
        for (size_t p = 0; p < l.size(); p += 128)
            s.render (l.data() + p, r.data() + p, 128);
        double e = 0.0;
        for (size_t i = 48000; i < l.size(); ++i)
            e += (double) l[i] * l[i] + (double) r[i] * r[i];
        return 10.0 * std::log10 (e + 1.0e-20);
    };
    const double dry = loudnessDb (fx::FxNone);
    for (int type : { fx::FxDelay, fx::FxTapeEcho, fx::FxPitchDelay, fx::FxReverb, fx::FxShimmer, fx::FxMultiband,
                      fx::FxParamEq, fx::FxBitcrusher, fx::FxSuperUnison, fx::FxChorus, fx::FxVintageChorus,
                      fx::FxFlanger, fx::FxPanner })
    {
        const double d = loudnessDb (type) - dry;
        char msg[128];
        std::snprintf (msg, sizeof msg, "%s at defaults changes level by %.1f dB", fx::fxInfo (type).name, d);
        CHECK (std::abs (d) < 1.5, msg);
    }
}

// Impulse through a slot: returns energy in [from, to) seconds.
static float impulseEnergy (int type, std::array<float, fx::kFxParams> p, float from, float to)
{
    fx::FxRack rack;
    fx::FxHost host (rack);
    int types[fx::kNumFxSlots] {};
    types[0] = type;
    host.rebuild (types, 48000.0f);
    fx::FxParams fp;
    fp.slot[0].type = type;
    fp.slot[0].p = p;
    const int n = 48000 * 3;
    std::vector<float> inL ((size_t) n, 0.0f), inR ((size_t) n, 0.0f), zero ((size_t) n, 0.0f), oL ((size_t) n), oR ((size_t) n);
    inL[0] = inR[0] = 1.0f;
    fx::FxContext ctx;
    for (int pos = 0; pos < n; pos += 512)
    {
        const fx::FxInputs in { inL.data() + pos, inR.data() + pos, zero.data() + pos, zero.data() + pos,
                                zero.data() + pos, zero.data() + pos, zero.data() + pos, zero.data() + pos };
        rack.process (fp, in, oL.data() + pos, oR.data() + pos, std::min (512, n - pos), ctx);
    }
    double e = 0.0;
    for (int i = (int) (from * 48000); i < (int) (to * 48000) && i < n; ++i)
        e += oL[(size_t) i] * oL[(size_t) i] + oR[(size_t) i] * oR[(size_t) i];
    return (float) e;
}

static void testDelayAndReverbBehave()
{
    auto d = fx::fxInfo (fx::FxDelay).defaults;
    d[0] = std::log (250.0f) / std::log (2000.0f); // 250 ms
    d[7] = 1.0f;
    CHECK (impulseEnergy (fx::FxDelay, d, 0.24f, 0.26f) > 0.1f, "delay repeats at 250 ms");
    CHECK (impulseEnergy (fx::FxDelay, d, 0.1f, 0.2f) < 1.0e-4f, "delay is silent before the first repeat");

    auto rv = fx::fxInfo (fx::FxReverb).defaults;
    rv[7] = 1.0f;
    const float early = impulseEnergy (fx::FxReverb, rv, 0.05f, 0.5f);
    const float late = impulseEnergy (fx::FxReverb, rv, 2.5f, 3.0f);
    CHECK (early > 1.0e-3f, "reverb produces a tail");
    CHECK (late < early * 0.05f, "reverb tail decays");

    auto sh = fx::fxInfo (fx::FxShimmer).defaults;
    sh[8] = 1.0f;
    CHECK (impulseEnergy (fx::FxShimmer, sh, 0.05f, 1.0f) > 1.0e-3f, "shimmer produces a tail");
}

static void testCompressorReducesPeaks()
{
    FxRig rig;
    auto& s = *rig.core;
    s.params.engine[0].osc[0].volume = 1.0f;
    s.noteOn (48, 1.0f);
    renderStats (s, 4800);
    const float dry = renderStats (s, 24000).rms;
    rig.setSlot (0, fx::FxCompressor);
    auto& p = s.params.fx.slot[0].p;
    p[0] = 0.3f;  // threshold -42 dB
    p[1] = 0.8f;  // high ratio
    p[5] = 0.0f;  // no auto makeup
    renderStats (s, 4800);
    const float comp = renderStats (s, 24000).rms;
    CHECK (comp < dry * 0.5f, "compressor turns loud signals down");
}

static void testFxRoutingAndAux()
{
    for (int routing = 0; routing < fx::FxRoutingCount; ++routing)
        for (bool pre : { false, true })
        {
            FxRig rig;
            auto& s = *rig.core;
            rig.setSlot (0, fx::FxChorus);
            rig.setSlot (3, fx::FxDelay);
            rig.setSlot (6, fx::FxReverb);
            s.params.fx.slot[6].p[7] = 1.0f;
            s.params.fx.routing = routing;
            s.params.fx.auxSend = 0.5f;
            s.params.fx.auxPre = pre;
            s.params.filterOutput = routing == 2 ? RoutingSplit : RoutingSum;
            s.params.filter[1].on = true;
            s.params.engine[0].filterMix = 0.5f;
            s.noteOn (60, 1.0f);
            const auto st = renderStats (s, 24000);
            CHECK (st.finite && st.rms > 0.01f && st.peak < 4.0f, "FX routing renders");
        }

    // Aux send off = no aux effect; on = reverb tail after the note stops.
    for (float send : { 0.0f, 0.8f })
    {
        FxRig rig;
        auto& s = *rig.core;
        rig.setSlot (6, fx::FxReverb);
        s.params.fx.slot[6].p[7] = 1.0f;
        s.params.fx.slot[6].p[2] = 0.7f;
        s.params.fx.auxSend = send;
        s.params.ampEnv.release = 0.01f;
        s.noteOn (60, 1.0f);
        renderStats (s, 24000);
        s.noteOff (60);
        renderStats (s, 4800);
        const float tail = renderStats (s, 12000).rms;
        CHECK (send > 0.0f ? tail > 1.0e-3f : tail < 1.0e-5f, "aux reverb tail follows the send");
    }
}

static void testFxModulationByMacro()
{
    FxRig rig;
    auto& s = *rig.core;
    rig.setSlot (0, fx::FxMultiFilter); // LP12 at default cutoff
    auto& p = s.params.fx.slot[0].p;
    p[1] = 0.2f; // dark
    ModRouting r;
    addRoute (r, SrcMacro1, "fx_a1_p2", 0.7f); // macro opens the FX filter
    s.setRouting (r);
    s.params.engine[0].osc[0].volume = 0.0f;
    s.params.engine[0].noiseVolume = 1.0f;
    s.noteOn (60, 1.0f);
    renderStats (s, 4800);
    const float closed = renderStats (s, 12000).rms;
    s.params.macro[0] = 1.0f;
    renderStats (s, 4800);
    const float open = renderStats (s, 12000).rms;
    CHECK (open > closed * 2.0f, "macro modulates an FX parameter");
}

static void testFxSwapIsSafe()
{
    // Changing effect types while audio runs: old effects are only freed after renders.
    FxRig rig;
    auto& s = *rig.core;
    s.noteOn (60, 1.0f);
    for (int k = 0; k < 40; ++k)
    {
        rig.types[0] = 1 + k % (fx::FxTypeCount - 1);
        s.params.fx.slot[0].type = rig.types[0];
        rig.host.sync (rig.types, 48000.0f, s.getRenderEpoch());
        CHECK (renderStats (s, 512).finite, "audio keeps running while effects change");
    }
    rig.host.sync (rig.types, 48000.0f, s.getRenderEpoch() + 10);
    CHECK (rig.host.pendingFrees() == 0, "replaced effects are freed after the audio moved on");
}


// --- Milestone 6: Seq / Arp ----------------------------------------------------

struct SeqEvent
{
    int64_t time;
    int note;
    bool on;
    int slideFrom;
};

struct SeqRecorder final : SeqArp::Sink
{
    std::vector<SeqEvent> events;
    int64_t now = 0;
    void seqNoteOn (int note, float, int slideFrom, float) noexcept override { events.push_back ({ now, note, true, slideFrom }); }
    void seqNoteOff (int note) noexcept override { events.push_back ({ now, note, false, -1 }); }
    std::vector<SeqEvent> ons() const
    {
        std::vector<SeqEvent> r;
        for (const auto& e : events)
            if (e.on)
                r.push_back (e);
        return r;
    }
};

struct SeqRig
{
    std::unique_ptr<SeqArp> seq = std::make_unique<SeqArp>();
    SeqParams p;
    Transport t;
    SeqRecorder rec;
    SeqRig()
    {
        seq->setSampleRate (48000.0f);
        p.on = true;
        t.bpm = 120.0;
        t.playing = false;
    }
    // Runs for `samples`, in host blocks of `block`.
    void run (int64_t samples, int block = 512)
    {
        const int64_t end = rec.now + samples;
        while (rec.now < end)
        {
            int left = (int) std::min<int64_t> (block, end - rec.now);
            while (left > 0)
            {
                const int n = seq->run (left, p, t, rec);
                rec.now += n;
                left -= n;
                if (t.playing)
                    t.ppq += (double) n * t.bpm / 60.0 / 48000.0;
            }
        }
    }
};

static std::vector<int> notesOf (const std::vector<SeqEvent>& ev)
{
    std::vector<int> r;
    for (const auto& e : ev)
        r.push_back (e.note);
    return r;
}

static void testArpOrdersAndTiming()
{
    struct Case { int order, octaves; std::vector<int> keys, expect; };
    const std::vector<Case> cases {
        { ArpUp, 1, { 64, 60, 67 }, { 60, 64, 67, 60, 64, 67 } },
        { ArpDown, 1, { 64, 60, 67 }, { 67, 64, 60, 67, 64, 60 } },
        { ArpUpDownIncl, 1, { 60, 64, 67 }, { 60, 64, 67, 67, 64, 60, 60 } },
        { ArpUpDownExcl, 1, { 60, 64, 67 }, { 60, 64, 67, 64, 60, 64, 67 } },
        { ArpAsPlayed, 1, { 67, 60, 64 }, { 67, 60, 64, 67 } },
        { ArpUp, 2, { 60, 64, 67 }, { 60, 64, 67, 72, 76, 79, 60 } },
    };
    for (const auto& c : cases)
    {
        SeqRig rig;
        rig.p.mode = SeqModeArp;
        rig.p.arpOrder = c.order;
        rig.p.arpOctaves = c.octaves;
        for (int k : c.keys)
            rig.seq->keyDown (k, 0.9f, false, false);
        rig.run (6000 * (int64_t) c.expect.size() - 10); // 1/16 at 120 BPM = 6000 samples
        const auto ons = rig.rec.ons();
        CHECK (notesOf (ons) == c.expect, "arp order");
        for (size_t i = 0; i < ons.size(); ++i)
            CHECK (ons[i].time == (int64_t) i * 6000, "arp steps land on the 1/16 grid");
    }

    // Gate 50 %: each note ends half a step later; on/off counts balance after release.
    SeqRig rig;
    rig.seq->keyDown (60, 0.9f, false, false);
    rig.run (6000 * 4);
    for (const auto& e : rig.rec.events)
        if (! e.on)
            CHECK (e.time % 6000 == 3000, "gate 50 % ends mid-step");
    rig.seq->keyUp (60, false, false);
    rig.run (48000);
    int bal = 0;
    for (const auto& e : rig.rec.events)
        bal += e.on ? 1 : -1;
    CHECK (bal == 0, "every arp note gets its note-off");
}

static void testSeqSwingAndPitch()
{
    SeqRig rig;
    rig.p.mode = SeqModeSeq;
    rig.p.swing = 0.75f;
    SeqPattern pat;
    const int pitches[4] = { 0, 7, 12, 3 };
    for (int i = 0; i < kSeqSteps; ++i)
        pat.steps[(size_t) i].pitch = pitches[i % 4];
    rig.seq->setPattern (pat);
    rig.seq->keyDown (48, 0.9f, false, false);
    rig.run (24000 - 10);
    const auto ons = rig.rec.ons();
    CHECK (notesOf (ons) == std::vector<int> ({ 48, 55, 60, 51 }), "seq pitch track transposes the held key");
    if (ons.size() == 4)
    {
        CHECK (ons[0].time == 0 && ons[2].time == 12000, "even steps stay on the grid");
        CHECK (ons[1].time == 9000 && ons[3].time == 21000, "75 % swing delays odd steps by half a step");
    }

    // Chord held in Seq mode: every step plays all keys.
    SeqRig chord;
    chord.p.mode = SeqModeSeq;
    chord.seq->keyDown (60, 0.9f, false, false);
    chord.seq->keyDown (64, 0.9f, false, false);
    chord.run (6000 * 2 - 10);
    CHECK (chord.rec.ons().size() == 4, "seq plays the whole held chord each step");

    // Scale snap: C# (1) snaps down to C in Major.
    CHECK (seqSnapToScale (1, kSeqScales[1].weights) == 0, "snap to scale");
    CHECK (seqSnapToScale (6, kSeqScales[1].weights) == 5, "snap ties go down");
    CHECK (seqSnapToScale (10, kSeqScales[1].weights) == 9, "snap to nearest");
}

static void testSeqStepsProbabilityAndPolymetry()
{
    {
        SeqRig rig;
        SeqPattern pat;
        for (int i = 0; i < kSeqSteps; ++i)
            pat.steps[(size_t) i].on = (i % 2) == 0;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 8 - 10);
        CHECK (rig.rec.ons().size() == 4, "off steps are rests");
    }
    {
        SeqRig rig;
        SeqPattern pat;
        for (auto& st : pat.steps)
            st.prob = 0.0f;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (48000);
        CHECK (rig.rec.ons().empty(), "probability 0 never plays");
    }
    {
        SeqRig rig;
        SeqPattern pat;
        for (auto& st : pat.steps)
            st.prob = 0.5f;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 400);
        const auto n = rig.rec.ons().size();
        CHECK (n > 150 && n < 250, "probability 50 % plays about half the steps");
    }
    {
        // Polymetry: pitch track 3 steps long against 16 for the rest.
        SeqRig rig;
        rig.p.mode = SeqModeSeq;
        rig.p.polymetry = true;
        SeqPattern pat;
        pat.tracks[TrackPitch].length = 3;
        pat.steps[0].pitch = 0;
        pat.steps[1].pitch = 4;
        pat.steps[2].pitch = 7;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 7 - 10);
        CHECK (notesOf (rig.rec.ons()) == std::vector<int> ({ 60, 64, 67, 60, 64, 67, 60 }), "polymetry: track length 3");
    }
    {
        // Length 4 + Ping-Pong.
        SeqRig rig;
        rig.p.mode = SeqModeSeq;
        rig.p.length = 4;
        rig.p.direction = SeqPingPong;
        SeqPattern pat;
        for (int i = 0; i < 4; ++i)
            pat.steps[(size_t) i].pitch = i;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 8 - 10);
        CHECK (notesOf (rig.rec.ons()) == std::vector<int> ({ 60, 61, 62, 63, 62, 61, 60, 61 }), "ping-pong");
    }
    {
        // Track rate divider: octave track moves every 2 steps.
        SeqRig rig;
        rig.p.mode = SeqModeSeq;
        SeqPattern pat;
        pat.tracks[TrackOctave].divider = 2;
        pat.steps[1].octave = 1;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 4 - 10);
        CHECK (notesOf (rig.rec.ons()) == std::vector<int> ({ 60, 60, 72, 72 }), "track divider");
    }
}

static void testSeqHoldSlideAndHostSync()
{
    {
        SeqRig rig;
        rig.seq->keyDown (60, 0.9f, true, false);
        rig.seq->keyUp (60, true, false);
        rig.run (6000 * 3 - 10);
        CHECK (rig.rec.ons().size() == 3, "hold latches released keys");
        rig.seq->keyDown (67, 0.9f, true, false); // new chord after letting go replaces the latch
        rig.rec.events.clear();
        rig.run (6000 * 3);
        for (const auto& e : rig.rec.ons())
            CHECK (e.note == 67, "a new key replaces the latched one");
        rig.seq->pedalChanged (false, false); // Hold switched off
        rig.seq->keyUp (67, false, false);
        rig.rec.events.clear();
        rig.run (48000);
        CHECK (rig.rec.ons().empty(), "hold off: the latch is released");
    }
    {
        // Slide on step 2: the note glides from step 1 (no note-off in between).
        SeqRig rig;
        rig.p.mode = SeqModeSeq;
        SeqPattern pat;
        pat.steps[1].pitch = 5;
        pat.steps[1].slide = 0.5f;
        rig.seq->setPattern (pat);
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 2 - 10);
        const auto ons = rig.rec.ons();
        CHECK (ons.size() == 2 && ons[1].slideFrom == 60 && ons[1].note == 65, "slide step glides from the previous note");
        bool offBeforeSlide = false;
        for (const auto& e : rig.rec.events)
            if (! e.on && e.note == 60 && e.time < 6000)
                offBeforeSlide = true;
        CHECK (! offBeforeSlide, "the note before a slide is held into it");
    }
    {
        // Host playing: steps follow the song position.
        SeqRig rig;
        rig.t.playing = true;
        rig.t.ppq = 0.1; // 0.4 of a 1/16 step past the grid
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (6000 * 2);
        const auto ons = rig.rec.ons();
        CHECK (! ons.empty() && ons[0].time == 3600, "host sync: first note on the next grid step");
        rig.rec.events.clear();
        rig.t.ppq = 8.0; // loop jump to bar 3
        rig.run (6000 * 2);
        CHECK (rig.rec.ons().size() == 2 && rig.rec.ons()[0].time % 6000 == 0, "host sync: follows a jump");
    }
    {
        // A key pressed a little after the beat still plays that step at once.
        SeqRig rig;
        rig.t.playing = true;
        rig.t.ppq = 0.04;
        rig.seq->keyDown (60, 0.9f, false, false);
        rig.run (100);
        CHECK (rig.rec.ons().size() == 1 && rig.rec.ons()[0].time == 0, "late key press plays the missed step");
    }
}

static void testSeqRandomness()
{
    SeqPattern pat;
    pat.tracks[TrackPitch].random = 1.0f;
    pat.tracks[TrackVelocity].random = 0.5f;
    SeqParams p;
    p.mode = SeqModeSeq;
    p.scale = 1; // Major
    auto pitches = [&] (uint32_t seed) {
        std::vector<int> v;
        for (int c = 0; c < kSeqSteps; ++c)
        {
            int cols[NumSeqTracks];
            for (auto& x : cols) x = c;
            v.push_back (seqResolve (pat, p, cols, seed).pitch);
        }
        return v;
    };
    CHECK (pitches (7) == pitches (7), "random values repeat for the same seed");
    CHECK (pitches (7) != pitches (seqNextSeed (7)), "Regen changes the random values");
    for (int x : pitches (99))
        CHECK (kSeqScales[1].weights[(size_t) (x % 12)] > 0.0f, "random pitches stay in the scale");

    // Locked column keeps its values on Regen.
    pat.steps[3].lockSeed = 7;
    CHECK (pitches (7)[3] == pitches (12345)[3], "locked column keeps its random values");

    // Apply random bakes the offsets in: resolves the same with random off.
    SeqPattern baked = pat;
    seqApplyRandom (baked, p, 7);
    CHECK (baked.tracks[TrackPitch].random == 0.0f, "apply random clears the amounts");
    std::vector<int> bakedPitches;
    for (int c = 0; c < kSeqSteps; ++c)
        bakedPitches.push_back (baked.steps[(size_t) c].pitch);
    CHECK (bakedPitches == pitches (7), "apply random keeps what was playing");

    // Auto-regen: values change from bar to bar.
    SeqRig rig;
    rig.p = p;
    rig.p.on = true;
    rig.p.autoRegen = 5; // 1 bar
    rig.seq->setPattern (pat);
    rig.seq->keyDown (60, 0.9f, false, false);
    const uint32_t s0 = rig.seq->uiSeed.load();
    rig.run (6000 * 17);
    CHECK (rig.seq->uiSeed.load() != s0, "auto-regen changes the seed each bar");
}

static void testSeqInTheSynth()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params = patches::init();
    s.params.seq.on = true;
    s.params.seq.mode = SeqModeArp;
    s.noteOn (60, 0.9f);
    s.noteOn (64, 0.9f);
    s.noteOn (67, 0.9f);
    const auto st = renderStats (s, 48000);
    CHECK (st.finite && st.rms > 0.001f, "arp makes sound");
    CHECK (s.activeVoiceCount() <= 3, "arp at 50 % gate plays one note at a time (plus releases)");
    s.noteOff (60);
    s.noteOff (64);
    s.noteOff (67);
    renderStats (s, 48000 * 3);
    CHECK (s.activeVoiceCount() == 0, "arp: nothing left sounding after release");

    // Toggling the Seq/Arp with keys down leaves nothing stuck.
    s.noteOn (60, 0.9f);
    renderStats (s, 12000);
    s.params.seq.on = false;
    renderStats (s, 12000);
    CHECK (s.activeVoiceCount() >= 1, "seq off: the held key sounds normally");
    s.params.seq.on = true;
    renderStats (s, 12000);
    s.noteOff (60);
    renderStats (s, 48000 * 3);
    CHECK (s.activeVoiceCount() == 0, "seq toggles leave no stuck notes");

    // Chord arp: Unison Chord (major triad) is spread by the arp.
    s.params.engine[0].unisonOn = true;
    s.params.engine[0].unisonMode = UnisonChord;
    s.params.engine[0].chord = 3; // Major
    s.params.engine[0].unisonVoices = 3;
    s.params.seq.arpOrder = ArpUp;
    s.noteOn (60, 0.9f);
    const auto chordSt = renderStats (s, 24000);
    CHECK (chordSt.finite && chordSt.rms > 0.001f, "chord arp makes sound");
    s.noteOff (60);
    renderStats (s, 48000 * 3);
    CHECK (s.activeVoiceCount() == 0, "chord arp leaves nothing stuck");

    // Sustain pedal latches the arp's keys instead of the voices.
    s.params.engine[0].unisonOn = false;
    s.setSustain (true);
    s.noteOn (62, 0.9f);
    s.noteOff (62);
    renderStats (s, 24000);
    CHECK (s.activeVoiceCount() >= 1, "pedal keeps the arp running");
    s.setSustain (false);
    renderStats (s, 48000 * 3);
    CHECK (s.activeVoiceCount() == 0, "pedal up: arp stops");
}

static void testChordArpNotes()
{
    SeqRig rig;
    int iv[3] = { 0, 4, 7 };
    rig.seq->setChord (iv, 3);
    rig.p.arpOrder = ArpUp;
    rig.seq->keyDown (60, 0.9f, false, false);
    rig.run (6000 * 4 - 10);
    CHECK (notesOf (rig.rec.ons()) == std::vector<int> ({ 60, 64, 67, 60 }), "chord arp spreads the unison chord");
}

static void testSeqRateChangeAndOverlap()
{
    SeqRig rig;
    SeqPattern pat;
    for (auto& st : pat.steps)
        st.gate = 3.0f; // overlapping notes of the same pitch
    rig.seq->setPattern (pat);
    rig.seq->keyDown (60, 0.9f, false, false);
    rig.run (6000 * 5);
    rig.p.rateDiv = 10; // 1/8
    rig.run (48000);
    rig.p.rateDiv = 15; // 1/16 T
    rig.run (48000);
    rig.seq->keyUp (60, false, false);
    rig.run (48000 * 2);
    // Same-pitch overlaps end the old note first: on/off alternate per note.
    int depth = 0, maxDepth = 0;
    for (const auto& e : rig.rec.events)
    {
        depth += e.on ? 1 : -1;
        maxDepth = std::max (maxDepth, depth);
    }
    CHECK (depth == 0 && maxDepth == 1, "same-pitch overlaps never stack");
}


// --- Feedback round 1 -----------------------------------------------------

// FX power off: dry signal (no reverb tail); on again: effects come back.
static void testFxPowerSwitch()
{
    FxRig rig;
    auto& s = *rig.core;
    rig.setSlot (0, fx::FxReverb);
    s.params.fx.slot[0].p[7] = 1.0f; // fully wet
    s.params.ampEnv.release = 0.01f;
    auto tail = [&] {
        s.noteOn (60, 1.0f);
        renderStats (s, 12000);
        s.noteOff (60);
        renderStats (s, 4800);
        return renderStats (s, 9600).rms;
    };
    const float onTail = tail();
    s.params.fx.on = false;
    renderStats (s, 48000); // let the crossfade finish
    const float offTail = tail();
    CHECK (onTail > 1.0e-3f, "fx on: reverb tail");
    CHECK (offTail < 1.0e-5f, "fx off: dry, no tail");
    const auto st = renderStats (s, 4800);
    CHECK (st.finite, "fx off renders");
}

// The output never goes over 0 dBFS, even with a hot patch and full master volume.
static void testOutputLimiter()
{
    auto sPtr = std::make_unique<SynthCore>();
    SynthCore& s = *sPtr;
    s.setSampleRate (48000.0f);
    s.params = patches::supersaw();
    s.params.masterVolume = 1.0f;
    for (int n : { 36, 48, 55, 60, 64, 67, 71, 74, 79, 84 })
        s.noteOn (n, 1.0f);
    const auto st = renderStats (s, 48000);
    CHECK (st.finite, "limiter: finite");
    CHECK (st.peak <= 1.0f, "limiter: peak at most 0 dBFS");
    CHECK (st.rms > 0.1f, "limiter: still loud");
}

// Unison doesn't drop the level below a single voice (feedback: it used to).
static void testUnisonKeepsLevel()
{
    auto rmsDb = [] (bool uni, int voices, int mode) {
        auto sPtr = std::make_unique<SynthCore>();
        SynthCore& s = *sPtr;
        s.setSampleRate (48000.0f);
        s.params.masterVolume = 0.25f; // stay below the limiter
        auto& e = s.params.engine[0];
        e.unisonOn = uni;
        e.unisonMode = mode;
        e.unisonVoices = voices;
        s.noteOn (48, 1.0f);
        renderStats (s, 4800);
        std::vector<float> l (128), r (128);
        double sum = 0.0;
        for (int i = 0; i < 48000; i += 128)
        {
            s.render (l.data(), r.data(), 128);
            for (int k = 0; k < 128; ++k)
                sum += 0.5 * ((double) l[(size_t) k] * l[(size_t) k] + (double) r[(size_t) k] * r[(size_t) k]);
        }
        return (float) (10.0 * std::log10 (sum / 48000.0)); // both channels
    };
    const float single = rmsDb (false, 1, UnisonClassic);
    // (detuned voices partly add up in phase on low notes, so allow a little extra)
    for (int v = 2; v <= kMaxUnison; ++v)
    {
        const float d = rmsDb (true, v, UnisonClassic) - single;
        CHECK (d > -1.0f && d < 3.0f, "classic unison keeps the level");
    }
    const float d = rmsDb (true, 4, UnisonSuper) - single;
    CHECK (d > -1.0f && d < 3.0f, "super unison keeps the level");
}

// Vintage Chorus: wide (lots of side signal) at the default settings.
static void testVintageChorusIsWide()
{
    FxRig rig;
    auto& s = *rig.core;
    rig.setSlot (0, fx::FxVintageChorus);
    s.params.engine[0].stereo = 0.0f;
    s.noteOn (48, 1.0f);
    std::vector<float> l (96000), r (96000);
    for (int i = 0; i < 96000; i += 128)
        s.render (l.data() + i, r.data() + i, 128);
    double mid = 0, side = 0;
    for (size_t i = 24000; i < l.size(); ++i)
    {
        mid += 0.25 * (l[i] + r[i]) * (l[i] + r[i]);
        side += 0.25 * (l[i] - r[i]) * (l[i] - r[i]);
    }
    CHECK (10.0 * std::log10 (side / mid) > -3.0, "vintage chorus: side within 3 dB of mid");
}

// Idle: once notes and the reverb tail have died away, render calls are skipped;
// a new note sounds straight away.
static void testIdleSkip()
{
    FxRig rig;
    auto& s = *rig.core;
    rig.setSlot (0, fx::FxReverb);
    std::vector<float> l (512), r (512);
    s.noteOn (60, 1.0f);
    for (int i = 0; i < 20; ++i) s.render (l.data(), r.data(), 512);
    s.noteOff (60);
    const auto before = s.idleBlocks;
    for (int i = 0; i < 2000; ++i) s.render (l.data(), r.data(), 512); // ~21 s: tail gone
    CHECK (s.idleBlocks > before + 100, "idle: render skipped after the tail");
    s.noteOn (64, 1.0f);
    s.render (l.data(), r.data(), 512);
    float pk = 0.0f;
    for (float v : l) pk = std::max (pk, std::abs (v));
    CHECK (pk > 1.0e-3f, "idle: a note wakes it at once");
}

// v0.9.1: the synth must not fall asleep between two repeats of a long echo.
static void testIdleWaitsForEcho()
{
    FxRig rig;
    auto& s = *rig.core;
    rig.setSlot (0, fx::FxDelay);
    s.params.fx.slot[0].p[0] = 0.9f; // about 0.94 s
    s.params.ampEnv.attack = 0.0f;
    s.params.ampEnv.release = 0.02f;
    std::vector<float> l (512), r (512);
    s.noteOn (60, 1.0f);
    for (int i = 0; i < 8; ++i) s.render (l.data(), r.data(), 512);
    s.noteOff (60);
    float pk = 0.0f;
    for (int i = 0; i < 130; ++i) // up to ~1.4 s
    {
        s.render (l.data(), r.data(), 512);
        if (i > 40)
            for (float v : l) pk = std::max (pk, std::abs (v));
    }
    CHECK (pk > 1.0e-2f, "idle: the first repeat of a long echo is heard");
}

// v0.9.1: the shimmer blooms while notes play but must die away once they stop (v0.9.0 sang
// on at full level for ever), at any setting.
static void testShimmerDies()
{
    for (float shimmer : { 0.3f, 0.6f, 1.0f })
        for (float decay : { 0.6f, 0.8f })
        {
            auto e = fx::makeEffect (fx::FxShimmer, 48000.0f);
            float p[fx::kFxParams];
            for (int k = 0; k < fx::kFxParams; ++k)
                p[k] = fx::fxInfo (fx::FxShimmer).defaults[(size_t) k];
            p[1] = shimmer;
            p[3] = decay;
            fx::FxContext ctx;
            float l[256], r[256], pk = 0.0f, during = 0.0f;
            for (int b = 0; b < 48000 * 34 / 256; ++b)
            {
                const bool on = b < 48000 * 4 / 256;
                for (int i = 0; i < 256; ++i)
                    l[i] = r[i] = on ? 0.2f * std::sin (0.03f * (float) (b * 256 + i)) : 0.0f;
                e->process (l, r, 256, p, false, ctx);
                if (on || b > 48000 * 33 / 256)
                    for (float v : l)
                        (on ? during : pk) = std::max (on ? during : pk, std::abs (v));
            }
            CHECK (during > 0.05f && pk < 1.0e-3f, "shimmer: the tail dies away within 30 s");
        }
}

// v0.9.1: an arp with no key held goes idle, and plays again at once.
static void testIdleArp()
{
    auto core = std::make_unique<SynthCore>();
    auto& s = *core;
    s.setSampleRate (48000.0f);
    s.params.seq.on = true;
    s.params.ampEnv.release = 0.05f;
    std::vector<float> l (512), r (512);
    s.noteOn (60, 1.0f);
    for (int i = 0; i < 50; ++i) s.render (l.data(), r.data(), 512);
    s.noteOff (60);
    const auto before = s.idleBlocks;
    for (int i = 0; i < 400; ++i) s.render (l.data(), r.data(), 512);
    CHECK (s.idleBlocks > before + 100, "idle: an arp without keys sleeps");
    s.noteOn (64, 1.0f);
    float pk = 0.0f;
    for (int i = 0; i < 4; ++i)
    {
        s.render (l.data(), r.data(), 512);
        for (float v : l) pk = std::max (pk, std::abs (v));
    }
    CHECK (pk > 1.0e-3f, "idle: the arp starts again with the next key");
}

// v0.9.1: the one- and four-lane oscillator banks give what BlepOscillator gives, for every
// wave, with a moving pitch and with hard sync.
template <typename V>
static void testBlepBank (const char* what)
{
    constexpr int W = kLanes<V>;
    for (int wave = 0; wave < 5; ++wave)
        for (int sync = 0; sync < 2; ++sync)
        {
            BlepOscillator ref[W], refMaster[W], own[W], ownMaster[W];
            BlepOscillator *po[W], *pm[W];
            float worst = 0.0f;
            for (int k = 0; k < W; ++k)
            {
                ref[k].reset (0.13f * (float) k);
                own[k].reset (0.13f * (float) k);
                refMaster[k].reset (0.21f * (float) k);
                ownMaster[k].reset (0.21f * (float) k);
                po[k] = &own[k];
                pm[k] = &ownMaster[k];
            }
            for (int blk = 0; blk < 200; ++blk)
            {
                float incM[W], inc[W];
                for (int k = 0; k < W; ++k)
                {
                    incM[k] = 0.011f + 0.017f * (float) k;
                    inc[k] = incM[k] * 1.7f;
                }
                auto fm = [&] (int i) { return 1.0f + 0.3f * std::sin (0.05f * (float) (blk * kBlock + i)); };
                V out[kBlock], tmp[kBlock], wrap[kBlock];
                BlepBank<V> m, b;
                m.load (pm, W);
                b.load (po, W);
                m.run (WaveSaw, 0.5f, kBlock, true, [&] (int) { return V::load (incM); }, tmp, wrap);
                b.run (wave, 0.3f, kBlock, false, [&] (int i) { return V::load (inc) * V (fm (i)); }, out, nullptr, sync ? wrap : nullptr);
                m.store (pm, W);
                b.store (po, W);
                for (int i = 0; i < kBlock; ++i)
                {
                    float got[W];
                    out[i].store (got);
                    for (int k = 0; k < W; ++k)
                    {
                        refMaster[k].tick (incM[k], WaveSaw, 0.5f);
                        const float want = ref[k].tick (inc[k] * fm (i), wave, 0.3f, sync ? refMaster[k].lastWrapD : -1.0f);
                        worst = std::max (worst, std::abs (want - got[k]));
                    }
                }
            }
            CHECK (worst < 0.02f, what); // rounding only (steep corners move by a fraction of a sample)
            if (worst >= 0.002f)
                std::printf ("  %s wave %d sync %d: worst %.5f\n", what, wave, sync, worst);
        }
}

// --- Organ engine (Milestone 8) ---------------------------------------------------------
// Magnitude of frequency f in x (single-bin DFT with a Hann window).
static constexpr double kTwoPiD = 6.283185307179586;
static float toneLevel (const std::vector<float>& x, float f, float sr)
{
    double re = 0, im = 0;
    const size_t n = x.size();
    for (size_t i = 0; i < n; ++i)
    {
        const double w = 0.5 - 0.5 * std::cos (kTwoPiD * (double) i / (double) (n - 1));
        const double ph = kTwoPiD * f * (double) i / sr;
        re += x[i] * w * std::cos (ph);
        im += x[i] * w * std::sin (ph);
    }
    return (float) (2.0 * std::sqrt (re * re + im * im) / (0.5 * (double) n));
}

static std::vector<float> renderMono (SynthCore& s, int frames)
{
    std::vector<float> out ((size_t) frames), r ((size_t) frames);
    for (int pos = 0; pos < frames; pos += 128)
        s.render (out.data() + pos, r.data() + pos, std::min (128, frames - pos));
    return out;
}

static void testOrganEngine()
{
    constexpr float sr = 48000.0f;
    auto make = [&] {
        auto s = std::make_unique<SynthCore>();
        s->setSampleRate (sr);
        s->params = patches::organ();
        s->params.engine[0].org.perc = false;
        s->params.engine[0].org.leakage = 0.0f;
        s->params.engine[0].org.click = 0.0f;
        return s;
    };
    // Tonewheel tuning: C4 on 888 000 000 = wheels 25 (16'), 44 (5 1/3') and 37 (8').
    {
        auto s = make();
        s->noteOn (60, 0.8f);
        renderMono (*s, 4800);
        const auto x = renderMono (*s, 24000);
        const float wheel16 = 20.0f * 85.0f / 104.0f * 8.0f, wheel8 = wheel16 * 2.0f, wheel5 = 20.0f * 98.0f / 80.0f * 16.0f;
        const float a = toneLevel (x, wheel16, sr), b = toneLevel (x, wheel8, sr), c = toneLevel (x, wheel5, sr);
        const float off = toneLevel (x, 440.0f, sr);
        CHECK (a > 0.01f && b > 0.01f && c > 0.01f, "organ: the three drawbars sound at the tonewheel frequencies");
        CHECK (off < 0.02f * b, "organ: nothing at an unrelated frequency");
        CHECK (std::abs (b - a) < 0.25f * b, "organ: full drawbars have equal levels");
        // Equal temperament moves the 5 1/3' (G4) from 392.00 to 391.995: tiny; the 8' C4 moves 261.54 -> 261.63.
        auto e = make();
        e->params.engine[0].org.equalTemp = true;
        e->noteOn (60, 0.8f);
        renderMono (*e, 4800);
        const auto y = renderMono (*e, 96000);
        CHECK (toneLevel (y, 261.6256f, sr) > 1.5f * toneLevel (y, 261.0f, sr), "organ: equal temperament switch");
    }
    // Drawbar levels: 8 = 0 dB, each step about -3 dB; 0 = silent.
    {
        CHECK (std::abs (organ::drawbarGain (8.0f) - 1.0f) < 1.0e-6f, "drawbar 8 = 0 dB");
        CHECK (std::abs (20.0f * std::log10 (organ::drawbarGain (6.0f)) + 6.0f) < 0.1f, "drawbar 6 = -6 dB");
        CHECK (organ::drawbarGain (0.0f) == 0.0f, "drawbar 0 = off");
        CHECK (organ::wheelFor (36, 0, true) == 1 && organ::wheelFor (36, 0, false) == 13, "16' folds up in the lowest octave when Bass Down is off");
        CHECK (organ::wheelFor (108, 8, true) <= organ::kNumWheels, "top footage folds back below the last wheel");
    }
    // Free-running phases: the same key played at two moments starts differently;
    // two drawbars on the same wheel (foldback) add in phase (double level, not random).
    {
        auto s = make();
        s->noteOn (60, 0.8f);
        const auto a = renderMono (*s, 960);
        s->noteOff (60);
        renderMono (*s, 4801); // the clock moves on by an odd amount
        s->noteOn (60, 0.8f);
        const auto b = renderMono (*s, 960);
        float diff = 0.0f;
        for (size_t i = 200; i < 960; ++i)
            diff = std::max (diff, std::abs (a[i] - b[i]));
        CHECK (diff > 0.01f, "organ: a key never starts at the same wheel phase");

        // Top key: 2' and 1' both fold to the top octave of wheels -> same wheel for 1 3/5'? Use 2' and 1' at MIDI 103:
        // 2' = 103 + 24 = 127 -> folds to wheel of 115-12.., 1' = 139 -> folds; check they share a wheel then measure.
        const int key = 103;
        CHECK (organ::wheelFor (key, 5, true) == organ::wheelFor (key, 8, true), "test setup: 2' and 1' fold onto one wheel");
        auto one = make(), two = make();
        for (auto* t : { one.get(), two.get() })
            for (auto& d : t->params.engine[0].org.drawbar)
                d = 0.0f;
        one->params.engine[0].org.drawbar[5] = 8.0f;
        two->params.engine[0].org.drawbar[5] = 8.0f;
        two->params.engine[0].org.drawbar[8] = 8.0f;
        one->noteOn (key, 0.8f);
        two->noteOn (key, 0.8f);
        renderMono (*one, 4800);
        renderMono (*two, 4800);
        const auto x1 = renderMono (*one, 9600), x2 = renderMono (*two, 9600);
        float p1 = 0.0f, p2 = 0.0f;
        for (size_t i = 0; i < x1.size(); ++i)
        {
            p1 = std::max (p1, std::abs (x1[i]));
            p2 = std::max (p2, std::abs (x2[i]));
        }
        CHECK (std::abs (p2 / p1 - 2.0f) < 0.1f, "organ: drawbars on one wheel add exactly in phase");
    }
    // Percussion: only from all keys up (single trigger), and it decays.
    {
        auto s = make();
        s->params.engine[0].org.perc = true; // 3rd harmonic, fast
        s->noteOn (60, 0.8f);
        const auto first = renderMono (*s, 2400);
        const float pingA = toneLevel (first, 784.0f, sr); // 2 2/3' of C4 = G5 wheel (~784 Hz)
        renderMono (*s, 24000);
        const auto late = renderMono (*s, 2400);
        CHECK (pingA > 0.05f && toneLevel (late, 784.0f, sr) < 0.1f * pingA, "organ: percussion decays");
        s->noteOn (64, 0.8f); // legato: C4 still held
        const auto legato = renderMono (*s, 2400);
        const float pingB = toneLevel (legato, 987.77f, sr); // 3rd harmonic of E4 (B5)
        CHECK (pingB < 0.1f * pingA, "organ: no new percussion while a key is held");
        s->noteOff (60);
        s->noteOff (64);
        renderMono (*s, 4800);
        s->noteOn (67, 0.8f);
        const auto again = renderMono (*s, 2400);
        CHECK (toneLevel (again, 1174.66f, sr) > 0.5f * pingA, "organ: percussion again after all keys are up");
    }
    // Key click: Click 1 puts a burst of highs at the key down; Click 0 starts cleanly.
    {
        float hf[2] {};
        for (int k = 0; k < 2; ++k)
        {
            auto s = make();
            s->params.engine[0].org.click = k == 0 ? 0.0f : 1.0f;
            s->noteOn (60, 0.8f);
            const auto x = renderMono (*s, 480);
            float prev = 0.0f;
            for (float v : x) // first difference ~ highs
            {
                hf[k] = std::max (hf[k], std::abs (v - prev));
                prev = v;
            }
        }
        CHECK (hf[1] > 4.0f * hf[0], "organ: key click");
    }
    // Stability: everything out, extreme settings, bend, glide: finite and bounded.
    {
        auto s = std::make_unique<SynthCore>();
        s->setSampleRate (sr);
        s->params = patches::organ (true);
        s->params.engine[0].org.perc = true;
        s->params.engine[0].org.click = 1.0f;
        s->params.engine[0].org.bassDown = false;
        s->params.glide = 0.3f;
        for (int n : { 0, 12, 36, 60, 96, 108, 120, 127 })
            s->noteOn (n, 1.0f);
        s->setPitchBend (1.0f);
        const auto st = renderStats (*s, 48000);
        CHECK (st.finite && st.peak <= 1.0f, "organ: extreme settings stay finite and bounded");
        CHECK (std::abs (st.dc) < 0.01f, "organ: no DC");
    }
    // Zero cost / no change for the other engines: an analog patch renders the same
    // whatever the (unused) organ settings are.
    {
        auto a = std::make_unique<SynthCore>(), b = std::make_unique<SynthCore>();
        for (auto* t : { a.get(), b.get() })
        {
            t->setSampleRate (sr);
            t->params = patches::pad();
        }
        b->params.engine[0].org.perc = true;
        b->params.engine[0].org.drawbar.fill (3.0f);
        for (auto* t : { a.get(), b.get() })
            for (int n : { 48, 55, 60 })
                t->noteOn (n, 0.8f);
        const auto xa = renderMono (*a, 9600), xb = renderMono (*b, 9600);
        CHECK (xa == xb, "organ settings don't touch an analog patch");
    }
}

// Organ Scanner: V modes are pitch vibrato at ~6.9 Hz (wet only), C modes mix in the dry.
static void testOrganScanner()
{
    constexpr float sr = 48000.0f;
    const auto& info = fx::fxInfo (fx::FxOrganScanner);
    CHECK (std::string (info.name) == "Organ Scanner" && fx::FxOrganScanner == 21, "Organ Scanner is FX type 21");
    auto run = [&] (int mode) {
        auto e = fx::makeEffect (fx::FxOrganScanner, sr);
        float p[fx::kFxParams] {};
        for (int k = 0; k < fx::kFxParams; ++k)
            p[k] = info.defaults[(size_t) k];
        p[0] = ((float) mode + 0.5f) / 6.0f;
        std::vector<float> l (48000), r (48000);
        for (size_t i = 0; i < l.size(); ++i)
            l[i] = r[i] = 0.5f * std::sin (2.0f * kPi * 1000.0f * (float) i / sr);
        fx::FxContext ctx;
        for (size_t pos = 0; pos < l.size(); pos += 128)
            e->process (l.data() + pos, r.data() + pos, (int) std::min<size_t> (128, l.size() - pos), p, false, ctx);
        // Instantaneous frequency spread via zero crossings (second half).
        std::vector<float> periods;
        float last = -1.0f;
        for (size_t i = 24001; i < l.size(); ++i)
            if (l[i - 1] < 0.0f && l[i] >= 0.0f)
            {
                const float t = (float) (i - 1) + l[i - 1] / (l[i - 1] - l[i]);
                if (last >= 0.0f)
                    periods.push_back (t - last);
                last = t;
            }
        float mn = 1e9f, mx = 0.0f, pk = 0.0f;
        for (float v : periods) { mn = std::min (mn, v); mx = std::max (mx, v); }
        for (size_t i = 24000; i < l.size(); ++i) pk = std::max (pk, std::abs (l[i]));
        // Level movement (in dB) over 5 ms windows: the chorus beats against the dry.
        float lo = 1e9f, hi = 0.0f;
        for (size_t w = 24000; w + 240 <= l.size(); w += 240)
        {
            double e2 = 0.0;
            for (size_t i = w; i < w + 240; ++i) e2 += (double) l[i] * l[i];
            lo = std::min (lo, (float) e2);
            hi = std::max (hi, (float) e2);
        }
        return std::tuple<float, float, float> { 1200.0f * std::log2 (mx / mn), pk, 10.0f * std::log10 (hi / lo) };
    };
    const auto v1 = run (0), v3 = run (2), c3 = run (5);
    std::printf ("scanner: V1 %.1f c, V3 %.1f c (pk %.2f, level move %.1f dB), C3 level move %.1f dB\n",
                 std::get<0> (v1), std::get<0> (v3), std::get<1> (v3), std::get<2> (v3), std::get<2> (c3));
    CHECK (std::get<0> (v3) > 2.5f * std::get<0> (v1), "scanner: V3 is deeper than V1");
    CHECK (std::get<0> (v3) > 20.0f && std::get<0> (v3) < 120.0f, "scanner: V3 depth is a vibrato, not a pitch bend");
    CHECK (std::get<1> (v3) > 0.4f && std::get<1> (v3) < 0.56f, "scanner: vibrato keeps the level");
    CHECK (std::get<2> (c3) > std::get<2> (v3) + 3.0f, "scanner: chorus modes beat against the dry");
}

// --- Section engine (Milestone 9) --------------------------------------------------------
static void renderStereo (SynthCore& s, int frames, std::vector<float>& l, std::vector<float>& r)
{
    l.assign ((size_t) frames, 0.0f);
    r.assign ((size_t) frames, 0.0f);
    for (int pos = 0; pos < frames; pos += 128)
        s.render (l.data() + pos, r.data() + pos, std::min (128, frames - pos));
}

// Power-weighted spectral centroid (Hz) of x.
static float centroid (const std::vector<float>& x, float sr)
{
    double num = 0.0, den = 0.0;
    const size_t n = std::min<size_t> (x.size(), 4096);
    for (int k = 1; k < 512; ++k) // bins of 46.9 Hz up to 24 kHz
    {
        const double f = (double) k * sr / 1024.0;
        double re = 0.0, im = 0.0;
        for (size_t i = 0; i < n; ++i)
        {
            const double ph = kTwoPiD * f * (double) i / sr;
            re += x[i] * std::cos (ph);
            im += x[i] * std::sin (ph);
        }
        const double m = re * re + im * im; // power-weighted: faint high bins don't dominate
        num += m * f;
        den += m;
    }
    return (float) (num / std::max (den, 1e-12));
}

static void testSectionEngine()
{
    constexpr float sr = 48000.0f;
    auto make = [&] (bool brass) {
        auto s = std::make_unique<SynthCore>();
        s->setSampleRate (sr);
        s->params = patches::section (brass);
        return s;
    };
    auto rmsOf = [] (const std::vector<float>& x) {
        double e = 0.0;
        for (float v : x) e += (double) v * v;
        return (float) std::sqrt (e / (double) std::max<size_t> (1, x.size()));
    };
    // Dynamics: louder AND brighter; brass brightens much more than strings.
    float bright[2][2] {}, lvl[2][2] {};
    for (int fam = 0; fam < 2; ++fam)
        for (int k = 0; k < 2; ++k)
        {
            auto s = make (fam == 1);
            s->params.engine[0].sec.dynamics = k == 0 ? 0.2f : 1.0f;
            s->params.engine[0].sec.noise = 0.0f;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 24000, l, r);
            std::vector<float> m (l.begin() + 12000, l.end());
            bright[fam][k] = centroid (m, sr);
            lvl[fam][k] = rmsOf (m);
        }
    std::printf ("section: strings centroid %.0f -> %.0f Hz, brass %.0f -> %.0f Hz\n", bright[0][0], bright[0][1], bright[1][0], bright[1][1]);
    CHECK (lvl[0][1] > 3.0f * lvl[0][0] && lvl[1][1] > 3.0f * lvl[1][0], "section: Dynamics raises the level");
    CHECK (bright[0][1] > 1.5f * bright[0][0], "section: louder strings are brighter");
    CHECK (bright[1][1] / bright[1][0] > bright[0][1] / bright[0][0], "section: brass brightens faster than strings");
    CHECK (bright[1][1] > bright[0][1] && bright[1][0] < bright[0][0], "section: brass is darker than strings when soft, brighter when loud");

    // v0.7 brass (docs/BRASS-ANALYSIS.md).
    {
        // Time for the level (20 ms RMS) to come within 3 dB of its value at 0.8-1 s.
        auto rise3 = [&] (float dyn) {
            auto s = make (true);
            auto& sp = s->params.engine[0].sec;
            sp.dynamics = dyn;
            sp.attack = 0.9f;
            sp.looseness = 0.0f;
            sp.noise = 0.0f;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 48000, l, r);
            const std::vector<float> held (l.begin() + 38400, l.end());
            const float ref = rmsOf (held);
            for (size_t i = 0; i + 960 < l.size(); i += 96)
                if (rmsOf (std::vector<float> (l.begin() + (long) i, l.begin() + (long) i + 960)) > ref * 0.708f)
                    return (float) i / sr;
            return 1.0f;
        };
        const float loud = rise3 (0.9f), soft = rise3 (0.4f);
        std::printf ("section brass: -3 dB at %.0f ms (loud) / %.0f ms (soft)\n", loud * 1000.0f, soft * 1000.0f);
        CHECK (loud < 0.06f, "section brass: a loud attack is quick");
        CHECK (soft > 3.0f * loud, "section brass: soft notes start much more slowly");

        // The bell, not the note, sets the brightness: low notes keep their upper harmonics.
        float cLow = 0.0f, cHigh = 0.0f;
        for (int k = 0; k < 2; ++k)
        {
            auto s = make (true);
            s->params.engine[0].sec.dynamics = 0.6f;
            s->params.engine[0].sec.noise = 0.0f;
            s->noteOn (k == 0 ? 48 : 72, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 24000, l, r);
            (k == 0 ? cLow : cHigh) = centroid (std::vector<float> (l.begin() + 12000, l.end()), sr);
        }
        const float slope = std::log2 (cHigh / cLow) / 2.0f;
        std::printf ("section brass: centroid C3 %.0f Hz, C5 %.0f Hz (%.2f octave per octave)\n", cLow, cHigh, slope);
        CHECK (slope > 0.1f && slope < 0.65f, "section brass: brightness follows the note only partly (the bell)");

        // Bloom: < 0 starts brighter and settles, > 0 starts darker and builds; held tone unchanged.
        // Brightness here = energy of the first difference over energy (a high-frequency share), first
        // 85 ms vs 0.5-1 s; robust against the saturator, which squashes very narrow pulses.
        auto hf = [] (const float* x, int n) {
            double e = 0.0, d = 0.0;
            for (int i = 1; i < n; ++i) { e += (double) x[i] * x[i]; d += (double) (x[i] - x[i - 1]) * (x[i] - x[i - 1]); }
            return (float) std::sqrt (d / (e + 1e-20));
        };
        auto bloomBright = [&] (float bloom, float& early, float& late) {
            auto s = make (true);
            s->params.engine[0].sec.dynamics = 0.7f;
            s->params.engine[0].sec.noise = 0.0f;
            s->params.engine[0].sec.bloom = bloom;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 48000, l, r);
            early = hf (l.data() + 240, 4096);
            late = hf (l.data() + 24000, 24000);
        };
        float e0, l0, eS, lS, eB, lB;
        bloomBright (0.0f, e0, l0);
        bloomBright (-1.0f, eS, lS);
        bloomBright (1.0f, eB, lB);
        std::printf ("section brass bloom (HF share): off %.3f/%.3f, settle %.3f/%.3f, build %.3f/%.3f (early/late)\n", e0, l0, eS, lS, eB, lB);
        CHECK (eS > e0 * 1.03f && eB < e0 * 0.5f, "section brass: Bloom changes the start of the note");
        CHECK (std::abs (lS - l0) < 0.03f * l0 && std::abs (lB - l0) < 0.1f * l0, "section brass: Bloom leaves the held tone alone");
    }

    // v0.8 strings (docs/STRINGS-ANALYSIS.md).
    {
        auto rise3 = [&] (float dyn) {
            auto s = make (false);
            auto& sp = s->params.engine[0].sec;
            sp.dynamics = dyn;
            sp.attack = 0.35f;
            sp.looseness = 0.0f;
            sp.noise = 0.0f;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 72000, l, r);
            const std::vector<float> held (l.begin() + 57600, l.end());
            const float ref = rmsOf (held);
            for (size_t i = 0; i + 960 < l.size(); i += 96)
                if (rmsOf (std::vector<float> (l.begin() + (long) i, l.begin() + (long) i + 960)) > ref * 0.708f)
                    return (float) i / sr;
            return 1.5f;
        };
        const float loud = rise3 (1.0f), soft = rise3 (0.2f);
        std::printf ("section strings: -3 dB at %.0f ms (ff) / %.0f ms (p)\n", loud * 1000.0f, soft * 1000.0f);
        CHECK (loud < 0.12f, "section strings: a loud bow still speaks quickly");
        CHECK (soft > 3.0f * loud && soft < 0.8f, "section strings: soft notes swell in more slowly");

        // Bow scrape: the noise (with noise minus without; the tone is the same) stands out
        // at the start of the stroke much more than in the sustain.
        auto noiseToTone = [&] (int from, int len) {
            std::vector<float> l[2], r[2];
            for (int k = 0; k < 2; ++k)
            {
                auto s = make (false);
                s->params.engine[0].sec.dynamics = 0.5f;
                s->params.engine[0].sec.noise = k == 0 ? 0.0f : 0.5f;
                s->noteOn (60, 0.8f);
                renderStereo (*s, 48000, l[k], r[k]);
            }
            std::vector<float> tone (l[0].begin() + from, l[0].begin() + from + len), nz ((size_t) len);
            for (int i = 0; i < len; ++i)
                nz[(size_t) i] = l[1][(size_t) (from + i)] - l[0][(size_t) (from + i)];
            return rmsOf (nz) / std::max (1.0e-9f, rmsOf (tone));
        };
        const float early = noiseToTone (480, 4800), late = noiseToTone (28800, 19200);
        std::printf ("section strings: noise / tone %.1f dB (first 110 ms) vs %.1f dB (held)\n",
                     20.0f * std::log10 (early), 20.0f * std::log10 (late));
        CHECK (early > 3.0f * late, "section strings: the bow scrapes at the start of a note");

        // Width: the far channel hears each player a little later, so above 1 kHz the two
        // channels are far less alike than panning alone makes them.
        auto hiCorr = [&] (float width) {
            auto s = make (false);
            s->params.engine[0].sec.width = width;
            s->params.engine[0].sec.noise = 0.0f;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 24000, l, r);
            double lr = 0, ll = 0, rr = 0;
            for (size_t i = 6002; i < l.size(); ++i)
            {
                const double a = l[i] - 2.0 * l[i - 1] + l[i - 2], b = r[i] - 2.0 * r[i - 1] + r[i - 2]; // ~ +12 dB / octave
                lr += a * b; ll += a * a; rr += b * b;
            }
            return (float) (lr / std::sqrt (ll * rr + 1e-20));
        };
        const float c0 = hiCorr (0.0f), c7 = hiCorr (0.7f);
        std::printf ("section strings: high-band L/R correlation %.3f (Width 0) / %.3f (Width 0.7)\n", c0, c7);
        CHECK (c0 > 0.999f && c7 < 0.6f, "section strings: Width spreads the section like a room recording");
    }

    // Seating: several players are spread across the stereo field; Width 0 = mono.
    {
        float corr[2] {};
        for (int k = 0; k < 2; ++k)
        {
            auto s = make (false);
            s->params.engine[0].sec.width = k == 0 ? 0.0f : 1.0f;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 24000, l, r);
            double lr = 0, ll = 0, rr = 0;
            for (size_t i = 6000; i < l.size(); ++i) { lr += (double) l[i] * r[i]; ll += (double) l[i] * l[i]; rr += (double) r[i] * r[i]; }
            corr[k] = (float) (lr / std::sqrt (ll * rr + 1e-20));
        }
        CHECK (corr[0] > 0.999f, "section: Width 0 is mono");
        CHECK (corr[1] < 0.9f, "section: players are seated across the stereo field");
    }
    // Intonation: players out of tune beat against each other; at 0 (and no vibrato) they don't.
    {
        float move[2] {};
        for (int k = 0; k < 2; ++k)
        {
            auto s = make (false);
            auto& sp = s->params.engine[0].sec;
            sp.intonation = k == 0 ? 0.0f : 1.0f;
            sp.vibDepth = 0.0f;
            sp.noise = 0.0f;
            sp.width = 0.0f;
            sp.bodyMix = 0.0f;
            s->noteOn (60, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 96000, l, r);
            float lo = 1e9f, hi = 0.0f;
            for (size_t w = 24000; w + 2400 <= l.size(); w += 2400)
            {
                std::vector<float> seg (l.begin() + (long) w, l.begin() + (long) w + 2400);
                const float e = rmsOf (seg);
                lo = std::min (lo, e);
                hi = std::max (hi, e);
            }
            move[k] = 20.0f * std::log10 (hi / lo);
        }
        CHECK (move[0] < 0.5f && move[1] > 1.0f, "section: Intonation makes the players beat");
    }
    // Player budget: 64 player oscillators per instance -> with 16 voices, at most 4 players.
    {
        std::vector<float> l8, r8, l4, r4;
        auto a = make (false), b = make (false);
        a->params.maxVoices = b->params.maxVoices = 16;
        a->params.engine[0].sec.players = 8.0f;
        b->params.engine[0].sec.players = 4.0f;
        a->noteOn (60, 0.8f);
        b->noteOn (60, 0.8f);
        renderStereo (*a, 9600, l8, r8);
        renderStereo (*b, 9600, l4, r4);
        CHECK (l8 == l4, "section: 16 voices cap the players at 4");
    }
    // Body: switching the body in or out keeps the level within a few dB.
    {
        float e[2] {};
        for (int k = 0; k < 2; ++k)
        {
            auto s = make (false);
            s->params.engine[0].sec.bodyMix = (float) k;
            for (int n : { 48, 55, 60, 64 })
                s->noteOn (n, 0.8f);
            std::vector<float> l, r;
            renderStereo (*s, 48000, l, r);
            e[k] = rmsOf (std::vector<float> (l.begin() + 24000, l.end()));
        }
        CHECK (std::abs (20.0f * std::log10 (e[1] / e[0])) < 4.0f, "section: body is level-normalised");
    }
    // Stability: every family / body / extreme control, bend and glide: finite and bounded.
    for (int body = 0; body < SectionBodyCount; ++body)
    {
        auto s = make (body >= SectionBodyTrumpet);
        auto& sp = s->params.engine[0].sec;
        sp.body = body;
        sp.players = 8.0f;
        sp.dynamics = 1.0f;
        sp.brightness = 1.0f;
        sp.bite = 1.0f;
        sp.scoop = 1.0f;
        sp.attack = 1.0f;
        sp.noise = 1.0f;
        sp.intonation = 1.0f;
        sp.vibDepth = 1.0f;
        sp.bodyMix = 1.0f;
        s->params.glide = 0.2f;
        for (int n : { 0, 24, 48, 60, 72, 96, 120, 127 })
            s->noteOn (n, 1.0f);
        s->setPitchBend (-1.0f);
        const auto st = renderStats (*s, 24000);
        if (! (st.finite && st.peak <= 1.0f && std::abs (st.dc) < 0.02f))
            std::printf ("  body %d: finite %d peak %.3f dc %.4f\n", body, (int) st.finite, st.peak, st.dc);
        CHECK (st.finite && st.peak <= 1.0f && std::abs (st.dc) < 0.02f, "section: extreme settings stay finite and bounded");
    }
    // Other engines untouched by Section settings.
    {
        auto a = std::make_unique<SynthCore>(), b = std::make_unique<SynthCore>();
        for (auto* t : { a.get(), b.get() })
        {
            t->setSampleRate (sr);
            t->params = patches::pad();
        }
        b->params.engine[0].sec.players = 1.0f;
        b->params.engine[0].sec.family = SectionBrass;
        for (auto* t : { a.get(), b.get() })
            t->noteOn (60, 0.8f);
        const auto xa = renderMono (*a, 4800), xb = renderMono (*b, 4800);
        CHECK (xa == xb, "section settings don't touch an analog patch");
    }
}

int main()
{
    testDriveAddsHarmonics();
    testRotarySpeeds();
    testFxV04Character();
    testSeqGenerate();
    testInstantAttackAndWidth();
    testNoiseSwapMidNote();
    testIdleSkip();
    testIdleWaitsForEcho();
    testIdleArp();
    testShimmerDies();
    testBlepBank<f1> ("oscillator bank, one lane");
    testBlepBank<f4> ("oscillator bank, four lanes");
    testFxPowerSwitch();
    testOutputLimiter();
    testUnisonKeepsLevel();
    testVintageChorusIsWide();
    testArpOrdersAndTiming();
    testSeqSwingAndPitch();
    testSeqStepsProbabilityAndPolymetry();
    testSeqHoldSlideAndHostSync();
    testSeqRandomness();
    testSeqInTheSynth();
    testChordArpNotes();
    testSeqRateChangeAndOverlap();
    testEveryEffectRenders();
    testDelayAndReverbBehave();
    testCompressorReducesPeaks();
    testFxRoutingAndAux();
    testFxModulationByMacro();
    testFxSwapIsSafe();
    testFxDefaultsKeepLevel();
    testAllFilterTypesStable();
    testFilterResponses();
    testLowpassGateCloses();
    testSplitRoutingKeepsBothFilters();
    testLfoBasics();
    testFunctionsAndPresets();
    testRandomGenerators();
    testCombinators();
    testRoutingModulates();
    testGlobalVersusPolySources();
    testVoiceModulatorCycles();
    testModQuantize();
    testModulatedPatchSane();
    testFactoryWavetablesPlay();
    testWavetableNoAliasing();
    testPhaseTransformAndFoldRanges();
    testAllWavetableFeatures();
    testNoisesAndUtility();
    testCrossModBothWays();
    testEngineTypeSwitchWhileHeld();
    testWavImportSlicing();
    testDriveLevelIsSmooth();
    testOscillatorsBoundedAndCentred();
    testFiltersStable();
    testPolyphonyLimitAndRelease();
    testStealIsRespectedOnQuickRelease();
    testSustainPedal();
    testMonoLegato();
    testLegatoVelocityNoClick();
    testMetersAndDots();
    testHeavyPatchSane();
    testOrganEngine();
    testOrganScanner();
    testSectionEngine();
    if (failures == 0)
        std::printf ("All tests passed.\n");
    return failures == 0 ? 0 : 1;
}
