#!/usr/bin/env python3
"""Genera src/music_data.c dagli spartiti qui sotto:  python3 tools/make_music.py

Musiche originali scritte per questo gioco, CC BY-NC-SA 4.0 (vedi LICENSE.md).

Melodia: NOTA:durata, in terzine di semiminima (3 = un quarto, 2+1 = coppia swing).
r = pausa. Una battuta di 4/4 vale 12, una di 3/4 vale 9.
Ogni battuta e' "accordo | melodia"; basso, accordi e spazzole sono automatici.
"""
import os

NAMES = {"C": 0, "C#": 1, "Db": 1, "D": 2, "D#": 3, "Eb": 3, "E": 4, "F": 5, "F#": 6,
         "G": 7, "G#": 8, "Ab": 8, "A": 9, "A#": 10, "Bb": 10, "B": 11}

# accordo: (basso sul primo tempo, basso alternato, tre note della "pompe")
CHORDS = {
    "Dm6": ("D3", "A2", "F4 A4 B4"),    "Gm6": ("G2", "D3", "G4 Bb4 E5"),
    "A7":  ("A2", "E3", "G4 A4 C#5"),   "Bb7": ("Bb2", "F3", "F4 Ab4 D5"),
    "C7":  ("C3", "G2", "G4 Bb4 E5"),   "F6":  ("F2", "C3", "F4 A4 D5"),
    "E7":  ("E3", "B2", "G#4 B4 D5"),   "Am":  ("A2", "E3", "A4 C5 E5"),
    "Dm":  ("D3", "A2", "F4 A4 D5"),    "G7":  ("G2", "D3", "F4 G4 B4"),
    "CM":  ("C3", "G2", "G4 C5 E5"),    "B7":  ("B2", "F#3", "F#4 A4 D#5"),
}

# --- "Pane caldo": swing manouche in re minore, forma AABA -----------------
A1 = """
Dm6 | r:3 A4:2 D5:1 F5:2 E5:1 D5:3
Dm6 | B4:3 A4:2 F4:1 A4:6
Gm6 | r:2 G4:1 Bb4:2 D5:1 E5:3 D5:2 Bb4:1
A7  | C#5:2 D5:1 C#5:2 Bb4:1 A4:6
Dm6 | r:3 A4:2 D5:1 F5:2 E5:1 F5:3
Bb7 | Ab5:3 F5:2 D5:1 Bb4:6
A7  | A4:2 C#5:1 E5:2 G5:1 F5:2 E5:1 C#5:2 Bb4:1
"""
SWING = A1 + "A7  | D5:3 r:3 A4:2 G#4:1 A4:3\n" + A1 + """
Dm6 | D5:3 A4:2 B4:1 D5:6
Gm6 | Bb4:2 D5:1 G5:5 F5:1 E5:2 D5:1
C7  | E5:2 D5:1 C5:2 Bb4:1 G4:6
F6  | A4:2 C5:1 F5:5 E5:1 D5:2 C5:1
F6  | A4:3 C5:2 D5:1 C5:6
E7  | r:3 B4:2 C5:1 B4:2 G#4:1 E4:3
E7  | G#4:2 B4:1 D5:2 F5:1 E5:6
A7  | E5:2 F5:1 E5:2 D5:1 C#5:2 D5:1 C#5:2 Bb4:1
A7  | A4:3 C#5:3 E5:3 G5:3
Dm6 | F5:1 E5:1 D5:1 A4:2 D5:1 F5:2 A5:1 D5:3
Dm6 | B4:2 D5:1 B4:2 A4:1 F4:6
Gm6 | G4:1 Bb4:1 D5:1 G5:3 E5:2 D5:1 Bb4:3
A7  | C#5:2 E5:1 G5:2 E5:1 C#5:6
Dm6 | r:3 A4:2 D5:1 F5:2 E5:1 F5:3
Bb7 | Ab5:2 F5:1 D5:2 F5:1 Bb4:6
A7  | A4:2 C#5:1 E5:2 G5:1 Bb5:2 G5:1 E5:2 C#5:1
Dm6 | D5:3 r:3 D5:3 r:3
"""

# --- "Le quattro del mattino": valzer musette in la minore, forma AA'BA' ---
WA = """
Am  | E5:6 C5:2 D5:1
Am  | E5:3 A5:3 G#5:3
Dm  | A5:3 F5:3 D5:3
Dm  | F5:6 r:3
E7  | E5:6 B4:2 C5:1
E7  | D5:3 F5:3 E5:3
Am  | C5:1 D5:1 C5:1 B4:3 A4:3
E7  | B4:3 G#4:3 E4:3
"""
WA2 = """
Am  | E5:6 C5:2 D5:1
Am  | E5:3 A5:3 G#5:3
Dm  | A5:3 B5:3 C6:3
Dm6 | B5:3 A5:3 F5:3
E7  | E5:1 F5:1 E5:1 D5:3 B4:3
E7  | G#4:3 B4:3 D5:3
Am  | C5:3 B4:3 A4:3
Am  | A4:6 r:3
"""
WB = """
G7  | D5:6 B4:2 D5:1
G7  | F5:3 D5:3 B4:3
CM  | E5:6 C5:2 E5:1
CM  | G5:9
B7  | F#5:6 D#5:2 F#5:1
B7  | A5:3 F#5:3 D#5:3
E7  | E5:3 G#4:3 B4:3
E7  | D5:6 r:3
"""

# nome, spartito, passi per battuta, fotogrammi per passo
SONGS = [("waltz", WA + WA2 + WB + WA2, 9, 8), ("swing", SWING, 12, 7)]

BASE = 36                           # nota 0 della tabella = Do2
HOLD, OFF, CHORD = 0, 1, 0x80       # le note partono da 2

def midi(s):
    return NAMES[s[:-1]] + (int(s[-1]) + 1) * 12

def lead(s):
    return midi(s) - BASE + 2

def wave(s):                        # il canale 3 suona un'ottava sotto
    return midi(s) - BASE + 12 + 2

def compile_song(name, score, bar):
    out, names = [], list(CHORDS)
    for i, line in enumerate(l for l in score.splitlines() if l.strip()):
        chord, mel = (p.strip() for p in line.split("|"))
        m = []
        for tok in mel.split():
            n, d = tok.split(":")
            m += [OFF if n == "r" else lead(n)] + [HOLD] * (int(d) - 1)
        assert len(m) == bar, (name, i + 1, len(m))
        root, alt, _ = CHORDS[chord]
        b, hit = [HOLD] * bar, CHORD | names.index(chord)
        if bar == 12:               # basso, accordo, basso, accordo
            b[0], b[3], b[6], b[9] = wave(root), hit, wave(alt), hit
        else:                       # um-pa-pa
            b[0], b[3], b[6] = wave(root if i % 2 == 0 else alt), hit, hit
        out += [v for pair in zip(m, b) for v in pair]
    return out

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "src")
    freqs = [round(2048 - 131072 / (440 * 2 ** ((BASE + i - 69) / 12))) for i in range(60)]
    def rows(v, n=18):
        return "".join("    " + ",".join(map(str, v[i:i + n])) + ",\n" for i in range(0, len(v), n))
    with open(os.path.join(root, "music_data.c"), "w") as f:
        f.write("/* GENERATO da tools/make_music.py: non modificare a mano.\n"
                "   Musiche originali, CC BY-NC-SA 4.0 (vedi LICENSE.md). */\n#include \"music.h\"\n\n")
        f.write("const uint16_t note_freq[] = {\n" + rows(freqs, 12) + "};\n\n")
        f.write("const uint8_t chord_notes[][3] = {\n")
        for n, (_, _, c) in CHORDS.items():
            f.write("    { " + ", ".join(str(wave(x) - 2) for x in c.split()) + " },  /* " + n + " */\n")
        f.write("};\n\n")
        for name, score, bar, speed in SONGS:
            d = compile_song(name, score, bar)
            f.write(f"/* coppie melodia, accompagnamento */\nstatic const uint8_t {name}_data[] = {{\n{rows(d)}}};\n")
            f.write(f"const song_t song_{name} = {{ {name}_data, {len(d)//2}u, {speed}u }};\n\n")
            print(name, len(d) // 2 // bar, "battute,", round(len(d) // 2 * speed / 59.73, 1), "s,", len(d), "byte")

if __name__ == "__main__":
    main()
