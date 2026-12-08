#pragma once

// Downloadable preset packs: built in code like the factory set, exported as
// .csp files by `cs_state_test --export-pack <dir>` (not compiled into the plugin).

#include "plugin/PresetManager.h"

#include <vector>

struct PresetPack
{
    const char* folder; // folder name inside Documents/Church Synth/Presets
    const std::vector<FactoryPreset>& (*presets)();
    juce::StringArray (*tags) (const juce::String& presetName);
    juce::String (*notes) (const juce::String& presetName);   // "How it's built"
};

const std::vector<FactoryPreset>& pack1Presets();
juce::StringArray pack1Tags (const juce::String& presetName);
juce::String pack1Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack2Presets();
juce::StringArray pack2Tags (const juce::String& presetName);
juce::String pack2Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack3Presets();
juce::StringArray pack3Tags (const juce::String& presetName);
juce::String pack3Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack4Presets();
juce::StringArray pack4Tags (const juce::String& presetName);
juce::String pack4Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack5Presets();
juce::StringArray pack5Tags (const juce::String& presetName);
juce::String pack5Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack6Presets();
juce::StringArray pack6Tags (const juce::String& presetName);
juce::String pack6Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack7Presets();
juce::StringArray pack7Tags (const juce::String& presetName);
juce::String pack7Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack8Presets();
juce::StringArray pack8Tags (const juce::String& presetName);
juce::String pack8Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack9Presets();
juce::StringArray pack9Tags (const juce::String& presetName);
juce::String pack9Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack10Presets();
juce::StringArray pack10Tags (const juce::String& presetName);
juce::String pack10Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack11Presets();
juce::StringArray pack11Tags (const juce::String& presetName);
juce::String pack11Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack12Presets();
juce::StringArray pack12Tags (const juce::String& presetName);
juce::String pack12Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack13Presets();
juce::StringArray pack13Tags (const juce::String& presetName);
juce::String pack13Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack14Presets();
juce::StringArray pack14Tags (const juce::String& presetName);
juce::String pack14Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack15Presets();
juce::StringArray pack15Tags (const juce::String& presetName);
juce::String pack15Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack4IIPresets();
juce::StringArray pack4IITags (const juce::String& presetName);
juce::String pack4IINotes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack5IIPresets();
juce::StringArray pack5IITags (const juce::String& presetName);
juce::String pack5IINotes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack45Presets();
juce::StringArray pack45Tags (const juce::String& presetName);
juce::String pack45Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack55Presets();
juce::StringArray pack55Tags (const juce::String& presetName);
juce::String pack55Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack16Presets();
juce::StringArray pack16Tags (const juce::String& presetName);
juce::String pack16Notes (const juce::String& presetName);
const std::vector<FactoryPreset>& pack17Presets();
juce::StringArray pack17Tags (const juce::String& presetName);
juce::String pack17Notes (const juce::String& presetName);

inline const std::vector<PresetPack>& presetPacks()
{
    static const std::vector<PresetPack> packs {
        { "Pack 1 - Keys, Strings and Synths", &pack1Presets, &pack1Tags, &pack1Notes },
        { "Pack 2 - Worship Elements", &pack2Presets, &pack2Tags, &pack2Notes },
        { "Pack 3 - Electric Pianos", &pack3Presets, &pack3Tags, &pack3Notes },
        { "Pack 4 - Orchestral Strings", &pack4Presets, &pack4Tags, &pack4Notes },
        { "Pack 5 - Brass", &pack5Presets, &pack5Tags, &pack5Notes },
        { "Pack 6 - Chorus Poly", &pack6Presets, &pack6Tags, &pack6Notes },
        { "Pack 7 - Grand Poly", &pack7Presets, &pack7Tags, &pack7Notes },
        { "Pack 8 - Ladder", &pack8Presets, &pack8Tags, &pack8Notes },
        { "Pack 9 - Vintage Poly", &pack9Presets, &pack9Tags, &pack9Notes },
        { "Pack 10 - Twin Layer", &pack10Presets, &pack10Tags, &pack10Notes },
        { "Pack 11 - Synthwave", &pack11Presets, &pack11Tags, &pack11Notes },
        { "Pack 12 - EDM", &pack12Presets, &pack12Tags, &pack12Notes },
        { "Pack 13 - Famous Sounds", &pack13Presets, &pack13Tags, &pack13Notes },
        { "Pack 14 - Special FX", &pack14Presets, &pack14Tags, &pack14Notes },
        { "Pack 15 - Acoustic Pianos", &pack15Presets, &pack15Tags, &pack15Notes },
        // Packs 4 and 5 rebuilt on the Section engine (v0.6); the originals stay as they are.
        { "Pack 4 II - Orchestral Strings (Section engine)", &pack4IIPresets, &pack4IITags, &pack4IINotes },
        { "Pack 5 II - Brass (Section engine)", &pack5IIPresets, &pack5IITags, &pack5IINotes },
        // December 2026 update: the reference sounds from the strings / brass work, recreated on the Section engine.
        { "Pack 4.5 - Strings Section", &pack45Presets, &pack45Tags, &pack45Notes },
        { "Pack 5.5 - Brass Section", &pack55Presets, &pack55Tags, &pack55Notes },
        { "Pack 16 - Electric Piano 73", &pack16Presets, &pack16Tags, &pack16Notes },
        { "Pack 17 - Organ", &pack17Presets, &pack17Tags, &pack17Notes },
    };
    return packs;
}
