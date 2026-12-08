import json, re
src=open('/home/claude/church-synth/packs/Pack45StringsSection.cpp').read()
F=['body','players','pos','width','coarse','dyn','vel','wheel','ampVelo','bright','noise','vibDepth','vibRate','vibDelay','attack','bite','into','loose','bodyMix','decay','sustain','release','send','eqLow','eqP1','eqP2','eqP3','eqHigh']
S={}
for m in re.finditer(r'const Str (k\w+)\s*\{([^}]*)\};',src):
    parts=[p.strip().rstrip('f') for p in m.group(2).split(',')]
    S[m.group(1)]={k:(parts[i] if i==0 else float(parts[i])) for i,k in enumerate(F)}
ours=json.load(open('/home/claude/m45.json')); ref=json.load(open('/home/claude/str_ref_m.json'))
BODY={'SectionBodyViolin':'Violin','SectionBodyViola':'Viola','SectionBodyCello':'Cello','SectionBodyEnsemble':'Ensemble','SectionBodyBass':'Bass'}
P=[ # preset, const, ref, what it is
('Scoring Ensemble','kScoringEns','Strings_Full_Strings','a sampled full string ensemble recorded on a scoring stage'),
('Scoring Violins I','kScoringVln1','Strings_Violins1','the first violins of that scoring-stage library'),
('Scoring Violins II','kScoringVln2','Strings_Violins2','its second violins'),
('Scoring Violas','kScoringVla','Strings_Violas','its viola section'),
('Scoring Cellos','kScoringVc','Strings_Cellos','its cello section'),
('Studio Wood Room','kStudioWood','StudioStrings_AbbeyWood','a sampled studio string ensemble recorded close in a wooden room'),
('Studio Park Hall','kStudioPark','StudioStrings_EdenPark','a second studio ensemble, brighter and in a bigger room'),
('Studio Violins','kStudioVln','StudioStrings_Violins','the studio library\'s violins'),
('Studio Violas','kStudioVla','StudioStrings_Violas','the studio library\'s violas'),
('Studio Cellos','kStudioVc','StudioStrings_Cellos','the studio library\'s cellos'),
('Small Section Long','kSmallLong','pocketStrings_long','a small, intimate sampled section played from the mod wheel (its long notes without vibrato)'),
('Small Section Vibrato','kSmallVib1','pocketStrings_vib1_long','the small section\'s long notes with vibrato'),
('Small Section Espressivo','kSmallVib2','pocketStrings_vib2_long','the small section\'s long notes with its second, more intense vibrato'),
('Small Section Short','kSmallShort','pocketStrings_short','the small section\'s short bowed notes'),
('Small Section Pluck','kSmallPluck','pocketStrings_pluck','the small section\'s pizzicato'),
]
def f(x,n=0): return f'{x:.{n}f}'
def g(d,k):
    v=d.get(k); return v
out={}
for name,const,r,what in P:
    s=S[const]; o=ours[name]; R=ref[r]; short=name in ('Small Section Short','Small Section Pluck')
    wheel = name.startswith('Small Section') and not short
    lines=[]
    lines.append(f"Recipe: one Section engine, {int(float(s['players']))} players on the {BODY[s['body']]} body, Width {s['width']:.2f}. This preset recreates {what}: every control below was set by measuring renders of the same played part through the library and through Church Synth, and moving the controls until the two matched.")
    if wheel:
        lines.append(f"Dynamics: {s['dyn']:.2f} with the mod wheel down, the wheel adds {s['wheel']:.2f}; velocity only nudges it ({s['vel']:.2f}), like the library, which is played from the wheel.")
    else:
        lines.append(f"Dynamics: {s['dyn']:.2f} at velocity 64, velocity moves it by {s['vel']:.2f}, plus amp velocity {s['ampVelo']:.2f}; the mod wheel adds {s['wheel']:.2f} on top.")
    lines.append(f"Bow: Attack {s['attack']:.2f}, Bite {s['bite']:.2f}, Looseness {s['loose']:.2f}, Intonation {s['into']:.2f}. Vibrato: depth {s['vibDepth']:.2f}, rate {s['vibRate']:.2f}, fading in after {s['vibDelay']:.2f} s. Brightness {s['bright']:.2f}, Body Mix {s['bodyMix']:.2f}, bow noise {s['noise']:.2f} (kept at or below the library's).")
    eq=[s['eqLow'],s['eqP2'],s['eqP3'],s['eqHigh']]
    if any(abs(e)>=0.5 for e in eq):
        lines.append(f"Tone: a Param EQ (FX A1) finishes the match: {s['eqLow']:+.1f} dB low shelf (150 Hz), {s['eqP2']:+.1f} dB at 1.5 kHz, {s['eqP3']:+.1f} dB at 3.5 kHz, {s['eqHigh']:+.1f} dB high shelf (6 kHz).")
    if short:
        lines.append(f"Env Amp: decay {s['decay']:.2f} s, no sustain, release {s['release']:.2f} s; hall send {s['send']:.2f}.")
    else:
        lines.append(f"Env Amp release {s['release']:.2f} s; hall send {s['send']:.2f}.")
    m=[]
    if not short:
        m.append(f"a chord from silence reaches full level in {f(o['mf chord: onset to -3 dB of held (ms)'])} ms (library {f(R['mf chord: onset to -3 dB of held (ms)'])})")
        if not wheel:
            m.append(f"a pp chord is {abs(o['pp vs mf chord level (dB)']):.0f} dB below an mf one (library {abs(R['pp vs mf chord level (dB)']):.0f})")
        m.append(f"vibrato {o['vibrato held (cents sd)']:.0f} cents at {o['vibrato held rate (Hz)']:.1f} Hz (library {R['vibrato held (cents sd)']:.0f} at {R['vibrato held rate (Hz)']:.1f})")
        m.append(f"brightness {f(o['mf chord: held brightness (Hz)'])} Hz (library {f(R['mf chord: held brightness (Hz)'])})")
        m.append(f"notes die 20 dB in {f(o['release: ms to -20 dB'])} ms after you let go (library {f(R['release: ms to -20 dB'])})")
    else:
        m.append(f"a short note peaks in {f(o['short: onset to -3 dB of peak (ms)'])} ms (library {f(R['short: onset to -3 dB of peak (ms)'])}) and falls 20 dB in {f(o['short: time to -20 dB from peak (ms)'])} ms (library {f(R['short: time to -20 dB from peak (ms)'])})")
        m.append(f"ghost notes sit {abs(o['short: ghost (vel <= 45) vs accent (vel >= 85) level (dB)']):.0f} dB below accents (library {abs(R['short: ghost (vel <= 45) vs accent (vel >= 85) level (dB)']):.0f})")
        m.append(f"brightness {f(o['mf chord: held brightness (Hz)'])} Hz (library {f(R['mf chord: held brightness (Hz)'])})")
    lines.append("Measured on the same part: " + '; '.join(m) + '.')
    tr = "Try: the mod wheel to swell held chords; Macro 1 (Brightness), Macro 3 (Vibrato), Macro 4 (Attack)." if not short else "Try: Macro 4 (Length) for longer or shorter notes; Macro 1 (Brightness)."
    if wheel: tr="Try: hold a chord and ride the mod wheel: it is the dynamics, like the library. Macro 3 (Vibrato), Macro 4 (Attack)."
    lines.append(tr)
    out[name]='\n\n'.join(lines)
extra={
'Scoring Ensemble Pad':"Recipe: Scoring Ensemble (the tuned scoring-stage section) turned into a worship pad: a slower bow (Attack lowered by 0.15), velocity counts less (0.6) and the mod wheel more (0.5), the vibrato fades in later (0.6 s), a longer release (0.45 s) and more hall.\n\nLesson: the same players and body can be a section or a pad: the difference is in how the notes start and end, and how much the room carries them.\n\nTry: hold chords and swell them with the mod wheel; Macro 2 for more space.",
'Scoring Spiccato':"Recipe: Scoring Ensemble played off the string: a fast Attack (0.75), some Bite, no vibrato, tight Looseness, and a short Env Amp (0.25 s decay, no sustain, 0.15 s release).\n\nLesson: spiccato is not a different instrument, just a different bow stroke: quick start, no sustain, and no time for vibrato.\n\nTry: play repeated eighths; Macro 4 (Length) makes the notes longer or shorter.",
'Studio Octave Lines':"Recipe: two Section engines: Studio Violins (tuned) on Engine 1 and Studio Cellos (tuned) an octave down on Engine 2. One key plays a line in octaves, like a studio arrangement doubling the melody.\n\nTry: play a melody in the middle of the keyboard; the mod wheel swells both sections together.",
'Small Section Swell':"Recipe: Small Section Vibrato with its Dynamics lowered by 0.3 and Env 2 (a 2.5 s attack) pushing Dynamics back up while you hold the chord: the section swells by itself. The mod wheel still adds on top.\n\nTry: hold a chord and let it grow; Macro 4 shortens the swell.",
'Studio Hall Wide':"Recipe: Studio Wood Room (tuned) with Width at full, a longer release and a big hall (size 0.9, decay 0.8) with more send: the same players moved to a concert hall.\n\nLesson: the room is part of the sound of a recorded section: the same notes feel bigger and slower in a larger space.\n\nTry: slow chords and endings; Macro 2 for even more space.",
}
out.update(extra)
cpp=['// "How it\'s built" notes for Pack 4.5 (Strings Section). Generated from the tuned values and the','// measurements (see tools/brass_analysis/bake.py and the decisions log); edit freely.','','#include "Packs.h"','','#include <map>','','juce::String pack45Notes (const juce::String& presetName)','{','    static const std::map<juce::String, const char*> notes {']
for k,v in out.items():
    cpp.append(f'        {{ "{k}", R"({v})" }},')
cpp+=['    };','    const auto it = notes.find (presetName);','    return it == notes.end() ? juce::String() : juce::String (it->second);','}','']
open('/home/claude/church-synth/packs/Pack45Notes.cpp','w').write('\n'.join(cpp))
print(out['Scoring Violins I'])
