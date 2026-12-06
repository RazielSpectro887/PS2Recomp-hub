# -*- coding: utf-8 -*-
"""Gera o icone oficial do PS2Recomp Hub (assets/ps2xhub.ico) em codigo (Pillow).

Motivo original: controle de jogo estilizado em ciano sobre o azul-petroleo do
modo Avancado — le-se bem ate em 16x16 (barra de tarefas). Nenhum sprite ou
logo de terceiros. Deterministico: rodar de novo reproduz igual.

Uso:  python scripts/gerar-icone.py
Saida: assets/ps2xhub.ico (+ preview assets/ps2xhub-icone-preview.png)
"""
import math
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "ps2xhub.ico"
PREVIEW = ROOT / "assets" / "ps2xhub-icone-preview.png"

CYAN = (0, 214, 255)
CYAN_DIM = (0, 120, 155)
LIGHT = (224, 246, 255)
TOP = (3, 16, 26)
BOTTOM = (8, 42, 58)
BODY = (14, 66, 88)

S = 1024  # master; os tamanhos do .ico sao reducoes dele


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def draw_icon(size):
    """Desenha o tile + controle num canvas `size` x `size` (RGBA)."""
    u = size / S  # unidade: geometria pensada em 1024

    def rr(box, rad, **kw):
        d.rounded_rectangle([box[0] * u, box[1] * u, box[2] * u, box[3] * u],
                            radius=rad * u, **kw)

    img = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    d = ImageDraw.Draw(img)

    # Tile com cantos arredondados e gradiente vertical prototipo.
    tile = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    td = ImageDraw.Draw(tile)
    td.rounded_rectangle([70 * u, 70 * u, 954 * u, 954 * u], radius=180 * u,
                         fill=TOP + (255,))
    grad = Image.new("RGBA", (size, size), (0, 0, 0, 0))
    gp = grad.load()
    for y in range(size):
        c = lerp(TOP, BOTTOM, y / max(size - 1, 1)) + (255,)
        for x in range(size):
            gp[x, y] = c
    mask = Image.new("L", (size, size), 0)
    md = ImageDraw.Draw(mask)
    md.rounded_rectangle([70 * u, 70 * u, 954 * u, 954 * u], radius=180 * u, fill=255)
    img = Image.composite(grad, tile, mask)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle([70 * u, 70 * u, 954 * u, 954 * u], radius=180 * u,
                        outline=CYAN_DIM + (255,), width=max(2, int(10 * u)))

    # Corpo do controle (capsula larga com pegas nas laterais).
    body = (176, 352, 848, 672)
    d.rounded_rectangle([body[0] * u, body[1] * u, body[2] * u, body[3] * u],
                        radius=160 * u, fill=BODY + (255,),
                        outline=CYAN + (255,), width=max(2, int(26 * u)))

    # D-pad (cruz) a esquerda, contido no corpo.
    cx, cy = 335 * u, 512 * u
    half_len, half_thick = 100 * u, 30 * u
    d.rounded_rectangle([cx - half_len, cy - half_thick, cx + half_len, cy + half_thick],
                        radius=half_thick * 0.8, fill=CYAN + (255,))
    d.rounded_rectangle([cx - half_thick, cy - half_len, cx + half_thick, cy + half_len],
                        radius=half_thick * 0.8, fill=CYAN + (255,))

    # Botoes em losango a direita.
    bcx, bcy, off, br = 694 * u, 512 * u, 54 * u, 30 * u
    for (bx, by, col) in [(bcx, bcy - off, LIGHT), (bcx + off, bcy, CYAN),
                          (bcx, bcy + off, (0, 165, 205)), (bcx - off, bcy, (255, 255, 255))]:
        d.ellipse([bx - br, by - br, bx + br, by + br], fill=col + (255,))

    # Touchpad central + ponto hub.
    d.rounded_rectangle([452 * u, 420 * u, 572 * u, 470 * u], radius=18 * u,
                        outline=LIGHT + (255,), width=max(2, int(14 * u)))
    r = 26 * u
    d.ellipse([512 * u - r, 556 * u - r, 512 * u + r, 556 * u + r],
              outline=CYAN + (255,), width=max(2, int(16 * u)))
    d.ellipse([512 * u - r * 0.4, 556 * u - r * 0.4, 512 * u + r * 0.4, 556 * u + r * 0.4],
              fill=CYAN + (255,))

    return img


def main():
    master = draw_icon(S)
    sizes = [(256, 256), (128, 128), (64, 64), (48, 48), (32, 32),
             (24, 24), (20, 20), (16, 16)]
    master.save(OUT, format="ICO", sizes=sizes)
    preview = master.resize((512, 512), Image.LANCZOS)
    checker = Image.new("RGBA", (512, 512), (45, 45, 48, 255))
    cd = ImageDraw.Draw(checker)
    for y in range(0, 512, 32):
        for x in range(0, 512, 32):
            if (x // 32 + y // 32) % 2 == 0:
                cd.rectangle([x, y, x + 31, y + 31], fill=(62, 62, 66, 255))
    checker.alpha_composite(preview)
    checker.save(PREVIEW)
    print("OK:", OUT)
    print("OK:", PREVIEW)


if __name__ == "__main__":
    main()
