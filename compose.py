"""Original music for Legends Smash Wars.

Nine looping cues written in a heroic-orchestral adventure style (brass fanfares, marching low brass, tremolo-style string
ostinatos, choir, timpani).  Every melody, chord progression and rhythm below is original; nothing here reproduces or
lightly rewrites an existing film theme.  Output: ../source/music_data.h (one Song per track, parsed at runtime by synth.c).

Run: python3 compose.py
"""
import os, re, sys

NAMES = ["C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"]
BASE = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
BAR = 16          # ticks per bar (sixteenth notes in 4/4)

def midi(n):
    m = re.fullmatch(r"([A-G])([#b]?)(\d)", n); assert m, n
    return 12 * (int(m[3]) + 1) + BASE[m[1]] + {"#": 1, "b": -1, "": 0}[m[2]]
def name(m): return "%s%d" % (NAMES[m % 12], m // 12 - 1)

def chord_tones(ch):
    m = re.fullmatch(r"([A-G][#b]?)(m|7)?", ch); assert m, ch
    root = midi(m[1] + "3") % 12; q = m[2] or ""
    t = [0, 3 if q == "m" else 4, 7]
    if q == "7": t.append(10)
    return [(root + x) % 12 for x in t], root

def tokens(s):
    out = []
    for tok in s.split():
        m = re.fullmatch(r"(r|[A-G][#b]?\d)(?::(\d+))?", tok); assert m, tok
        out.append((m[1], int(m[2] or 1)))
    return out
def ticks(s): return sum(d for _, d in tokens(s))

def at_octave(pc, octave):                       # pitch class -> note name in a given octave
    return name(12 * (octave + 1) + pc)

# ------------------------------------------------------------------ accompaniment builders
def merge(chords):
    out = []
    for c in chords:
        if out and out[-1][0] == c and out[-1][1] < 32: out[-1][1] += BAR
        else: out.append([c, BAR])
    return out

def pad(chords, voice, octave=3):                # one sustained chord tone per bar (merged across repeats)
    toks = []
    for c, d in merge(chords):
        pcs, root = chord_tones(c); pc = pcs[voice % len(pcs)]
        note = at_octave(pc, octave if pc >= root else octave + 1)
        toks.append("%s:%d" % (note, d))
    return " ".join(toks)

def bass(chords, pattern, octave=2):
    out = []
    for c in chords:
        pcs, root = chord_tones(c); R = at_octave(root, octave); F = at_octave(pcs[2], octave if pcs[2] >= root else octave + 1); O = at_octave(root, octave + 1)
        toks = []
        for t in pattern.split():
            toks.append({"R": R, "F": F, "O": O}[t[0]] + t[1:] if t[0] in "RFO" else t)
        out.append(" ".join(toks))
    return " ".join(out)

def arp(chords, order, step, octave):            # cycles through chord tones in `step`-tick notes
    out = []
    for c in chords:
        pcs, root = chord_tones(c); notes = []
        for k in range(BAR // step):
            idx = order[k % len(order)]; pc = pcs[idx % len(pcs)]; oc = octave + (idx // len(pcs))
            notes.append("%s:%d" % (at_octave(pc, oc if pc >= root else oc + 1), step))
        out.append(" ".join(notes))
    return " ".join(out)

def stabs(chords, voice, pattern, octave=4):     # pattern uses X for the chord tone, r:n for rests
    out = []
    for c in chords:
        pcs, root = chord_tones(c); pc = pcs[voice % len(pcs)]
        out.append(pattern.replace("X", at_octave(pc, octave if pc >= root else octave + 1)))
    return " ".join(out)

def tr(seq, semis):
    out = []
    for t, d in tokens(seq):
        out.append("%s:%d" % (t if t == "r" else name(midi(t) + semis), d))
    return " ".join(out)

def silent(bars): return "r:%d" % (BAR * bars)

# ------------------------------------------------------------------ songs
SONGS = []
def song(name_, bpm, chords, melody, scale, extra, parts, drums):
    mel_bars = melody if isinstance(melody, list) else melody
    for i, b in enumerate(mel_bars):                          # sanity: every bar must be exactly one bar long, notes in key
        assert ticks(b) == BAR, (name_, i + 1, b, ticks(b))
        pcs, _ = chord_tones(chords[i])
        for t, d in tokens(b):
            if t != "r" and midi(t) % 12 not in scale and midi(t) % 12 not in pcs and midi(t) % 12 not in extra:
                print("  note outside key: %s bar %d %s" % (name_, i + 1, t))
    assert len(chords) == len(mel_bars), (name_, len(chords), len(mel_bars))
    for d in drums: assert len(d) == BAR, (name_, d)
    assert len(drums) == len(chords), (name_, len(drums), len(chords))
    SONGS.append(dict(name=name_, bpm=bpm, parts=parts, drums="".join(drums), bars=len(chords)))

def pcs_of(*n): return {BASE[x[0]] + {"#": 1, "b": -1, "": 0}[x[1:]] for x in n}

# ---- TITLE: heroic fanfare in E-flat major
T_CH = ["Eb", "Eb", "Cm", "Ab", "Bb", "Bb", "Eb", "Eb", "Eb", "Ab", "Fm", "Bb", "Cm", "Ab", "Bb", "Eb"]
T_ML = ["Bb4:3 r:1 Eb5:6 Bb4:2 Eb5:4", "G5:8 F5:4 Eb5:4", "C5:3 r:1 Eb5:4 G5:4 C6:4", "Bb5:6 Ab5:2 G5:8",
        "F5:3 r:1 Bb5:6 F5:2 D5:4", "F5:6 D5:2 Bb4:8", "Eb5:4 G5:4 Bb5:4 Eb6:4", "Eb6:12 r:4",
        "G4:3 r:1 Bb4:6 G4:2 Eb5:4", "Ab4:4 C5:4 Eb5:4 Ab5:4", "F5:6 Eb5:2 C5:4 Ab4:4", "D5:4 F5:4 Bb5:8",
        "C6:6 Bb5:2 G5:4 Eb5:4", "Eb5:4 C5:4 Ab4:4 C5:4", "D5:4 F5:4 D5:4 Bb4:4", "Eb5:12 Bb4:4"]
mel = " ".join(T_ML)
song("title", 88, T_CH, T_ML, pcs_of("Eb", "F", "G", "Ab", "Bb", "C", "D"), set(), [
    ("I_TRUMP", 0.46, 0.0, mel),
    ("I_HORN", 0.40, -0.25, tr(mel, -12)),
    ("I_STR", 0.20, -0.5, pad(T_CH, 0, 3)), ("I_STR", 0.20, 0.5, pad(T_CH, 1, 3)), ("I_STR", 0.20, 0.0, pad(T_CH, 2, 3)),
    ("I_BASS", 0.55, 0.0, bass(T_CH, "R:8 R:4 F:4")),
    ("I_HARP", 0.30, 0.35, silent(8) + " " + arp(T_CH[8:], [0, 1, 2, 3, 2, 1], 2, 4)),
    ("I_BELL", 0.16, 0.5, " ".join(["Bb5:16" if i % 4 == 0 else "r:16" for i in range(16)])),
], ["c.T.....T.T.T.t.", "T.......T...T.t.", "T.......k...T...", "T.......T.T.T.t."] * 4)

# ---- MENU: calm and hopeful, F major
M_CH = ["F", "Dm", "Bb", "C", "F", "Am", "Bb", "C"] * 2
M_ML1 = ["A4:4 C5:4 F5:6 E5:2", "D5:6 C5:2 A4:8", "Bb4:4 D5:4 F5:4 D5:4", "E5:8 D5:4 C5:4",
         "A4:4 C5:4 F5:4 A5:4", "G5:6 F5:2 E5:4 C5:4", "D5:6 C5:2 Bb4:4 A4:4", "G4:6 A4:2 C5:8"]
M_ML = M_ML1 + [tr(b, 12) if i < 6 else b for i, b in enumerate(M_ML1)]
song("menu", 78, M_CH, M_ML, pcs_of("F", "G", "A", "Bb", "C", "D", "E"), set(), [
    ("I_FLUTE", 0.45, 0.1, " ".join(M_ML)),
    ("I_STR", 0.22, -0.5, pad(M_CH, 0, 3)), ("I_STR", 0.22, 0.5, pad(M_CH, 1, 3)), ("I_HORN", 0.22, 0.0, pad(M_CH, 2, 3)),
    ("I_BASS", 0.40, 0.0, bass(M_CH, "R:16")),
    ("I_HARP", 0.34, -0.3, arp(M_CH, [0, 1, 2, 3, 2, 1, 2, 1], 2, 3)),
], ["T...............", "................", "................", "................"] * 4)

# ---- BATTLE 0: rebel charge, E minor / G major
B0_CH = ["Em", "Em", "C", "D", "Em", "G", "C", "D", "Am", "Em", "C", "D", "Am", "Em", "C", "B7"]
B0_ML = ["E5:3 r:1 B4:2 E5:2 G5:4 F#5:2 E5:2", "D5:3 r:1 B4:2 D5:2 F#5:8", "C5:3 r:1 G4:2 C5:2 E5:4 D5:2 C5:2", "D5:2 F#5:2 A5:4 G5:2 F#5:2 D5:4",
         "E5:3 r:1 B4:2 E5:2 G5:4 B5:4", "A5:3 r:1 G5:2 B5:2 D6:8", "C6:4 B5:4 G5:4 E5:4", "D5:4 F#5:4 A5:4 D6:4",
         "C6:3 r:1 A5:2 C6:2 E6:4 D6:2 C6:2", "B5:3 r:1 G5:2 B5:2 E6:8", "G5:4 C6:4 E6:4 C6:4", "A5:4 F#5:4 D5:4 F#5:4",
         "A5:3 r:1 C6:2 E6:2 D6:4 C6:4", "B5:3 r:1 G5:2 E5:2 B5:8", "E5:4 G5:4 C6:4 G5:4", "B4:4 D#5:4 F#5:4 A5:4"]
song("battle0", 148, B0_CH, B0_ML, pcs_of("E", "F#", "G", "A", "B", "C", "D"), pcs_of("D#"), [
    ("I_TRUMP", 0.42, 0.0, " ".join(B0_ML)),
    ("I_HORN", 0.36, -0.3, tr(" ".join(B0_ML), -12)),
    ("I_STAC", 0.20, -0.45, arp(B0_CH, [0, 1, 2, 1], 1, 4)),
    ("I_STAC", 0.16, 0.45, arp(B0_CH, [2, 1, 0, 1], 1, 4)),
    ("I_BASS", 0.55, 0.0, bass(B0_CH, "R:2 R:2 R:2 R:2 R:2 R:2 R:2 R:2")),
    ("I_BRASS", 0.28, 0.2, stabs(B0_CH, 0, "X:3 r:1 r:4 X:2 r:2 r:4", 3)),
    ("I_HARP", 0.22, 0.5, arp(B0_CH, [0, 2, 3, 2], 2, 5)),
], ["k.h.s.h.k.k.s.h.", "k.h.s.h.k.k.s.hh", "k.h.s.h.k.k.s.h.", "k.h.s.h.k.ssT.T.", "k.h.s.h.k.k.s.h.", "k.h.s.h.k.k.s.hh", "k.h.s.h.k.k.s.h.", "c.h.s.h.kssssTtt"] * 2)

# ---- BATTLE 1: dark march, C minor
B1_CH = ["Cm", "Cm", "Fm", "Cm", "Ab", "Eb", "G", "G", "Cm", "Cm", "Fm", "Cm", "Ab", "Fm", "G", "Cm"]
B1_ML = ["C5:6 Eb5:2 G5:6 Eb5:2", "C5:6 Bb4:2 G4:8", "F5:6 Ab5:2 C6:6 Ab5:2", "G5:6 Eb5:2 C5:8",
         "Ab5:6 C6:2 Eb6:6 C6:2", "Bb5:6 G5:2 Eb5:8", "D5:4 G5:4 B5:4 D6:4", "G5:12 r:4",
         "C5:6 Eb5:2 G5:6 C6:2", "Bb5:6 G5:2 Eb5:8", "F5:6 Ab5:2 C6:6 F6:2", "Eb6:6 C6:2 G5:8",
         "Ab5:6 Eb5:2 C5:6 Eb5:2", "F5:6 Ab5:2 C6:8", "B5:4 D6:4 G5:4 B4:4", "C5:12 G4:4"]
song("battle1", 108, B1_CH, B1_ML, pcs_of("C", "D", "Eb", "F", "G", "Ab", "Bb"), pcs_of("B"), [
    ("I_BRASS", 0.46, 0.0, " ".join(B1_ML)),
    ("I_HORN", 0.40, -0.3, tr(" ".join(B1_ML), -12)),
    ("I_BASS", 0.65, 0.0, bass(B1_CH, "R:3 r:1 R:3 r:1 R:3 r:1 R:3 r:1")),
    ("I_BRASS", 0.30, 0.3, bass(B1_CH, "R:6 r:2 O:6 r:2", 3)),
    ("I_STR", 0.20, -0.5, pad(B1_CH, 1, 3)), ("I_STR", 0.20, 0.5, pad(B1_CH, 2, 3)),
    ("I_STAC", 0.20, 0.0, stabs(B1_CH, 2, "r:2 X:2 r:2 X:2 r:2 X:2 r:2 X:2", 4)),
], ["k...s.g.k.g.s...", "k...s.g.k.gks.g.", "k...s.g.k.g.s...", "k..ks.g.k.g.s.gg"] * 4)

# ---- BATTLE 2: chase, A minor
B2_CH = ["Am", "Am", "F", "G", "Am", "Am", "Dm", "E", "Am", "F", "G", "Am", "Dm", "Bb", "E", "E7"] if False else ["Am", "Am", "F", "G", "Am", "Am", "Dm", "E", "Am", "F", "G", "Am", "Dm", "Bb", "E", "E7"]
B2_ML = ["A5:2 r:2 A5:2 C6:2 E6:4 D6:2 C6:2", "B5:2 r:2 B5:2 D6:2 A5:8", "A5:2 r:2 A5:2 C6:2 F6:4 E6:2 C6:2", "D6:2 r:2 D6:2 B5:2 G5:8",
         "E6:2 r:2 E6:2 C6:2 A5:4 C6:4", "E6:4 D6:2 C6:2 B5:8", "D6:2 r:2 D6:2 F6:2 D6:4 A5:4", "G#5:4 B5:4 E6:4 B5:4",
         "A5:2 C6:2 E6:2 C6:2 A5:2 C6:2 E6:2 C6:2", "A5:2 C6:2 F6:2 C6:2 A5:2 C6:2 F6:2 C6:2", "B5:2 D6:2 G6:2 D6:2 B5:2 D6:2 G6:2 D6:2", "E6:4 C6:4 A5:4 E5:4",
         "F6:2 D6:2 A5:2 D6:2 F6:2 D6:2 A5:2 D6:2", "F6:2 D6:2 Bb5:2 D6:2 F6:2 D6:2 Bb5:2 D6:2", "E6:2 B5:2 G#5:2 B5:2 E6:2 B5:2 G#5:2 B5:2", "G#5:4 B5:4 D6:4 E6:4"]
song("battle2", 168, B2_CH, B2_ML, pcs_of("A", "B", "C", "D", "E", "F", "G"), pcs_of("G#", "Bb"), [
    ("I_TRUMP", 0.40, 0.1, " ".join(B2_ML)),
    ("I_STAC", 0.24, -0.5, arp(B2_CH, [0, 1, 2, 1], 1, 4)),
    ("I_STAC", 0.20, 0.5, arp(B2_CH, [1, 2, 1, 0], 1, 4)),
    ("I_BASS", 0.55, 0.0, bass(B2_CH, "R:2 R:2 R:2 R:2 R:2 R:2 R:2 R:2")),
    ("I_BRASS", 0.30, -0.2, stabs(B2_CH, 0, "X:1 r:3 r:4 X:1 r:3 r:4", 3)),
    ("I_HORN", 0.26, 0.3, tr(" ".join(B2_ML), -12)),
], ["k.hks.hkk.hks.h.", "k.hks.hkk.hks.hh", "k.hks.hkk.hks.h.", "k.hks.hkk.hksTTT", "k.hks.hkk.hks.h.", "k.hks.hkk.hks.hh", "k.hks.hkk.hks.h.", "c.hks.hkssssTTtt"] * 2)

# ---- BATTLE 3: choral duel, D minor
B3_CH = ["Dm", "Dm", "Bb", "Bb", "Gm", "Gm", "A", "A", "Dm", "Dm", "Bb", "C", "Gm", "A", "Dm", "Dm"]
B3_ML = ["D5:8 F5:4 A5:4", "G5:6 F5:2 D5:8", "D5:8 F5:4 Bb5:4", "A5:6 F5:2 D5:8",
         "G5:8 Bb5:4 D6:4", "C6:6 Bb5:2 G5:8", "A5:4 C#6:4 E6:8", "D6:6 C#6:2 A5:8",
         "A5:8 D6:4 F6:4", "E6:6 D6:2 A5:8", "D6:8 Bb5:4 F5:4", "E5:8 G5:4 C6:4",
         "Bb5:6 A5:2 G5:4 D5:4", "C#6:4 E6:4 A5:8", "F5:6 E5:2 D5:4 F5:4", "D5:12 A4:4"]
song("battle3", 132, B3_CH, B3_ML, pcs_of("D", "E", "F", "G", "A", "Bb", "C"), pcs_of("C#"), [
    ("I_CHOIR", 0.34, 0.0, " ".join(B3_ML)),
    ("I_CHOIR", 0.22, -0.4, tr(" ".join(B3_ML), -12)),
    ("I_BRASS", 0.40, 0.0, bass(B3_CH, "R:3 R:1 R:2 R:2 R:3 R:1 R:2 R:2", 2)),
    ("I_STR", 0.22, -0.5, pad(B3_CH, 1, 3)), ("I_STR", 0.22, 0.5, pad(B3_CH, 2, 3)),
    ("I_STAC", 0.18, 0.2, arp(B3_CH, [0, 2, 1, 2], 1, 4)),
    ("I_BELL", 0.14, 0.4, " ".join(["A5:16" if i % 2 == 0 else "r:16" for i in range(16)])),
], ["T...k...T.t.k.t.", "T...k...T...k.tt", "T...k...T.t.k.t.", "T...k...T.t.TTtt"] * 4)

# ---- BATTLE 4: desert swagger, D dorian
B4_CH = ["Dm", "Dm", "C", "C", "G", "G", "Dm", "Dm"] * 2
B4_ML1 = ["D5:3 E5:1 F5:3 G5:1 A5:4 G5:2 F5:2", "E5:3 F5:1 G5:3 A5:1 D6:8", "C6:3 B5:1 A5:3 G5:1 E5:8", "G5:3 A5:1 G5:3 E5:1 C5:8",
          "G5:3 A5:1 B5:3 D6:1 G6:4 D6:4", "B5:3 A5:1 G5:3 E5:1 D5:8", "F5:3 G5:1 A5:3 C6:1 D6:4 A5:4", "A5:4 F5:4 D5:8"]
B4_ML = B4_ML1 + B4_ML1
song("battle4", 126, B4_CH, B4_ML, pcs_of("D", "E", "F", "G", "A", "B", "C"), set(), [
    ("I_FLUTE", 0.50, 0.15, " ".join(B4_ML1) + " " + silent(8)),
    ("I_TRUMP", 0.34, 0.1, silent(8) + " " + " ".join(B4_ML1)),
    ("I_HARP", 0.50, -0.2, bass(B4_CH, "R:3 r:1 F:3 r:1 R:3 r:1 F:2 r:2", 3)),
    ("I_BASS", 0.45, 0.0, bass(B4_CH, "R:3 r:1 r:4 F:3 r:1 r:4", 2)),
    ("I_STAC", 0.22, -0.4, stabs(B4_CH, 1, "r:4 X:2 r:2 r:4 X:2 r:2", 4)),
    ("I_STAC", 0.20, 0.4, stabs(B4_CH, 2, "r:4 X:2 r:2 r:4 X:2 r:2", 4)),
    ("I_STR", 0.16, 0.0, pad(B4_CH, 2, 3)),
], ["k.h.shh.k.h.s.hh", "k.h.shh.k.hks.hh", "k.h.shh.k.h.s.hh", "k.h.shh.k.hksh.t"] * 4)

# ---- BATTLE 5: wilds, G major
B5_CH = ["G", "G", "Em", "C", "G", "D", "Em", "C", "Am", "D", "G", "Em", "C", "D", "G", "D"]
B5_ML = ["G4:2 B4:2 D5:4 G5:4 F#5:2 E5:2", "D5:6 B4:2 G4:8", "E5:2 G5:2 B5:4 A5:4 G5:2 E5:2", "C5:2 E5:2 G5:4 E5:4 C5:4",
         "G4:2 B4:2 D5:4 G5:4 B5:4", "A5:6 F#5:2 D5:8", "G5:4 E5:4 B4:4 E5:4", "E5:8 G5:4 C6:4",
         "C6:4 A5:4 E5:4 A5:4", "D6:6 C6:2 A5:4 F#5:4", "B5:4 G5:4 D5:4 G5:4", "B5:6 A5:2 G5:4 E5:4",
         "G5:4 E5:4 C5:4 E5:4", "F#5:4 A5:4 D6:4 A5:4", "G5:4 B5:4 D6:4 B5:4", "A5:8 F#5:4 D5:4"]
song("battle5", 132, B5_CH, B5_ML, pcs_of("G", "A", "B", "C", "D", "E", "F#"), set(), [
    ("I_FLUTE", 0.46, 0.1, " ".join(B5_ML)),
    ("I_HORN", 0.34, -0.3, tr(" ".join(B5_ML), -12)),
    ("I_STAC", 0.22, -0.45, arp(B5_CH, [0, 2, 1, 2], 2, 4)),
    ("I_STAC", 0.18, 0.45, arp(B5_CH, [1, 0, 2, 0], 2, 3)),
    ("I_BASS", 0.50, 0.0, bass(B5_CH, "R:4 R:4 F:4 R:4")),
    ("I_HARP", 0.30, 0.4, arp(B5_CH, [0, 1, 2, 3, 2, 1], 1, 4)),
    ("I_STR", 0.18, 0.0, pad(B5_CH, 1, 3)),
], ["T...k...T...k.t.", "T...k...T.t.k.t.", "T...k...T...k.t.", "T...k...T.t.TTtt"] * 4)

# ---- RESULTS: triumphant, B-flat major
R_CH = ["Bb", "Eb", "F", "Bb", "Gm", "Eb", "F", "Bb"]
R_ML = ["D5:4 F5:4 Bb5:8", "G5:4 Bb5:4 Eb6:8", "A5:4 C6:4 F6:8", "D6:8 Bb5:8", "Bb5:4 D6:4 G6:8", "G6:4 Bb5:4 Eb6:8", "C6:4 A5:4 F5:4 A5:4", "Bb5:12 r:4"]
song("results", 100, R_CH, R_ML, pcs_of("Bb", "C", "D", "Eb", "F", "G", "A"), set(), [
    ("I_TRUMP", 0.46, 0.0, " ".join(R_ML)),
    ("I_HORN", 0.40, -0.3, tr(" ".join(R_ML), -12)),
    ("I_STR", 0.22, -0.5, pad(R_CH, 0, 3)), ("I_STR", 0.22, 0.5, pad(R_CH, 1, 3)), ("I_STR", 0.22, 0.0, pad(R_CH, 2, 3)),
    ("I_BASS", 0.55, 0.0, bass(R_CH, "R:8 R:4 F:4")),
    ("I_HARP", 0.30, 0.35, arp(R_CH, [0, 1, 2, 3, 2, 1], 2, 4)),
], ["c.T.T.T.k.s.s.s.", "T.......T.T.T.t.", "T.......k.T.T.s.", "T.k.s.k.sssssTTc"] + ["T.......k.T.T.s."] * 4)

# ------------------------------------------------------------------ emit C
ORDER = ["title", "menu", "battle0", "battle1", "battle2", "battle3", "battle4", "battle5", "results"]
def emit():
    by = {s["name"]: s for s in SONGS}
    lines = ["/* generated by tools/compose.py - do not edit */", "static const Song SONGS[MUS_COUNT] = {", '    { "none", 0, 4, 0, { { 0, 0, 0, "" } }, "" },']
    for n in ORDER:
        s = by[n]
        # all parts must be the same length
        L = {ticks(p[3]) for p in s["parts"]} | {len(s["drums"])}
        assert len(L) == 1, (n, L, [ticks(p[3]) for p in s["parts"]], len(s["drums"]))
        parts = ",\n".join('        { %s, %.2ff, %.2ff, "%s" }' % (p[0], p[1], p[2], p[3]) for p in s["parts"])
        lines.append('    { "%s", %d, 4, %d, {\n%s },\n      "%s" },' % (n, s["bpm"], len(s["parts"]), parts, s["drums"]))
    lines.append("};")
    return "\n".join(lines) + "\n"

if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "source", "music_data.h")
    open(out, "w").write(emit())
    secs = {s["name"]: s["bars"] * BAR * 60 / s["bpm"] / 4 for s in SONGS}
    print("wrote", out); print({k: "%.1fs" % v for k, v in secs.items()})
