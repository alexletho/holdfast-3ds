#!/usr/bin/env python3
"""Hand-made 16x16 pixel art for Holdfast GBA (cats vs mice).

Every sprite is a grid of characters; each character is a colour from PALETTE ('.' = transparent).
Built cats are composed: a card in the family colour, the cat (head + body/prop + gear), level pips.

Usage:
  pixelart.py preview <out.ppm>       big preview sheet of every sprite
  pixelart.py swift <out.swift>       writes PixelArt.swift for the GBAAssets tool
"""
import sys

PALETTE = {
    'k': 0x2A2140,  # outline
    'w': 0xFFFFFF, 'W': 0xD8D4E4,
    'p': 0xF4A2B4, 'P': 0xD86A86,                 # pink
    'o': 0xF29A4E, 'O': 0xC4692A, 'q': 0xFFC98A,  # ginger
    'g': 0xC3C2D2, 'G': 0x8A889E,                 # grey
    't': 0xC98A55, 'T': 0x8E5A30, 'h': 0xE8B98A,  # tabby
    's': 0xF4FAFF, 'S': 0xB4CFE6,                 # snow white
    'y': 0xFFD23F, 'Y': 0xD08A16,                 # gold
    'r': 0xE8414E, 'R': 0x9E2234,                 # red
    'm': 0xB4BCD0, 'M': 0x6E7890,                 # steel
    'v': 0xA48CFF, 'V': 0x6248C8,                 # violet
    'n': 0x5CBF48, 'N': 0x2F7A26,                 # green
    'u': 0x5CCBF5, 'U': 0x2A86C0, 'i': 0xC8F0FF,  # ice
    'l': 0xC07E42, 'L': 0x7A4A23,                 # wood
    'x': 0xC4BED4, 'X': 0x8C86A4,                 # stone
    'c': 0xE9E0F2, 'C': 0x8E7FB0,                 # wall stone / trim
    'b': 0x2F7FC0,                                # sea
    'e': 0x7BD43A,                                # cat eye green
    'a': 0x7E6E7C, 'A': 0x544658,                 # rat fur
    'z': 0x34406E, 'Z': 0x222A4C,                 # navy coat
    'f': 0xF4F0FA, 'F': 0xB8B0C8,                 # smoke (only in effects; cat templates substitute f/F)
}
# Card colours per family: fill (light) and border.
CARD = {'sentry': (0xFFD9BF, 0xE8763A), 'launcher': (0xD4F2C8, 0x4FAE3E), 'lancer': (0xE2DAFF, 0x7C64E8),
        'frost': (0xD2F1FF, 0x2FA8E0), 'cache': (0xFFF0B8, 0xE0A410)}
PIP = {1: 0xC9A27A, 2: 0x9FD3F5, 3: 0xFFD23F, 4: 0xE0C2FF}

def grid(rows, strict=False):
    if strict:   # full-size templates must be rectangular
        w = len(rows[0])
        for r in rows: assert len(r) == w, (r, len(r), w)
    return rows

class Canvas:
    def __init__(s, w=16, h=16): s.w, s.h = w, h; s.px = [[None] * w for _ in range(h)]
    def put(s, x, y, rgb):
        if 0 <= x < s.w and 0 <= y < s.h: s.px[y][x] = rgb
    def get(s, x, y):
        return s.px[y][x] if 0 <= x < s.w and 0 <= y < s.h else None
    def ellipse(s, cx, cy, rx, ry, col):
        for y in range(s.h):
            for x in range(s.w):
                if ((x + 0.5 - cx) / rx) ** 2 + ((y + 0.5 - cy) / ry) ** 2 <= 1: s.put(x, y, PALETTE[col])
    def rect(s, x0, y0, x1, y1, col):
        for y in range(y0, y1):
            for x in range(x0, x1): s.put(x, y, PALETTE[col])
    def line(s, x0, y0, x1, y1, col):
        n = max(abs(x1 - x0), abs(y1 - y0), 1)
        for i in range(n + 1): s.put(round(x0 + (x1 - x0) * i / n), round(y0 + (y1 - y0) * i / n), PALETTE[col])
    def outline(s, col='k'):
        # Dark 1-px outline around everything drawn (the classic pixel-art look).
        add = [(x, y) for y in range(s.h) for x in range(s.w) if s.px[y][x] is None and
               any(s.get(x + dx, y + dy) not in (None, PALETTE[col]) for dx, dy in ((1, 0), (-1, 0), (0, 1), (0, -1)))]
        for x, y in add: s.put(x, y, PALETTE[col])
    def stamp(s, rows, x0, y0, sub=None):
        sub = sub or {}
        for y, row in enumerate(grid(rows)):
            for x, ch in enumerate(row):
                if ch == '.': continue
                ch = sub.get(ch, ch)
                s.put(x0 + x, y0 + y, PALETTE[ch] if isinstance(ch, str) else ch)

# ---------------------------------------------------------------- cat parts
# f = fur, F = fur shade, z = fur highlight (substituted per cat).
HEAD = [            # 10 x 9
    "k........k",
    "kk......kk",
    "kpk....kpk",
    "kzfkkkkfFk",
    "kzffffffFk",
    "kffkffkfFk",
    "kfffppffFk",
    "kfwwkkwwFk",
    ".kkffffkk.",
]
KITTEN = [          # 8 x 7
    "k......k",
    "kpk..kpk",
    "kzfkkfFk",
    "kfkffkFk",
    "kffppfFk",
    ".kwkkwk.",
    "..kkkk..",
]
BODY = [            # 10 x 4, sits under HEAD
    "kffwwwwFFk",
    "kfwwwwwwFk",
    "kfkwwwwkFk",
    ".kkkkkkkk.",
]
FUR = {'ginger': {'f': 'o', 'F': 'O', 'z': 'q'}, 'grey': {'f': 'g', 'F': 'G', 'z': 'w'},
       'tabby': {'f': 't', 'F': 'T', 'z': 'h'}, 'snow': {'f': 's', 'F': 'S', 'z': 'w'}}

def card(c, family, tier):
    fill, border = CARD[family]
    dark = 0x2A2140
    for y in range(16):
        for x in range(16):
            corner = (x in (0, 15) and y in (0, 15))
            if corner: continue
            edge = x in (0, 15) or y in (0, 15) or (x in (1, 14) and y in (1, 14))
            if x in (0, 15) or y in (0, 15): c.put(x, y, dark)
            elif x in (1, 14) or y in (1, 14): c.put(x, y, border)
            else: c.put(x, y, fill)
    if tier >= 4:   # level IV: a golden rim
        for i in range(2, 14): c.put(i, 1, PALETTE['y']); c.put(i, 14, PALETTE['y']); c.put(1, i, PALETTE['y']); c.put(14, i, PALETTE['y'])

def pips(c, tier):
    # Level pips: bright squares along the bottom edge.
    xs = {1: [7], 2: [6, 9], 3: [4, 7, 10], 4: [3, 6, 9, 12]}[tier]
    for x in xs:
        for dx in (0, 1): c.put(x + dx, 14, PIP[tier]); c.put(x + dx, 15, 0x2A2140)

def cat(c, fur, x0, y0, body=True, kitten=False):
    sub = FUR[fur]
    if kitten:
        c.stamp(KITTEN, x0, y0, sub)
    else:
        c.stamp(HEAD, x0, y0, sub)
        if body: c.stamp(BODY, x0, y0 + 9, sub)

# ---------------------------------------------------------------- built pieces
def tower_cat(tier):
    c = Canvas(); card(c, 'sentry', tier)
    if tier == 1:   # kitten on a wooden crate
        cat(c, 'ginger', 4, 2, kitten=True)
        c.stamp(["kkkkkkkkkk", "kllLllLllk", "kLLLLLLLLk", "kllLllLllk", "kkkkkkkkkk"], 3, 9)
    else:
        stone = {2: ('x', 'X'), 3: ('m', 'M'), 4: ('v', 'V')}[tier]
        cat(c, 'ginger', 3, 1, body=False)
        a, b = stone
        c.stamp([f"k{a}kk{a}{a}kk{a}k", f"k{a}{a}{a}{a}{a}{a}{a}{b}k", f"k{a}{b}{a}{a}{a}{b}{a}{b}k",
                 f"k{a}{a}{a}{b}{a}{a}{a}{b}k", "kkkkkkkkkk"], 3, 9)
        if tier >= 3:   # knight helmet / flag
            c.stamp(["..kkkk..", ".kmmmMk.", "kmmmmmMk"], 4, 0)
            if tier == 3: c.stamp(["k..", "krk", "kRr", "k.."], 12, 2)   # little flag
        if tier == 4:   # crown instead
            c.stamp(["y.y.y.y.", "yyyyyyyy", "YYYYYYYY"], 4, 0, {'y': 'y'})
    pips(c, tier); return c

def gun_cat(tier):
    c = Canvas(); card(c, 'launcher', tier)
    if tier == 1:
        cat(c, 'grey', 4, 2, kitten=True)
        c.stamp(["kkkkk.", "kuuuuk", "kkUkk.", "..kk.."], 8, 9)   # water pistol, pointing right
    else:
        cat(c, 'grey', 3, 1)
        gun, shade = ('l', 'L') if tier == 2 else ('M', 'k')
        c.rect(1, 10, 15, 12, gun); c.rect(1, 11, 15, 12, shade if tier == 2 else 'M')
        for x in range(1, 15): c.put(x, 9, PALETTE['k']); c.put(x, 12, PALETTE['k'])
        if tier >= 3:   # glowing muzzles both ends, army helmet
            m = 'y' if tier == 3 else 'n'
            for y in (10, 11): c.put(1, y, PALETTE[m]); c.put(14, y, PALETTE[m])
            c.stamp(["..kkkkkk..", ".knnnnnnNk", "knnnnnnnNk"], 3, 0)
        if tier == 4:   # goggles
            c.stamp(["kyk.kyk"], 4, 4)
    pips(c, tier); return c

def archer_cat(tier):
    c = Canvas(); card(c, 'lancer', tier)
    bow = {1: 'l', 2: 'l', 3: 'L', 4: 'v'}[tier]
    if tier == 1:
        cat(c, 'tabby', 2, 3, kitten=True)
    else:
        cat(c, 'tabby', 2, 1)
        if tier >= 2:   # purple hood over the head
            c.stamp(["k........k", "kVk....kVk", "kvVkkkkVvk"], 2, 1)
            for y in range(4, 9): c.put(2, y, PALETTE['V'])
        if tier >= 3:   # feather
            c.stamp(["rk", "rr", ".r"], 1, 0)
        if tier == 4:
            c.stamp(["ywy"], 5, 2)
    # Bow across the bottom with an arrow pointing down the column (toward the mice).
    y0 = 11 if tier > 1 else 12
    for x in range(3, 13):
        bend = 1 if 4 < x < 11 else 0
        c.put(x, y0 + bend, PALETTE[bow]); c.put(x, y0 + bend + 1, PALETTE['k'])
    for x in range(3, 13): c.put(x, y0 - 1, PALETTE['W'])   # string
    for y in range(y0 - 4, y0 + 2): c.put(8, y, PALETTE['l'])
    c.put(8, y0 + 2, PALETTE['m']); c.put(7, y0 + 1, PALETTE['m']); c.put(9, y0 + 1, PALETTE['m'])
    pips(c, tier); return c

def ice_cat(tier):
    c = Canvas(); card(c, 'frost', tier)
    if tier == 1:
        cat(c, 'snow', 4, 5, kitten=True)
        c.stamp(["kkkk", "kiuk", "kuUk", "kkkk"], 6, 1)   # ice cube hat
    else:
        cat(c, 'snow', 3, 1)
        c.stamp(["kuuuuuuuuk"], 3, 9)   # scarf
        if tier == 2: c.stamp(["ku", "kU", "kk"], 10, 10)
        if tier >= 3:   # wizard hat
            c.stamp(["....kk....", "...kuuk...", "..kuuUUk..", "kkkkkkkkkk"], 3, 0)
        if tier == 4:   # ice tiara instead + sparkles
            c.stamp(["i.i.i.i.", "iiiiiiii"], 4, 0)
            c.put(1, 6, PALETTE['i']); c.put(14, 4, PALETTE['i'])
    pips(c, tier); return c

def chest(tier):
    c = Canvas(); card(c, 'cache', tier)
    body, band, latch = {1: ('l', 'L', 'L'), 2: ('l', 'M', 'm'), 3: ('m', 'M', 'y'), 4: ('y', 'Y', 'r')}[tier]
    B, D, Lt = body, band, latch
    c.stamp([
        ".kkkkkkkkkk.",
        f"k{B}{B}{B}{B}{B}{B}{B}{B}{B}{B}k",
        f"k{D}{D}{D}{D}{D}{D}{D}{D}{D}{D}k",
        f"k{B}{B}{B}{B}{Lt}{Lt}{B}{B}{B}{B}k",
        "kkkkkkkkkkkk",
        f"k{B}{D}{B}{B}{Lt}{Lt}{B}{B}{D}{B}k",
        f"k{B}{D}{B}{B}kk{B}{B}{D}{B}k",
        f"k{B}{D}{B}{B}{B}{B}{B}{B}{D}{B}k",
        "kkkkkkkkkkkk",
    ], 2, 3)
    if tier >= 3: c.put(4, 4, PALETTE['w']); c.put(3, 9, PALETTE['w'])   # shine
    if tier == 4:
        c.stamp(["kyk", "yYy"], 6, 1)   # coins on top
    pips(c, tier); return c

# ---------------------------------------------------------------- raw items (no card)
RAW = {
 'yarn': [
    "................",
    "................",
    ".....kkkkk......",
    "....kooqqok.....",
    "...koOoqoOok....",
    "..kooOooOooOk...",
    "..koooOOooook...",
    "..kOooooOOook...",
    "..kOOooooooOk...",
    "...kOOOooOOk....",
    "....kOOOOOk.k...",
    ".....kkkkkk.ok..",
    "............kok.",
    ".............kk.",
    "................",
    "................"],
 'catnip': [
    "................",
    "......kk........",
    ".....knnk.......",
    ".....knnk.......",
    "..kk.kNnk.kk....",
    ".knnkkNnkknnk...",
    ".knnnkNnknnNk...",
    "..kNNnkNknNk....",
    "...kkNkNkNk.....",
    ".....kkNNk......",
    ".......kNk......",
    ".......kNk......",
    "......kNNk......",
    "......kkk.......",
    "................",
    "................"],
 'feather': [
    "................",
    "...........kk...",
    "..........kvvk..",
    ".........kvvvk..",
    "........kvvvVk..",
    ".......kvvvVk...",
    "......kvvwVk....",
    ".....kvvwVVk....",
    "....kvvwVVk.....",
    "....kvwVVk......",
    "...kvwVVk.......",
    "...kwVVk........",
    "..kVVkk.........",
    ".kLk............",
    ".kk.............",
    "................"],
 'ice': [
    "................",
    "................",
    "...kkkkkkkkk....",
    "..kiiiiiiiiuk...",
    "..kiwwiiiiiuk...",
    "..kiwiiiiiuuk...",
    "..kiiiiiiuuuk...",
    "..kiiiiiuuuuk...",
    "..kiiiiuuuuUk...",
    "..kiiiuuuuuUk...",
    "..kiuuuuuuUUk...",
    "..kuuuuuUUUUk...",
    "...kkkkkkkkk....",
    "................",
    "................",
    "................"],
 'coin': [
    "................",
    "................",
    ".....kkkkkk.....",
    "....kyyyyyyk....",
    "...kyywyyyyYk...",
    "..kyywYYYYyyYk..",
    "..kyyYyYYyYyYk..",
    "..kyyyYyyYyyYk..",
    "..kyyYYYYYYyYk..",
    "..kyyyYYYYyyYk..",
    "...kyyyyyyyYk...",
    "....kYYYYYYk....",
    ".....kkkkkk.....",
    "................",
    "................",
    "................"],
}
def raw(name):
    c = Canvas(); c.stamp(RAW[name], 0, 0); return c

# ---------------------------------------------------------------- iceberg cats (sit in the sea)
def iceberg(tier):
    c = Canvas()
    w = {1: 5, 2: 6, 3: 7, 4: 7}[tier]
    top = {1: 11, 2: 9, 3: 8, 4: 7}[tier]
    for y in range(top, 15):
        half = w if y > top else w - 1
        for x in range(8 - half, 8 + half):
            edge = x == 8 - half or x == 8 + half - 1 or y == top
            c.put(x, y, PALETTE['k'] if edge else (PALETTE['i'] if x < 8 else PALETTE['u']))
    for x in range(8 - w, 8 + w): c.put(x, 14, PALETTE['b'])   # waterline
    for x in range(8 - w + 1, 8 + w - 1): c.put(x, 13, PALETTE['U'])
    cat(c, 'snow', 4, top - 6, kitten=True)
    if tier >= 3: c.stamp(["kuuuuuuk"], 4, top)   # scarf
    if tier == 4: c.stamp(["y.y.y.y.", "yyyyyyyy"], 4, top - 8)
    return c

# ---------------------------------------------------------------- mice (walking up the screen)
MOUSE = [   # kept for the template check
    "................"] * 16
def mouse_up(c, cx, cy, s, fur, shade, angry=False):
    """A mouse seen from above, nose up: round ears, eyes, body, pink tail trailing down. s = scale."""
    c.line(int(cx), int(cy + 4 * s), int(cx + 2 * s), int(cy + 7.5 * s), 'p')      # tail
    c.ellipse(cx, cy + 1.6 * s, 4.2 * s, 4.2 * s, fur); c.ellipse(cx + 0.8 * s, cy + 2.4 * s, 3.2 * s, 3 * s, shade)   # body
    for ex in (-1, 1):
        c.ellipse(cx + ex * 3.1 * s, cy - 3.2 * s, 2.3 * s, 2.3 * s, fur); c.ellipse(cx + ex * 3.1 * s, cy - 3.2 * s, 1.3 * s, 1.3 * s, 'p')
    c.ellipse(cx, cy - 2.4 * s, 2.9 * s, 2.7 * s, fur)                                # head
    c.ellipse(cx, cy - 5.2 * s, 1.2 * s, 1.6 * s, fur); c.put(int(cx), int(cy - 6.6 * s), PALETTE['p'])   # snout + nose
    for ex in (-1, 1): c.put(int(cx + ex * 1.4 * s + (0 if ex < 0 else 0)), int(cy - 2.8 * s), PALETTE['r' if angry else 'k'])
    for fx in (-1, 1): c.put(int(cx + fx * 3.8 * s), int(cy + 0.5 * s), PALETTE['p']); c.put(int(cx + fx * 3.6 * s), int(cy + 4.2 * s), PALETTE['p'])
def mouse(kind):
    c = Canvas()
    if kind == 'mouse': mouse_up(c, 8, 8, 1, 'g', 'G')
    elif kind == 'shrew':
        mouse_up(c, 8, 8, 0.8, 't', 'T', angry=True)
        for x in (5, 11): c.put(x, 14, PALETTE['w']); c.put(x, 15, PALETTE['w'])   # speed streaks
    else:   # rat: bigger, darker, helmet and back plate
        mouse_up(c, 8, 8, 1.1, 'a', 'A', angry=True)
        c.ellipse(8, 5.2, 2.6, 1.6, 'm'); c.ellipse(8.5, 10, 2.4, 2.2, 'm'); c.put(8, 10, PALETTE['M'])
    c.outline(); return c

# ---------------------------------------------------------------- wall slots (16x16), castle to the left
def wall(kind):
    c = Canvas()
    stone()(c)
    for x in range(16):   # battlement trim along the bottom with little cat ears
        c.put(x, 13, PALETTE['C']); c.put(x, 14, PALETTE['C']); c.put(x, 15, PALETTE['k'] if x in (0, 1, 7, 8, 14, 15) else None)
    for x in (2, 9): c.put(x, 15, PALETTE['C']); c.put(x + 3, 15, PALETTE['C'])
    if kind == 'wall':
        c.stamp([".o.o.", "o...o", ".ooo.", ".ooo."], 5, 5)   # paw print
    else:
        x0, y0, x1, y1 = (2, 2, 14, 12) if kind == 'window' else (1, 1, 15, 15)
        for y in range(y0, y1):
            for x in range(x0, x1): c.px[y][x] = None
        frame = 'C' if kind == 'window' else 'L'
        for x in range(x0 - 1, x1 + 1):
            c.put(x, y0 - 1, PALETTE[frame])
            if y1 < 16: c.put(x, y1, PALETTE[frame])
        for y in range(y0 - 1, min(y1 + 1, 16)):
            c.put(x0 - 1, y, PALETTE[frame]); c.put(x1, y, PALETTE[frame])
    return c

def stone():
    def draw(c):
        for y in range(16):
            for x in range(16): c.put(x, y, PALETTE['c'])
        for x in range(16): c.put(x, 6, PALETTE['W']); c.put(x, 12, PALETTE['W'])
        for y in range(16):
            if y < 6: c.put(5, y, PALETTE['W']); c.put(12, y, PALETTE['W'])
            elif y < 12: c.put(1, y, PALETTE['W']); c.put(9, y, PALETTE['W'])
    return draw
def stone_tex():
    c = Canvas(); stone()(c); return c

# ---------------------------------------------------------------- Rat King (32x32, walking left)
def rat_king():
    c = Canvas(32, 32)
    c.ellipse(16, 21, 11, 9, 'r'); c.ellipse(17, 23, 9, 7, 'R')                       # cape over its back
    c.rect(8, 13, 25, 15, 'w'); [c.put(x, 14, PALETTE['k']) for x in (11, 16, 21)]    # ermine trim
    mouse_up(c, 16, 15, 2.2, 'a', 'A', angry=True)
    c.ellipse(16, 21, 10, 7, 'r'); c.ellipse(17.5, 23, 8, 5, 'R'); c.rect(7, 15, 26, 17, 'w')   # cape drawn over the body
    c.rect(11, 3, 22, 6, 'y'); c.rect(11, 5, 22, 6, 'Y')                              # crown band
    for x in (11, 15, 19): c.rect(x, 0, x + 3, 3, 'y')
    c.put(16, 4, PALETTE['r'])
    c.outline(); return c

# ---------------------------------------------------------------- Captain Whiskers, the guide (32x32)
def guide(talking):
    c = Canvas(32, 32)
    c.ellipse(16, 31, 13, 7, 'z'); c.rect(14, 25, 18, 32, 'Z')             # coat
    c.put(16, 27, PALETTE['y']); c.put(16, 30, PALETTE['y'])               # buttons
    for ex in (8, 24):                                                     # ears
        for i in range(5): c.rect(ex - (4 - i) // 2 - (0 if ex < 16 else 0), 8 + i, ex + (4 - i) // 2 + 1, 9 + i, 'o')
    c.ellipse(16, 17, 10.5, 8.5, 'o'); c.ellipse(17, 19, 9, 6, 'O'); c.ellipse(15, 16, 9, 6, 'o')   # head with shade
    c.ellipse(16, 21, 5, 3, 'w')                                           # muzzle
    for x in (11, 20):
        c.rect(x, 15, x + 2, 18, 'e'); c.rect(x + 1, 15, x + 2, 18, 'k'); c.put(x, 15, PALETTE['w'])   # eyes
    c.rect(15, 19, 17, 20, 'p')                                            # nose
    if talking: c.rect(14, 21, 18, 24, 'R'); c.rect(15, 22, 17, 23, 'p')   # open mouth
    else: c.put(14, 21, PALETTE['k']); c.put(17, 21, PALETTE['k']); c.rect(15, 22, 17, 23, 'k')
    for side in (-1, 1):                                                   # whiskers
        c.line(16 + side * 6, 20, 16 + side * 13, 19, 'W'); c.line(16 + side * 6, 22, 16 + side * 13, 23, 'W')
    c.rect(7, 4, 25, 9, 'z'); c.rect(5, 9, 27, 11, 'Z')                    # captain's hat + brim
    c.rect(15, 5, 17, 8, 'y'); c.put(14, 6, PALETTE['y']); c.put(17, 6, PALETTE['y'])   # badge
    c.outline()
    return c

# ---------------------------------------------------------------- shots and effects
def arrow16():   # pointing down (the game flips it to point up)
    c = Canvas()
    c.rect(7, 3, 9, 12, 'l'); c.rect(8, 3, 9, 12, 'L')
    for i in range(3): c.rect(5 + i, 11 + i, 11 - i, 12 + i, 'm')
    c.put(7, 14, PALETTE['m']); c.put(8, 14, PALETTE['M'])
    c.rect(5, 1, 7, 4, 'r'); c.rect(9, 1, 11, 4, 'r'); c.put(6, 1, PALETTE['R']); c.put(9, 1, PALETTE['R'])
    c.outline(); return c
def bullet16():  # flying right (flipped to fly left)
    c = Canvas()
    for x in range(1, 7): c.put(x, 7, PALETTE['q'] if x > 3 else PALETTE['y'])
    c.rect(7, 6, 13, 10, 'y'); c.rect(7, 8, 13, 10, 'Y'); c.rect(13, 7, 14, 9, 'Y'); c.put(8, 6, PALETTE['w'])
    c.outline(); return c
def puff(frame):
    c = Canvas()
    blobs = [(8, 8, 4), (5, 7, 3), (11, 7, 3), (6, 11, 3), (10, 11, 3)] if frame == 0 else \
            [(5, 6, 3), (11, 6, 3), (8, 10, 3.5), (3.5, 11, 2), (12.5, 11, 2)]
    for x, y, r in blobs: c.ellipse(x, y, r, r, 'f')
    for x, y, r in blobs: c.ellipse(x + 0.6, y + 0.8, r * 0.6, r * 0.5, 'F')
    for x, y, r in blobs: c.ellipse(x - 0.5, y - 0.6, r * 0.5, r * 0.4, 'f')
    c.outline(); return c

def icon8(name):
    c = Canvas(8, 8)
    if name == 'heart':
        c.stamp([".rr.rr..", "rwrrrrr.", "rrrrrrR.", "rrrrrRR.", ".rrrRR..", "..rRR...", "...R....", "........"], 0, 0)
    elif name == 'moves':   # swap arrows
        c.stamp(["....w...", "wwwwww..", "....w...", "........", "..w.....", ".wwwwwww", "..w.....", "........"], 0, 0)
    elif name == 'sun':
        c.stamp(["...y....", ".y.y.y..", "..yyy...", "yyyYyyy.", "..yyy...", ".y.y.y..", "...y....", "........"], 0, 0)
    elif name == 'moon':
        c.stamp(["..qqq...", ".qq.....", "qq......", "qq......", "qq......", ".qq...q.", "..qqqq..", "........"], 0, 0)
    elif name == 'yarnshot':
        c.ellipse(4, 4, 3.2, 3.2, 'o'); c.line(2, 3, 6, 5, 'O'); c.outline()
    elif name == 'arrowshot':
        c.rect(3, 0, 5, 6, 'l'); c.stamp(["..mmm...", "...m...."], 0, 6)
    elif name == 'bulletshot':
        c.rect(1, 3, 7, 6, 'y'); c.rect(1, 5, 7, 6, 'Y'); c.outline()
    elif name == 'frostshot':
        c.ellipse(4, 4, 3, 3, 'i'); c.outline()
    elif name == 'coinshot':
        c.ellipse(4, 4, 3, 3, 'y'); c.outline()
    elif name == 'corner':
        c.stamp(["kkkkkkkk", "kwwwwwwk", "kwkkkkkk", "kwk.....", "kwk.....", "kwk.....", "kwk.....", "kkk....."], 0, 0)
    elif name == 'spark':
        c.stamp(["........", "...w....", "...w....", ".wwqww..", "...w....", "...w....", "........", "........"], 0, 0)
    elif name == 'sparkbig':
        c.stamp(["...w....", ".w.w.w..", "..wqw...", "wwqyqww.", "..wqw...", ".w.w.w..", "...w....", "........"], 0, 0)
    elif name == 'flash':
        c.stamp(["..y.y...", ".yqqqy..", "yqwwwqy.", ".qwwwq..", "yqwwwqy.", ".yqqqy..", "..y.y...", "........"], 0, 0)
    elif name == 'snow':
        c.stamp(["...i....", ".i.i.i..", "..iwi...", "iiwwwii.", "..iwi...", ".i.i.i..", "...i....", "........"], 0, 0)
    elif name == 'barfull':
        c.stamp(["........", "kkkkkkkk", "pppppppp", "rrrrrrrr", "rrrrrrrr", "RRRRRRRR", "kkkkkkkk", "........"], 0, 0)
    elif name == 'barempty':
        c.stamp(["........", "kkkkkkkk", "AAAAAAAA", "zzzzzzzz", "zzzzzzzz", "ZZZZZZZZ", "kkkkkkkk", "........"], 0, 0)
    return c

def rug():
    c = Canvas()
    for y in range(16):
        for x in range(16): c.put(x, y, 0xF1E3C9)
    for x, y in ((3, 3), (11, 11)): c.put(x, y, 0xE4D2B2); c.put(x + 1, y, 0xE4D2B2)
    for x, y in ((11, 3), (3, 11)): c.put(x, y, 0xE8D8BC)
    return c
def sea():
    c = Canvas(); c.rect(0, 0, 16, 16, 'b')
    for x0, y in ((1, 4), (9, 11)):
        c.put(x0, y, 0x7FC0EA); c.put(x0 + 1, y - 1, 0x7FC0EA); c.put(x0 + 2, y - 1, 0x7FC0EA); c.put(x0 + 3, y, 0x7FC0EA)
        c.put(x0 + 4, y, 0x7FC0EA); c.put(x0 + 5, y - 1, 0x7FC0EA)
    return c

# ---------------------------------------------------------------- the set
for _t in (HEAD, KITTEN, BODY): grid(_t, strict=True)
for _r in RAW.values(): assert len(_r) == 16 and all(len(r) == 16 for r in _r), _r

def sprites():
    out = {}
    for n in ('yarn', 'catnip', 'feather', 'ice', 'coin'): out['raw_' + n] = raw(n)
    for kind, fn in (('sentry', tower_cat), ('launcher', gun_cat), ('lancer', archer_cat), ('frost', ice_cat), ('cache', chest)):
        for t in range(1, 5): out[f'{kind}{t}'] = fn(t)
    for t in range(1, 5): out[f'iceberg{t}'] = iceberg(t)
    for k in ('mouse', 'shrew', 'rat'): out[k] = mouse(k)
    for k in ('wall', 'window', 'door'): out['wall_' + k] = wall(k)
    out['ratking'] = rat_king(); out['guide'] = guide(False); out['guide_talk'] = guide(True)
    out['arrow'] = arrow16(); out['bullet'] = bullet16(); out['puff0'] = puff(0); out['puff1'] = puff(1)
    for n in ('heart', 'moves', 'sun', 'moon', 'yarnshot', 'bulletshot', 'arrowshot', 'frostshot', 'coinshot',
              'corner', 'spark', 'sparkbig', 'flash', 'snow', 'barfull', 'barempty'): out['i8_' + n] = icon8(n)
    out['rug'] = rug(); out['sea'] = sea(); out['stone'] = stone_tex()
    return out

def preview(path, scale=8):
    sp = sprites()
    names = list(sp)
    cols = 10
    cell = 32 * scale // 2 + 8
    rows = (len(names) + cols - 1) // cols
    W, H = cols * cell, rows * cell
    img = [[(70, 70, 82)] * W for _ in range(H)]
    for i, n in enumerate(names):
        ox, oy = (i % cols) * cell, (i // cols) * cell
        bg = (47, 127, 192) if n.startswith('iceberg') else (241, 227, 201)
        sc = scale // 2 if sp[n].w == 32 else scale
        for y in range(sp[n].h):
            for x in range(sp[n].w):
                p = sp[n].px[y][x]
                rgb = bg if p is None else ((p >> 16) & 255, (p >> 8) & 255, p & 255)
                for dy in range(sc):
                    row = img[oy + y * sc + dy]
                    for dx in range(sc): row[ox + x * sc + dx] = rgb
    with open(path, 'wb') as f:
        f.write(b'P6\n%d %d\n255\n' % (W, H))
        f.write(bytes(v for row in img for px in row for v in px))

def swift(path):
    sp = sprites()
    out = ["// Generated by PixelArt/pixelart.py. Do not edit: change the art there and rerun.",
           "// Hand-made pixel art. Each image: width, height, then pixels as 0xRRGGBB (-1 = transparent).", "",
           "enum PixelArt {", "    static let images: [String: [Int]] = ["]
    for n, c in sp.items():
        vals = [c.w, c.h] + [(-1 if p is None else p) for row in c.px for p in row]
        out.append(f'        "{n}": [' + ",".join(str(v) for v in vals) + "],")
    out += ["    ]", "}", ""]
    open(path, 'w').write("\n".join(out))

if __name__ == '__main__':
    {'preview': preview, 'swift': swift}[sys.argv[1]](sys.argv[2])
