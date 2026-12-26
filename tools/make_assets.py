#!/usr/bin/env python3
"""Genera los recursos gráficos del plugin a partir de assets/reference.png.
Requiere: pillow, numpy, opencv-python. Todas las coordenadas son de la referencia 1536x1024."""
from pathlib import Path
import cv2
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

A = Path(__file__).resolve().parent.parent / "assets"
ref = np.array(Image.open(A / "reference.png").convert("RGB")).astype(np.float32)
H, W = ref.shape[:2]
CANVAS = 288  # lado del lienzo de cada perilla


def mask(points, grow=0, feather=0.0):
    """Máscara antialiasada (0..1) de un polígono."""
    big = Image.new("L", (W * 4, H * 4), 0)
    ImageDraw.Draw(big).polygon([(x * 4, y * 4) for x, y in points], fill=255)
    m = np.array(big.resize((W, H), Image.LANCZOS))
    if grow:
        k = cv2.getStructuringElement(cv2.MORPH_ELLIPSE, (2 * abs(grow) + 1,) * 2)
        m = (cv2.dilate if grow > 0 else cv2.erode)(m, k)
    m = m.astype(np.float32) / 255
    return cv2.GaussianBlur(m, (0, 0), feather) if feather else m


def blend(base, colour, m):
    return base * (1 - m[..., None]) + colour * m[..., None]


def rgba(rgb, alpha):
    return Image.fromarray(np.dstack([np.clip(rgb, 0, 255), alpha * 255]).astype(np.uint8), "RGBA")


def zoomed(origin, pts):
    return [(origin[0] + x / 3, origin[1] + y / 3) for x, y in pts]


rng = np.random.default_rng(7)
bg = ref.copy()

# 1) La "R" de Drowzy se leía como "P": se talla la pata que falta.
leg = [(629, 189), (645, 187), (657, 208), (668, 225), (681, 243), (674, 242),
       (664, 250), (651, 232), (643, 217), (627, 199)]
lm = mask(leg)
patch = ref[175:240, 601:621]  # interior oscuro del asta vertical de la propia letra
dark = np.median(patch.reshape(-1, 3), axis=0)
noise = cv2.GaussianBlur(rng.normal(0, 1, (H, W)).astype(np.float32), (0, 0), 1.2, sigmaY=0.8)
groove = dark[None, None, :] + (noise * 26)[..., None]
shift = lambda m, dx, dy: cv2.warpAffine(m, np.float32([[1, 0, dx], [0, 1, dy]]), (W, H))
bg = blend(bg, np.array([238, 196, 140], np.float32), np.clip(shift(lm, 3, 3) - lm, 0, 1) * 0.85)  # canto iluminado
bg = blend(bg, groove, lm)
bg = blend(bg, np.array([52, 27, 10], np.float32), np.clip(lm - shift(lm, 4, 3), 0, 1) * 0.85)    # sombra del surco

# 2) Perillas
knobs = {
    "left": dict(origin=(230, 400), centre=(376, 549), tilt=19.8,
        cap=[(300,95),(420,65),(480,58),(570,75),(640,110),(715,170),(745,230),(800,390),(812,440),
             (795,520),(750,620),(715,710),(650,750),(520,815),(430,838),(390,838),(330,815),(200,745),
             (150,690),(75,560),(64,510),(68,340),(85,300),(185,160),(230,135)],
        pointer=[(497,122),(562,140),(455,427),(398,412)]),
    "right": dict(origin=(1050, 400), centre=(1195, 550), tilt=16.5,
        cap=[(330,95),(450,65),(510,62),(600,90),(680,135),(760,215),(800,270),(815,350),(820,500),
             (808,580),(770,640),(700,740),(640,800),(590,835),(360,838),(300,820),(240,790),(150,690),
             (60,560),(48,490),(55,410),(120,260),(150,195),(230,140)],
        pointer=[(522,112),(590,130),(502,417),(438,405)]),
}
for name, k in knobs.items():
    cx, cy = k["centre"]
    box = (cx - CANVAS // 2, cy - CANVAS // 2, cx + CANVAS // 2, cy + CANVAS // 2)
    cap_pts, ptr_pts = zoomed(k["origin"], k["cap"]), zoomed(k["origin"], k["pointer"])
    cap_m = mask(cap_pts)
    pm = mask(ptr_pts, grow=4)
    clean = cv2.inpaint(ref.astype(np.uint8), (pm > 0.1).astype(np.uint8) * 255, 7,
                        cv2.INPAINT_TELEA).astype(np.float32)
    grain = cv2.GaussianBlur(rng.normal(0, 9, (H, W)).astype(np.float32), (0, 0), 1.0)
    clean = blend(clean, clean + grain[..., None], pm)

    # Separar la luz (fija) del relieve (gira con la perilla)
    inside = mask(cap_pts, grow=-1)
    lum = clean.mean(axis=2)
    low = cv2.GaussianBlur(lum * inside, (0, 0), 24) / np.maximum(cv2.GaussianBlur(inside, (0, 0), 24), 1e-3)
    mean = float((lum * inside).sum() / inside.sum())
    ratio = 1 + (low / mean - 1) * 0.85
    flat = clean / np.maximum(ratio, 0.4)[..., None]
    rgba(flat, cap_m).crop(box).save(A / f"knob_{name}_cap.png")

    dk, lt = np.array([48.0, 22, 4]), np.array([255.0, 205, 140])  # sombra y luz cálidas
    alpha = np.where(ratio < 1, (1 - ratio) * mean / (mean - dk.mean()), (ratio - 1) * mean / (lt.mean() - mean))
    colour = np.where((ratio < 1)[..., None], dk, lt)
    rgba(colour, np.clip(alpha, 0, 1) * mask(cap_pts, grow=-3, feather=2)).crop(box).save(A / f"knob_{name}_light.png")

    # Indicador: se endereza y se coloca exactamente radial, para que marque el valor real
    spr = rgba(ref, mask(ptr_pts, grow=2, feather=0.6))
    spr = spr.crop(spr.getchannel("A").getbbox())
    spr = spr.rotate(k["tilt"], resample=Image.BICUBIC, expand=True)
    spr = spr.crop(spr.getchannel("A").getbbox())
    canvas = Image.new("RGBA", (CANVAS, CANVAS))
    canvas.alpha_composite(spr, (CANVAS // 2 - spr.width // 2, CANVAS // 2 - 62 - spr.height // 2))
    canvas.save(A / f"knob_{name}_pointer.png")

    # Fondo: el hueco bajo la perilla queda como zócalo oscuro
    socket = np.array([48, 27, 13], np.float32) + (noise * 14)[..., None]
    bg = blend(bg, socket, mask(cap_pts, grow=3, feather=1.2))

# 3) Interruptor
lever = zoomed((750, 510), [(86,204),(104,186),(216,186),(242,199),(266,245),(297,300),(306,332),
                            (303,372),(282,424),(251,452),(130,449),(103,427),(93,380),(86,250)])
lm = mask(lever, grow=1, feather=0.5)
spr = rgba(ref, lm)
shadow = rgba(np.zeros((H, W, 3)), shift(mask(lever, feather=4), 4, 7) * 0.65)
shadow.alpha_composite(spr)
shadow.crop((772, 566, 864, 674)).save(A / "switch_lever.png")

fill = bg.copy()
top, bottom = bg[562].copy(), bg[676].copy()
for y in range(563, 676):
    t = (y - 562) / 114
    fill[y] = top * (1 - t) + bottom * t
fill = np.minimum(fill + (noise * 8)[..., None], np.array([62, 36, 18], np.float32))
slot = mask([(779,553),(790,537),(837,536),(852,556),(855,680),(840,699),(790,700),(777,682)], feather=1.0)
bg = blend(bg, fill, mask(lever, grow=5, feather=2.0) * slot)

Image.fromarray(np.clip(bg, 0, 255).astype(np.uint8)).save(A / "background.jpg", quality=93, subsampling=0)

# Vista previa (simulación con los mismos recursos; NO es una captura del plugin)
def preview(thr, ratio, hard, path):
    out = Image.open(A / "background.jpg").convert("RGBA")
    for name, p in (("left", (thr + 60) / 60), ("right", np.log(ratio) / np.log(20))):
        k = knobs[name]
        angle = -125 + 250 * p
        pos = (k["centre"][0] - CANVAS // 2, k["centre"][1] - CANVAS // 2)
        load = lambda s: Image.open(A / f"knob_{name}_{s}.png")
        out.alpha_composite(load("cap").rotate(-(angle - k["tilt"]), Image.BICUBIC), pos)
        out.alpha_composite(load("light"), pos)
        out.alpha_composite(load("pointer").rotate(-angle, Image.BICUBIC), pos)
    out.alpha_composite(Image.open(A / "switch_lever.png"), (772, 566 + (32 if hard else -28)))
    out.convert("RGB").save(path)

docs = A.parent / "docs"
docs.mkdir(exist_ok=True)
preview(-18, 4, False, docs / "preview_default.png")
preview(-60, 20, True, docs / "preview_extremos.png")
