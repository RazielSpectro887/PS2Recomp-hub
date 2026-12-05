# -*- coding: utf-8 -*-
"""Gera as artes de divulgação do PS2Recomp Hub (assets/divulgacao/).

Arte 100% original desenhada em código (Pillow): celeiro em linhas de circuito,
engrenagens e paleta azul-petróleo/ciano do modo Avançado. Nenhum sprite ou
logo de terceiros. Determinístico (semente fixa): rodar de novo reproduz igual.

Uso:  python scripts/gerar-artes.py
Saída: assets/divulgacao/*.png
"""
import math
import random
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "divulgacao"
FONT_PATH = ROOT / "ps2xStudio" / "external" / "Font" / "Font_1.ttf"

CYAN = (0, 214, 255)
CYAN_DIM = (0, 120, 155)
LIGHT = (224, 246, 255)
TOP = (3, 16, 26)
BOTTOM = (8, 42, 58)


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def base_canvas(w, h, seed):
    img = Image.new("RGB", (w, h), TOP)
    px = img.load()
    for y in range(h):
        c = lerp(TOP, BOTTOM, y / max(h - 1, 1))
        for x in range(0, w, 4):
            for dx in range(4):
                if x + dx < w:
                    px[x + dx, y] = c
    overlay = Image.new("RGBA", (w, h), (0, 0, 0, 0))
    d = ImageDraw.Draw(overlay)
    rng = random.Random(seed)
    # Trilhas de circuito em ângulos retos, com nós.
    for _ in range(26):
        x = rng.randrange(0, w)
        y = rng.randrange(0, h)
        pts = [(x, y)]
        for _seg in range(rng.randrange(3, 7)):
            if rng.random() < 0.5:
                x += rng.choice([-1, 1]) * rng.randrange(40, 220)
            else:
                y += rng.choice([-1, 1]) * rng.randrange(40, 220)
            x = max(0, min(w - 1, x))
            y = max(0, min(h - 1, y))
            pts.append((x, y))
        alpha = rng.randrange(35, 110)
        d.line(pts, fill=CYAN + (alpha,), width=2)
        for (nx, ny) in pts[1:]:
            r = rng.randrange(3, 7)
            d.ellipse([nx - r, ny - r, nx + r, ny + r], fill=CYAN + (alpha + 40,))
    # Linhas de varredura sutis.
    for yy in range(0, h, 6):
        d.line([(0, yy), (w, yy)], fill=(255, 255, 255, 7), width=1)
    return Image.alpha_composite(img.convert("RGBA"), overlay)


def gear(draw, cx, cy, r, teeth, color, width=4):
    pts = []
    steps = teeth * 2
    for i in range(steps * 2):
        ang = (math.pi * 2) * i / (steps * 2)
        rad = r if i % 2 == 0 else r * 0.82
        pts.append((cx + rad * math.cos(ang), cy + rad * math.sin(ang)))
    draw.line(pts + [pts[0]], fill=color, width=width, joint="curve")
    inner = r * 0.34
    draw.ellipse([cx - inner, cy - inner, cx + inner, cy + inner], outline=color, width=width)


def barn(draw, cx, base_y, w, h, outline, fill, width=5):
    x0, x1 = cx - w / 2, cx + w / 2
    wall_top = base_y - h * 0.52
    pts = [
        (x0, base_y),
        (x0, wall_top),
        (x0 + w * 0.16, wall_top - h * 0.20),
        (cx, base_y - h),
        (x1 - w * 0.16, wall_top - h * 0.20),
        (x1, wall_top),
        (x1, base_y),
    ]
    draw.polygon(pts, fill=fill)
    draw.line(pts + [pts[0]], fill=outline, width=width, joint="curve")
    # Porta com X
    dw, dh = w * 0.36, h * 0.44
    dx0, dy0 = cx - dw / 2, base_y - dh
    draw.rectangle([dx0, dy0, cx + dw / 2, base_y], outline=outline, width=width)
    draw.line([(dx0, dy0), (cx + dw / 2, base_y)], fill=outline, width=max(2, width - 2))
    draw.line([(cx + dw / 2, dy0), (dx0, base_y)], fill=outline, width=max(2, width - 2))
    # Janela do sótão
    sw = w * 0.16
    sy = base_y - h * 0.78
    draw.rectangle([cx - sw / 2, sy, cx + sw / 2, sy + sw], outline=outline,
                   width=max(2, width - 2))


def font(size):
    return ImageFont.truetype(str(FONT_PATH), size)


def text(draw, xy, s, size, fill=LIGHT):
    draw.text(xy, s, font=font(size), fill=fill)


def text_centered(draw, cx, y, s, size, fill=LIGHT):
    f = font(size)
    w = draw.textlength(s, font=f)
    draw.text((cx - w / 2, y), s, font=f, fill=fill)


def version_pill(draw, x, y, label):
    f = font(38)
    tw = draw.textlength(label, font=f)
    draw.rounded_rectangle([x, y, x + tw + 48, y + 64], radius=32,
                           outline=CYAN + (255,), width=3)
    draw.text((x + 24, y + 10), label, font=f, fill=CYAN + (255,))


def arte1_banner():
    w, h = 2048, 1024
    img = base_canvas(w, h, seed=11)
    d = ImageDraw.Draw(img)
    # Engrenagens + celeiro à direita
    gear(d, 1660, 300, 130, 12, CYAN_DIM + (200,), 5)
    gear(d, 1860, 460, 84, 10, CYAN + (170,), 4)
    barn(d, 1500, 860, 560, 540, CYAN + (255,), (6, 34, 48, 235), 6)
    # Disco estilizado entre o texto e o celeiro
    cx, cy, r = 1055, 640, 95
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=CYAN_DIM + (220,), width=5)
    d.ellipse([cx - 26, cy - 26, cx + 26, cy + 26], outline=CYAN + (220,), width=4)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], outline=CYAN + (60,), width=14)
    # Texto à esquerda
    text(d, (90, 300), "PS2Recomp Hub", 96)
    d.rectangle([94, 430, 470, 440], fill=CYAN + (255,))
    text(d, (90, 470), "A interface desktop para", 44, LIGHT)
    text(d, (90, 540), "recompilar jogos de PS2", 44, LIGHT)
    text(d, (90, 615), "português  ·  english", 34, CYAN_DIM + (255,))
    version_pill(d, 90, 740, "v0.1.0")
    return img.convert("RGB")


def arte2_capa():
    w = h = 1400
    img = base_canvas(w, h, seed=23)
    d = ImageDraw.Draw(img)
    gear(d, 700, 430, 215, 14, CYAN_DIM + (170,), 6)
    gear(d, 700, 430, 120, 10, CYAN + (120,), 4)
    barn(d, 700, 800, 620, 590, CYAN + (255,), (6, 34, 48, 240), 7)
    text_centered(d, 700, 905, "PS2Recomp Hub", 88)
    d.rectangle([540, 1025, 860, 1035], fill=CYAN + (255,))
    text_centered(d, 700, 1065, "recompilar ficou simples", 42, CYAN_DIM + (255,))
    text_centered(d, 700, 1140, "v0.1.0", 38, LIGHT)
    return img.convert("RGB")


def arte3_minimalista():
    w, h = 2048, 1024
    img = base_canvas(w, h, seed=37)
    d = ImageDraw.Draw(img)
    gear(d, 1710, 330, 95, 12, CYAN_DIM + (160,), 4)
    barn(d, 1580, 820, 520, 500, CYAN + (235,), (6, 34, 48, 200), 5)
    text(d, (90, 770), "PS2Recomp Hub", 64)
    text(d, (94, 860), "v0.1.0", 40, CYAN + (255,))
    return img.convert("RGB")


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    arte1_banner().save(OUT / "arte-1-banner-amplo.png", optimize=True)
    arte2_capa().save(OUT / "arte-2-capa-release.png", optimize=True)
    arte3_minimalista().save(OUT / "arte-3-minimalista.png", optimize=True)
    print("Artes geradas em", OUT)


if __name__ == "__main__":
    main()
