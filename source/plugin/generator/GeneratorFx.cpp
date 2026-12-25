// The generator's effects section. Bus A: tone (drive), the main effect, an echo;
// Aux 1: the reverb. Bus B stays free for the player's own effects.
// Macro 3 = the main effect, Macro 4 = Space (reverb send). At most four effects, so the
// section stays light.

#include "Generator.h"

#include "../PresetHelpers.h"

using namespace presethelpers;

namespace gen
{
namespace
{
juce::String slotId (int slot, int knob) { return juce::String ("fx_") + kSlot[slot] + "_p" + juce::String (knob + 1); }

void driveFx (Ctx& c, int slot, float amount, float mix)
{
    const int type = c.d.pick ({ 2, 3, 3, 14 }); // tube, tape, tape, saturate
    c.b.fx (slot, FxDistortion, { { 0, ((float) type + 0.5f) / 16.0f }, { 1, amount }, { 10, mix } });
}

const char* divisionName (int d) { return d == kDiv4 ? "quarter note" : d == kDiv8D ? "dotted eighth" : d == kDiv8 ? "eighth note" : "dotted quarter"; }

// The echo. Returns its slot's mix knob for the macro.
void echo (Ctx& c, int slot, bool tape, float mix)
{
    auto& b = c.b; auto& d = c.d;
    const int div = c.style == StyleWorship || c.style == StylePop ? d.pick ({ kDiv8D, kDiv8D, kDiv4 })
                    : c.style == StyleAmbient || c.style == StyleCinematic ? d.pick ({ kDiv4, kDiv8D, kDiv4D })
                                                                           : d.pick ({ kDiv8D, kDiv8, kDiv4 });
    const float fb = d.range (0.25f, 0.42f) + (c.style == StyleAmbient ? 0.1f : 0.0f);
    if (tape)
        b.fx (slot, FxTapeEcho, { { 0, syncKnob (div) }, { 2, fb }, { 3, d.range (0.2f, 0.4f) }, { 4, d.range (0.25f, 0.5f) }, { 5, 0.9f }, { 7, mix } });
    else
        b.fx (slot, FxDelay, { { 0, syncKnob (div) }, { 2, fb }, { 3, d.range (0.2f, 0.32f) }, { 4, d.range (0.5f, 0.7f) }, { 6, d.chance (0.6f) ? 1.0f : 0.0f }, { 7, mix } });
    b.set (juce::String ("fx_") + kSlot[slot] + "_sync", 1.0f);
    c.note (juce::String (tape ? "A tape echo" : "An echo") + " repeats every " + divisionName (div)
            + " in time with the song" + (tape ? "; the tape's wow and flutter keep the repeats from sounding digital." : ", filtered so the repeats sit behind the notes."));
}
} // namespace

void buildFx (Ctx& c)
{
    auto& b = c.b; auto& d = c.d;
    const auto& st = c.st;
    const bool bass = c.type == TypeBass, lead = c.type == TypeLead, pluck = c.type == TypePluck, pad = c.type == TypePad;
    c.note ("Effects:");

    // --- Organ: the scanner chorus and the rotary speaker are part of the instrument. ---
    if (c.family == FamOrgan)
    {
        const int mode = c.style == StyleJazz ? d.pick ({ 5, 5, 3, 2 }) : d.pick ({ 5, 5, 4 });
        const float dirt = juce::jlimit (0.05f, 0.7f, d.range (0.1f, 0.3f) + st.dirt + (lead || c.type == TypeChord ? 0.2f : 0.0f));
        if (bass)
            b.fx (0, FxRotary, { { 4, 0.3f }, { 5, dirt * 0.7f }, { 6, 0.4f } });
        else
        {
            b.fx (0, FxOrganScanner, { { 0, ((float) mode + 0.5f) / 6.0f } });
            b.fx (1, FxRotary, { { 5, dirt }, { 6, d.range (0.65f, 0.9f) } });
        }
        const auto speed = slotId (bass ? 0 : 1, 0);
        c.name (2, "Fast Rotary");
        b.route ("Macro 3", speed, 1.0f).route ("Mod Wheel", speed, 1.0f);
        c.note (juce::String (bass ? "" : "the Organ Scanner (chorus / vibrato), then ") + "the rotary speaker. Macro 3 or the mod wheel past half way switches the rotary to fast; it takes a moment to speed up, as the real one does. Macro 3 starts at zero here.");
        const float send = bass ? 0.04f : pad ? st.space * 0.9f : 0.06f + st.space * 0.3f;
        hall (b, send, pad ? st.size : 0.5f, pad ? st.decay : 0.45f);
        c.name (3, "Space");
        c.centre (3, "fx_aux_send", 0.5f);
        c.note (pad ? "A hall carries the swell." : "A little room around it.");
        return;
    }

    const bool natural = c.family == FamStrings || c.family == FamBrass || c.family == FamAcoustic;
    std::vector<float> w { st.wNone, st.wChorus, st.wVintage, st.wPhaser, st.wTremolo, st.wDelay, st.wTape, st.wDrive };
    if (natural) // real instruments: rooms and echoes, hardly any modulation
    {
        w[0] += 5.0f;
        w[1] *= 0.3f; w[2] *= 0.15f; w[3] *= 0.15f; w[4] *= 0.3f; w[7] *= 0.3f;
    }
    if (c.family == FamEPiano)
    {
        w[1] *= 1.5f; w[3] *= 1.6f; w[4] *= 2.5f; w[5] *= 0.6f; w[0] *= 0.6f;
    }
    if (bass)
    {
        w = { 5.0f + (natural ? 6.0f : 0.0f), 0.5f * st.wChorus, 0.35f * st.wVintage, 0.2f * st.wPhaser, 0.0f, 0.0f, 0.0f, 1.5f * st.wDrive + 0.5f };
    }
    if (lead)
    {
        w[5] += 2.5f; w[6] *= 1.5f; w[4] = 0.0f; w[3] *= 0.4f;
    }
    if (pluck)
    {
        w[5] += 2.0f; w[6] *= 1.4f; w[3] *= 0.5f; w[7] *= 0.3f;
    }
    if (pad)
        w[4] *= 0.3f;
    if (c.fxOnly)
        w[0] *= 0.2f; // asked for effects: give some
    const int main = d.weighted (w);

    // Glue: a little compression for bass and stabs, gentle saturation for the dirty styles.
    int slot = 0;
    const float dirtChance = natural ? st.dirt * 0.5f : st.dirt * 1.8f;
    if (bass || (c.type == TypeChord && d.chance (0.4f)))
    {
        b.fx (slot, FxCompressor, { { 0, 0.55f }, { 1, d.range (0.3f, 0.45f) }, { 2, 0.35f }, { 3, 0.45f } });
        c.note ("a compressor evens out loud and soft notes, so it sits still in the mix.");
        ++slot;
    }
    else if (main != 7 && d.chance (dirtChance))
    {
        driveFx (c, slot, d.range (0.08f, 0.2f), d.range (0.25f, 0.45f));
        c.note ("a touch of saturation ({fx_a1_p11} mixed in): extra harmonics that make it feel warmer and closer.");
        ++slot;
    }

    bool echoed = false;
    auto m3 = [&c] (const char* name, const juce::String& dest, float amount) { c.name (2, name); c.centre (2, dest, amount); };
    switch (main)
    {
        case 1:
            b.fx (slot, FxChorus, { { 1, d.range (0.22f, 0.36f) }, { 2, d.range (0.3f, 0.5f) }, { 7, bass ? 0.2f : d.range (0.28f, 0.45f) } });
            m3 ("Chorus", slotId (slot, 7), 0.7f);
            c.note ("a chorus: slightly delayed copies whose delay keeps moving, heard as width and a gentle shimmer.");
            break;
        case 2:
            vintageChorus (b, slot, d.pick ({ 0, 0, 1, 2 }), bass ? 0.3f : d.range (0.4f, 0.55f));
            b.set (slotId (slot, 6), juce::jlimit (0.0f, 0.6f, 0.2f + 0.4f * st.bright));
            m3 ("Chorus", slotId (slot, 4), 0.7f);
            c.note ("the Vintage Chorus, the dark, swirling chorus of early 80s polysynths. Left and right move in opposite directions, so it's very wide.");
            break;
        case 3:
            b.fx (slot, FxPhaser, { { 1, d.range (0.25f, 0.45f) }, { 3, d.range (0.35f, 0.6f) }, { 4, d.range (0.1f, 0.2f) }, { 5, d.pick ({ 0.15f, 0.25f }) }, { 7, d.range (0.3f, 0.45f) } });
            m3 ("Phaser", slotId (slot, 7), 0.6f);
            c.note ("a slow phaser: moving notches in the tone. Turn it up for the 70s electric piano sound.");
            break;
        case 4:
            tremolo (b, slot, d.range (0.3f, 0.6f), d.range (0.25f, 0.42f));
            m3 ("Tremolo", slotId (slot, 0), 0.8f);
            c.note ("a stereo tremolo that moves the sound gently from side to side, like the suitcase electric pianos.");
            break;
        case 5:
        case 6:
            echo (c, slot, main == 6, d.range (0.2f, 0.32f) * (pad ? 0.8f : 1.0f));
            m3 ("Echo", slotId (slot, 7), 0.45f);
            echoed = true;
            break;
        case 7:
            driveFx (c, slot, d.range (0.2f, 0.4f), d.range (0.4f, 0.7f));
            m3 ("Drive", slotId (slot, 1), 0.45f);
            c.note ("a warm distortion that thickens the sound; play harder and it bites.");
            break;
        default: // no main effect: Macro 3 still offers one
            b.fx (slot, FxChorus, { { 1, 0.28f }, { 2, 0.4f }, { 7, 0.0f } });
            c.name (2, "Add Chorus");
            b.route ("Macro 3", slotId (slot, 7), 0.45f);
            c.note ("no main effect, on purpose. A chorus is loaded but silent: Macro 3 brings it in (it starts at zero here).");
            break;
    }
    ++slot;
    if (main != 0)
        b.set ("macro3", 0.5f);

    // A second, quieter echo behind leads, plucks and spacious styles.
    const float echoChance = bass ? 0.0f : (lead || pluck ? 0.55f : 0.15f) + 0.25f * (st.space - 0.25f);
    if (! echoed && slot < 3 && ! (c.style == StyleClassical || c.style == StyleJazz) && d.chance (echoChance))
        echo (c, slot, d.chance (st.wTape / (st.wTape + st.wDelay + 0.01f)), d.range (0.12f, 0.2f));

    // --- The reverb ---
    float send = st.space;
    if (bass) send *= 0.12f;
    if (lead) send *= 0.75f;
    if (pluck) send *= 0.85f;
    if (c.type == TypeKeys) send *= 0.7f;
    if (c.type == TypeChord) send *= 0.75f;
    if (natural && ! bass) send = std::max (send, 0.22f);
    send = juce::jlimit (0.02f, 0.7f, c.about (send, 0.3f));
    const float size = juce::jlimit (0.3f, 1.0f, st.size + d.range (-0.08f, 0.08f)), decay = juce::jlimit (0.35f, 0.85f, st.decay + d.range (-0.07f, 0.07f));
    const bool shim = ! bass && ! natural && (pad || pluck || lead || c.family == FamBell || c.type == TypeKeys) && d.chance (st.shimmer);
    if (shim)
    {
        shimmer (b, send * 0.85f, d.range (0.25f, 0.45f), std::min (decay, 0.72f));
        c.note ("a shimmer reverb: the tail is pitched up an octave and fed back, so chords grow a halo.");
    }
    else
    {
        hall (b, send, size, decay);
        b.set ("fx_x1_p9", d.range (0.3f, 0.6f)).set ("fx_x1_p11", juce::jlimit (0.0f, 0.4f, 0.15f + 0.2f * st.bright));
        c.note (bass ? "just a trace of room, so the low end stays dry and clear."
                     : size > 0.75f ? "a large hall on the Aux bus. Only a copy of the sound is sent there, so the dry sound stays clear."
                                    : "a small, warm room on the Aux bus, enough to take it out of the box.");
    }
    c.name (3, "Space");
    c.centre (3, "fx_aux_send", 0.55f);
}
} // namespace gen
