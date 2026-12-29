#!/usr/bin/env python3
"""Gioca tutta la ROM in emulatore e verifica che sia completabile.

    pip install pyboy pillow
    make && python3 tools/playtest.py [cartella_screenshot]
"""
import io, os, re, sys
from pyboy import PyBoy

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
ROM = os.path.join(ROOT, "dist", "panettiere.gb")
SHOTS = sys.argv[1] if len(sys.argv) > 1 else None
SYM = {}
for line in open(os.path.join(ROOT, "obj", "panettiere.noi")):
    p = line.split()
    if len(p) == 3 and p[0] == "DEF":
        SYM[p[1]] = int(p[2], 16)

GATHER, KNEAD, DOUGH, BAKE, DELIVER = range(5)
TABLE, COUNTER, OVEN = 8, 9, 10
# posizione da cui si usa ogni postazione, e tasto per guardarla
SPOT = {i: (x, 44, "up") for i, x in enumerate((16, 56, 88, 128))}
SPOT.update({i + 4: (x, 104, "down") for i, x in enumerate((16, 56, 88, 128))})
SPOT.update({TABLE: (16, 84, "up"), COUNTER: (72, 84, "up"), OVEN: (128, 84, "up")})


def check_text():
    """Il testo della storia deve stare nello schermo."""
    for name in ("story.c", "levels.c"):
        src = open(os.path.join(ROOT, "src", name)).read()
        src = re.sub(r"/\*.*?\*/", "", src, flags=re.S)
        for block in re.findall(r'"(?:[^"\\]|\\.)*"(?:\s*"(?:[^"\\]|\\.)*")*', src):
            s = "".join(re.findall(r'"((?:[^"\\]|\\.)*)"', block))
            lines = s.replace('\\"', '"').split("\\n")
            assert len(lines) <= 14, ("troppe righe", lines[0])
            for l in lines:
                assert len(l) <= 18 and l.isascii(), ("riga lunga", l)


class Bot:
    def __init__(self, ram=None):
        self.gb = PyBoy(ROM, window="null", ram_file=ram, sound_emulated=False)
        self.gb.set_emulation_speed(0)
        self.shots = 0

    def var(self, n):
        return self.gb.memory[SYM["_" + n]]

    def tick(self, n=1):
        self.gb.tick(n, True)

    def press(self, b, hold=3, after=3):
        self.gb.button_press(b); self.tick(hold)
        self.gb.button_release(b); self.tick(after)

    def shot(self, name):
        if SHOTS:
            os.makedirs(SHOTS, exist_ok=True)
            self.gb.screen.image.convert("RGB").save(os.path.join(SHOTS, name + ".png"))

    def screen(self):
        m = self.gb.memory
        return ["".join(chr(t + 32) if t < 96 else "~" for t in
                (m[0x9800 + y * 32 + x] for x in range(20))) for y in range(18)]

    def wait_text(self, s, limit=1500):
        for _ in range(limit):
            if any(s in r for r in self.screen()):
                return
            self.tick()
        raise AssertionError((s, self.screen()))

    def axis(self, var, target, neg, pos):
        for _ in range(300):
            d = target - self.var(var)
            if abs(d) <= 1:
                break
            b = pos if d > 0 else neg
            self.gb.button_press(b); self.tick(); self.gb.button_release(b)
        else:
            raise AssertionError(("bloccato", var, target, self.var(var)))
        self.tick()

    def goto(self, st):
        x, y, face = SPOT[st]
        if (self.var("player_y") < 65) != (y < 65):
            lane = 44 if self.var("player_x") + x < 144 else 100
            self.axis("player_y", 52 if self.var("player_y") < 65 else 92, "up", "down")
            self.axis("player_x", lane, "left", "right")
            self.axis("player_y", 52 if y < 65 else 92, "up", "down")
        self.axis("player_x", x, "left", "right")
        self.axis("player_y", y, "up", "down")
        self.press(face, 4, 1)

    def use(self, st):
        self.goto(st)
        self.press("a", 3, 2)

    def bake(self, hit=True):
        for _ in range(2000):
            t = (self.var("cursor") + 4) >> 3
            z = self.var("zone_start")
            if (t == z + (0 if self.lv["zone"] < 3 else 1)) if hit else (t < z - 1):
                break
            self.tick()
        self.press("a", 2, 2)

    def order(self, tag=None):
        lv, best = self.lv, None
        n = self.var("order_no")
        for i, ing in enumerate(lv["recipe"]):
            self.use(ing)
            assert self.var("carry") == ing, ("non preso", ing, self.var("carry"))
            if tag and i == 1: self.shot(tag + "_raccolta")
            self.use(TABLE)
        assert self.var("phase") == KNEAD, self.var("phase")
        for i in range(lv["kneads"]):
            if tag and i == lv["kneads"] // 2: self.shot(tag + "_impasto")
            self.press(("left", "right")[i % 2] if lv["cake"] else "a", 3, 3)
        assert self.var("phase") == DOUGH, self.var("phase")
        self.use(OVEN)
        assert self.var("phase") == BAKE
        if tag: self.tick(20); self.shot(tag + "_forno")
        self.bake()
        assert self.var("phase") == DELIVER, self.var("phase")
        left = self.var("seconds")
        self.use(COUNTER)
        self.tick(20)
        if tag: self.shot(tag + "_consegna")
        self.tick(60)
        assert self.var("order_no") == n + 1
        return left

    def read_level(self, i):
        """Legge level_t dalla ROM (puntatori a 16 bit)."""
        a = SYM["_levels"] + i * 18
        b = [self.gb.memory[a + k] for k in range(18)]
        self.lv = dict(product=b[4], cake=b[5], recipe=b[7:7 + b[6]], orders=b[13],
                       seconds=b[14], kneads=b[15], zone=b[16], speed=b[17])
        return self.lv

    def pages(self, until, tag=None):
        """Avanza le pagine di storia finche' compare `until`."""
        for k in range(8):
            self.wait_text("A:AVANTI")
            if tag: self.shot(f"{tag}_{k}")
            self.press("a", 3, 12)
            if any(until in r for r in self.screen()):
                return
        raise AssertionError(until)


def main():
    check_text()
    b = Bot()
    b.wait_text("PREMI START"); b.tick(5); b.shot("00_titolo")
    b.press("start", 3, 12)
    b.pages("T:", "01_intro")
    count = b.gb.memory[SYM["_level_count"]]
    for i in range(count):
        lv = b.read_level(i)
        b.tick(5)
        if i == 0:                              # errori voluti sul livello 1
            t = b.var("seconds")
            b.use(3); b.use(TABLE)              # sale: non serve
            assert t - 5 - 6 <= b.var("seconds") <= t - 5 and b.var("carry") == 255
            b.tick(80)
            b.use(0); b.press("b"); assert b.var("carry") == 255
            for ing in lv["recipe"]: b.use(ing); b.use(TABLE)
            for _ in range(lv["kneads"]): b.press("a")
            b.use(OVEN); b.bake(hit=False)
            assert b.var("lives") == 2, b.var("lives")
            b.tick(130); assert b.var("phase") == GATHER
            b.press("select"); assert b.var("music_on") == 0
            st = b.var("music_step"); b.tick(40); assert b.var("music_step") == st
            b.press("select"); b.tick(40); assert b.var("music_step") != st
            b.press("start"); s = b.var("seconds"); b.tick(200)
            assert b.var("seconds") == s; b.press("start")
        if lv["cake"] and not i == 0:           # ordine sbagliato
            if i == 3:
                b.use(lv["recipe"][1]); b.use(TABLE); b.shot("ordine_errato")
                assert b.var("added") == 0
        lefts = [b.order(f"lv{i+1}" if k == 0 else None) for k in range(lv["orders"])]
        print(f"livello {i+1}: ok, secondi rimasti {lefts} su {lv['seconds']}")
        b.wait_text("SUPERATO"); b.wait_text("A:AVANTI")
        b.shot(f"lv{i+1}_fine"); b.press("a", 3, 12)
        if i + 1 < count: b.pages("T:", f"storia{i+2}")
    b.pages("PREMI START", "fine")
    print("finale raggiunto")
    b.gb.stop(save=False)

    # salvataggio, riavvio, tempo scaduto, game over
    b = Bot(); m = b.gb.memory
    b.wait_text("PREMI START"); b.press("start", 3, 12); b.pages("T:")
    b.read_level(0); b.tick(5); b.order(); b.wait_text("A:AVANTI")
    b.press("a", 3, 30)
    ram = io.BytesIO(); b.gb.stop(save=True, ram_file=ram)
    ram.seek(0)
    b = Bot(ram); b.wait_text("CONTINUA LV.2"); b.tick(20); b.shot("titolo_continua")
    b.press("start", 3, 12); b.pages("T:"); b.tick(5)
    b.wait_text("SI SPEGNE", 60 * 70 * 4); b.tick(20); b.shot("game_over")
    b.press("a", 3, 12); b.wait_text("T:"); assert b.var("lives") == 3
    print("salvataggio, tempo scaduto e riprova: ok")
    b.gb.stop(save=False)

if __name__ == "__main__":
    main()
