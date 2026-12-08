import json, re, sys
src=open('/home/claude/church-synth/packs/Pack55BrassSection.cpp').read()
F=['body','players','pos','width','coarse','dyn','vel','wheel','ampVelo','bright','noise','vibDepth','vibRate','vibDelay','attack','blat','scoop','bloom','into','loose','bodyMix','release','send','room','stac','eqLow','eqP1','eqP2','eqP3','eqHigh']
S={}
for m in re.finditer(r'const Brs (k\w+)\s*\{([^}]*)\};',src):
    parts=[p.strip().rstrip('f') for p in m.group(2).split(',')]
    S[m.group(1)]={k:(parts[i] if i==0 else float(parts[i])) for i,k in enumerate(F)}
st=json.load(open('/home/claude/m55_stab.json')); pd=json.load(open('/home/claude/m55_pad.json')); so=json.load(open('/home/claude/m55_solo.json'))
rs=json.load(open('/home/claude/brass_stab_m.json')); rp=json.load(open('/home/claude/brass_pad_m.json')); ro=json.load(open('/home/claude/brass_solo_m.json'))
BODY={'SectionBodyTrumpet':'Trumpet','SectionBodyTrombone':'Trombone','SectionBodyHorn':'Horn','SectionBodyMuted':'Muted'}
P=[('Orchestral Brass Ensemble','kOrchEns','orchestral_brassenssemble','brassensemble_pad',None,'a sampled orchestral brass ensemble'),
('Orchestral Full Brass','kOrchFull','orchestral_fullbrass','orchestral_fullbrass_pad',None,'a sampled full orchestral brass patch'),
('Orchestral Trumpets','kOrchTpt','orchestral_trumpet_section','orchestral_trumpets_pad',None,'a sampled orchestral trumpet section'),
('Orchestral Trombones','kOrchTbn','orchestral_trombone_section','orchestral_trombones_pad',None,'a sampled orchestral trombone section'),
('Orchestral French Horns','kOrchHrn','orchestral_frenchhorn_section','orchestral_frenchhorns_pad',None,'a sampled orchestral French horn section'),
('Trumpets Staccato','kTptStac','orchestral_trumpet_section_stacatto',None,None,'the trumpet section\'s staccato articulation'),
('Trombones Staccato','kTbnStac','orchestral_trombone_section_staccato',None,None,'the trombone section\'s staccato'),
('French Horns Staccato','kHrnStac','orchestral_frenchhorn_section_stacatto',None,None,'the French horns\' staccato'),
('Studio Pop Horns','kPopHorns','pophorns_studiohorns',None,None,'a sampled pop horn section (studio horns library)'),
('Studio Bossa Horns','kBossa','studiohorns_littlebrazil',None,None,'a small, bright Latin-style studio horn section'),
('Studio Delta Horns','kDelta','studiohorns_missisipe_joint',None,None,'a small blues / juke-joint studio horn section'),
('Studio Uptown Horns','kUptown','studiohorns_sugarhill',None,None,'a hot 70s-soul studio horn section'),
('Solo Trumpet Warm','kSoloTptWarm',None,None,'trumpet_solo','a sampled solo trumpet'),
('Solo Trumpet Bright','kSoloTptBright',None,None,'trumpet2_solo','a second, brighter sampled solo trumpet'),
('Solo Trombone','kSoloTbn',None,None,'trombone_solo','a sampled solo trombone'),
('Studio Horns Pad','kStudioPad',None,'orchestral_studioHorns_pad',None,'the studio horn section playing soft, held chords'),
]
f0=lambda x: f'{x:.0f}'
out={}
for name,const,rst,rpd,rso,what in P:
    s=S[const]; L=[]
    kind='solo' if rso else 'stac' if s['stac']>0 else 'sec'
    L.append(f"Recipe: one Section engine in its Brass family, {int(s['players'])} player{'s' if s['players']>1 else ''} through the {BODY[s['body']]} bell{', Width %.2f' % s['width'] if s['players']>1 else ', Mono Legato'}. This preset recreates {what}: its controls were set by measuring renders of the same played parts ({'a legato solo line' if rso else 'soft held chords' if not rst else 'chord stabs' + (', soft held chords' if rpd else '')}) through the library and through Church Synth, and moving the controls until the two matched.")
    L.append(f"Dynamics: {s['dyn']:.2f} at velocity 64, velocity moves it by {s['vel']:.2f}, amp velocity {s['ampVelo']:.2f}; the mod wheel adds {s['wheel']:.2f}. Soft notes start slowly and dark, loud ones speak at once and blare, as real brass does.")
    L.append(f"Attack {s['attack']:.2f}, Blat {s['blat']:.2f}, Scoop {s['scoop']:.2f}, Bloom {s['bloom']:+.2f} ({'starts bright and settles' if s['bloom']<-0.05 else 'opens up as it sounds' if s['bloom']>0.05 else 'steady'}), Brightness {s['bright']:.2f}, breath {s['noise']:.2f}, Intonation {s['into']:.2f}, Looseness {s['loose']:.2f}, Body Mix {s['bodyMix']:.2f}. Vibrato depth {s['vibDepth']:.2f}.")
    if kind=='stac':
        L.append(f"Staccato: Env 2 (slow-starting curve, {s['stac']:.2f} s) pulls Dynamics down after the first tenth of a second, so the note dies away and darkens by itself whatever the key length; the amp envelope finishes it.")
    eq=[s['eqLow'],s['eqP2'],s['eqP3'],s['eqHigh']]
    if any(abs(e)>=0.5 for e in eq):
        L.append(f"Tone: a Param EQ (FX A1) finishes the match: {s['eqLow']:+.1f} dB low shelf (150 Hz), {s['eqP2']:+.1f} dB at 1.5 kHz, {s['eqP3']:+.1f} dB at 3.5 kHz, {s['eqHigh']:+.1f} dB high shelf (6 kHz).")
    L.append(f"Release {s['release']:.2f} s (the hall, send {s['send']:.2f}, carries the tail){'; a short wide room on the section (FX A2, %.2f)' % s['room'] if s['room']>0 else ''}.")
    m=[]
    if rst:
        o=st[name]; r=rs[rst]
        m.append(f"loud stabs reach full level in {f0(o['to -3 dB of peak (ms)'])} ms (library {f0(r['to -3 dB of peak (ms)'])})")
        m.append(f"brightness {f0(o['centroid 0-30 ms (Hz)'])} Hz at the start and {f0(o['centroid 250-450 ms (Hz)'])} Hz after 0.3 s (library {f0(r['centroid 0-30 ms (Hz)'])} / {f0(r['centroid 250-450 ms (Hz)'])})")
        m.append(f"notes fall 20 dB in {f0(o['release: ms to -20 dB'])} ms after you let go (library {f0(r['release: ms to -20 dB'])})")
        if kind=='stac': m.append(f"a held staccato note falls {o['long: peak over sustain (dB)']:.0f} dB below its peak (library {r['long: peak over sustain (dB)']:.0f})")
    if rpd:
        o=pd[name]; r=rp[rpd]
        m.append(f"a soft chord reaches full level in {f0(o['chord 1: to -3 dB of its max (ms)'])} ms (library {f0(r['chord 1: to -3 dB of its max (ms)'])})")
    if rso:
        o=so[name]; r=ro[rso]
        m.append(f"legato joins dip {abs(o['legato: level dip (dB)']):.0f} dB (library {abs(r['legato: level dip (dB)']):.0f}), the pitch arrives in {f0(o['legato: pitch arrives (ms)'])} ms (library {f0(r['legato: pitch arrives (ms)'])}), a re-started note speaks in {f0(o['restart: to -3 dB (ms)'])} ms (library {f0(r['restart: to -3 dB (ms)'])})")
    L.append("Measured on the same parts: " + '; '.join(m) + '.')
    L.append({'solo':"Try: play legato for slurs (the level dips at each join, like a player tonguing a slur); aftertouch adds vibrato; Macro 4 (Scoop).",
              'stac':"Try: play rhythmic figures; Macro 4 (Length) for longer notes.",
              'sec':"Try: the same chord at velocity 50 and 120: slow and dark vs quick and brassy. Macro 4 (Blat) for more bite on loud notes."}[kind])
    out[name]='\n\n'.join(L)
out.update({
'Orchestral Brass Swell':"Recipe: Orchestral Brass Ensemble (the tuned section) with its Dynamics lowered by 0.25 and Env 2 (a 2.2 s attack) pushing Dynamics back up while you hold: the section swells by itself from soft and dark to full and brassy. A slightly longer release.\n\nTry: hold a chord for a worship build; Macro 4 shortens the swell; the mod wheel adds more on top.",
'Horns and Trombones':"Recipe: two Section engines: Orchestral French Horns (tuned) on Engine 1 and Orchestral Trombones (tuned) an octave down on Engine 2: the warm low brass choir from one key.\n\nTry: slow chords in the middle of the keyboard; velocity brings in the trombones' brassy edge.",
'Trumpets over Trombones':"Recipe: two Section engines: Orchestral Trumpets (tuned) on Engine 1 and Orchestral Trombones (tuned) an octave down on Engine 2: a big-band line in octaves from one key.\n\nTry: play a melody; hit hard for the brassy accents.",
'Orchestral Brass Sfz':"Recipe: Orchestral Brass Ensemble with Dynamics starting low (0.2) and two envelopes on Dynamics: Env 2, a hit that dies in 0.35 s, and Env 3, a 2.5 s swell. Together: hit hard, drop back, crescendo: the film sforzando-crescendo.\n\nTry: hold a chord for two or three seconds.",
})
cpp=['// "How it\'s built" notes for Pack 5.5 (Brass Section). Generated from the tuned values and the','// measurements (tools/brass_analysis); edit freely.','','#include "Packs.h"','','#include <map>','','juce::String pack55Notes (const juce::String& presetName)','{','    static const std::map<juce::String, const char*> notes {']
for k,v in out.items(): cpp.append(f'        {{ "{k}", R"({v})" }},')
cpp+=['    };','    const auto it = notes.find (presetName);','    return it == notes.end() ? juce::String() : juce::String (it->second);','}','']
open('/home/claude/church-synth/packs/Pack55Notes.cpp','w').write('\n'.join(cpp))
print(out['Orchestral Trombones']); print(); print(out['Solo Trombone'])
