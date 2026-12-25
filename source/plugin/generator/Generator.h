#pragma once

// Patch generator (v0.10): builds a whole patch from a sound type and a style.
//
// How it works:
//   - A RECIPE (GeneratorSynth.cpp) is one way of building a type of sound ("two detuned
//     oscillators into a ladder filter", "a tine electric piano"...). Each recipe has a
//     weight per style; the seed picks one and then every setting inside a musical range.
//   - The style (StyleInfo) colours the recipe: brightness, drift, dirt, movement, space.
//   - The effects (GeneratorFx.cpp) are chosen separately, so the synth and FX sections can
//     be generated on their own and still fit together.
//   - Macros: 1 = Brightness, 2 = the recipe's character (synth section); 3 = the main
//     effect, 4 = Space (FX section). All start in the middle = the sound as designed
//     (unless noted), so each can go both ways.
//   - A variation keeps the patch's structure and nudges the settings that are in use. It
//     works on any sound, not only generated ones.
//   - The result is auditioned (rendered silently in a private instance) to match its level
//     to the factory presets; silent or broken results are thrown away and generated again.
//
// Everything here runs off the audio thread. Same request + same seed = same patch.

#include "../PresetManager.h"

#include <atomic>
#include <functional>
#include <memory>

namespace gen
{
enum Type { TypeBass, TypeChord, TypeKeys, TypeLead, TypePad, TypePluck, NumTypes };
enum Style { StyleCinematic, StyleClassical, StyleGospel, StyleJazz, StyleNeoSoul, StyleSynthwave, StylePop, StyleAmbient,
             StyleDowntempo, StyleWorship, NumStyles };

const char* typeName (int t);
const char* styleName (int s);
const char* styleHelp (int s); // one line for the help bar

// What the synth section is, for choosing effects that suit it.
enum Family { FamSynth, FamOrgan, FamStrings, FamBrass, FamEPiano, FamAcoustic, FamBell };

struct StyleInfo
{
    const char* name;
    const char* help;
    float bright;  // octaves added to filter cutoffs
    float drift;   // analog pitch wander
    float dirt;    // filter drive, distortion
    float motion;  // slow modulation
    float vinyl;   // chance of a quiet record-crackle layer
    float space;   // reverb send
    float size, decay; // reverb
    // Weights for the main effect.
    float wNone, wChorus, wVintage, wPhaser, wTremolo, wDelay, wTape, wDrive;
    float shimmer; // chance of the shimmer reverb
    const char* words; // first words of the patch names, comma separated
};
const StyleInfo& styleInfo (int s);

// Small seeded random generator: the same on every platform.
class Dice
{
public:
    explicit Dice (uint32_t seed) : s (seed * 2654435761u + 0x9E3779B9u) { for (int i = 0; i < 4; ++i) next(); }
    uint32_t next() noexcept
    {
        s += 0x9E3779B9u;
        uint32_t z = s;
        z = (z ^ (z >> 16)) * 0x85EBCA6Bu;
        z = (z ^ (z >> 13)) * 0xC2B2AE35u;
        return z ^ (z >> 16);
    }
    float u() noexcept { return (float) (next() >> 8) / 16777216.0f; }
    float range (float a, float b) noexcept { return a + (b - a) * u(); }
    bool chance (float p) noexcept { return u() < p; }
    int below (int n) noexcept { return (int) (next() % (uint32_t) std::max (1, n)); }
    float gauss() noexcept { return (u() + u() + u() - 1.5f) / 0.5f; } // about -3..3, sd 1
    template <typename T> T pick (std::initializer_list<T> l) noexcept { return *(l.begin() + below ((int) l.size())); }
    int weighted (const std::vector<float>& w) noexcept;

private:
    uint32_t s;
};

// Everything a recipe needs.
struct Ctx
{
    PresetBuilder& b;
    Dice& d;
    const StyleInfo& st;
    int type = 0, style = 0;
    int family = FamSynth;
    bool fxOnly = false;
    juce::String macro[4];   // names used
    juce::StringArray notes; // "How it's built" paragraphs. {param_id} shows the live value.

    // Cutoff in Hz in the style's brightness, varied by +/- spread octaves.
    float hz (float base, float spread = 0.4f) { return juce::jlimit (50.0f, 18000.0f, base * std::exp2 (st.bright + d.range (-spread, spread))); }
    // A time / rate / level varied by +/- spread octaves (no style).
    float about (float base, float spread = 0.35f) { return base * std::exp2 (d.range (-spread, spread)); }

    // A macro (0-based) that starts in the middle at the setting as designed: turning it
    // down goes `amount / 2` of the knob's range below, turning it up the same above.
    void centre (int m, const juce::String& dest, float amount);
    void name (int m, const juce::String& n) { macro[m] = n; }
    void note (const juce::String& text) { notes.add (text); }
};

struct Recipe
{
    const char* id;
    int type;
    const char* weights; // one digit per style, in the order of enum Style
    const char* nouns;   // last words of the patch names, comma separated
    void (*build) (Ctx&);
};
const std::vector<Recipe>& recipes();
void buildFx (Ctx& c); // the FX section for c.type / c.style / c.family

// ---------------------------------------------------------------------------
enum What { Everything = 0, SynthOnly, FxOnly };

struct Request
{
    What what = Everything;
    bool variation = false; // nudge the current sound instead of building a new one
    int type = -1, style = -1; // -1 = any
    uint32_t seed = 1;
    int avoid[2] { -1, -1 }; // recipes used last: picked again only if nothing else fits
};

struct Patch
{
    juce::ValueTree tree;
    juce::String name, category;
    int recipe = -1; // index in recipes()
    int type = 0, style = 0;
    juce::StringArray errors;
};

// Builds the patch (no level matching). `current` = the sound now: kept outside the section
// being generated; only used for SynthOnly, FxOnly and variations.
Patch make (const Request& r, const juce::ValueTree& current);

// Tree helpers (also used by the tests).
float treeValue (const juce::ValueTree& t, const juce::String& id, float fallback = 0.0f);
void setTreeValue (juce::ValueTree& t, const juce::String& id, float v);

// "How it's built" text with every {param_id} replaced by the patch's value, macros included,
// so the text stays true after edits and variations.
juce::String resolveNotes (const juce::String& text, const juce::ValueTree& tree);

// The whole "How it's built" text of a generated sound (empty if it wasn't generated).
juce::String describe (const juce::ValueTree& tree);

// Renders a patch silently in a private plugin instance and matches its level like the
// factory presets (4-note chord: -4 dBFS peak; one note for mono sounds: -7).
class Audition
{
public:
    Audition();
    ~Audition();
    struct Result
    {
        bool ok = false;
        float volume = 0.5f;    // Master Volume for the target level
        float peakDb = -100.0f; // true peak at full volume
    };
    void load (const juce::ValueTree& tree);         // message thread
    Result measure (const std::atomic<bool>& cancel); // any thread, after load()
    static constexpr int kMaxTries = 4;

private:
    std::unique_ptr<ChurchSynthProcessor> proc;
    double hold = 2.0;
    bool mono = false, bass = false;
};

// The generator as the editor uses it: builds, auditions and loads a patch, with undo.
// Message thread; takes about as long as loading a preset (0.05 - 0.2 s).
class Session
{
public:
    explicit Session (ChurchSynthProcessor& p) : proc (p) {}
    bool run (What what, bool variation, int type, int style, uint32_t seed = 0); // seed 0 = random
    void release() { audition.reset(); } // frees the private instance (panel closed)

private:
    ChurchSynthProcessor& proc;
    std::unique_ptr<Audition> audition;
    int last[2] { -1, -1 };
};
} // namespace gen
