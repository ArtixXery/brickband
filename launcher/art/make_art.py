"""Draws the launcher's art and the programs' icon: original drawings, no game assets.

  python launcher/art/make_art.py        (needs Pillow, for the icon)

background.svg: a dark stage with tentacles of round studs, rays, a brick wall and the emblem: a winged toy skull.
emblem.svg: the skull in its ring.
../../res/icon.ico: the emblem on a black tile.
"""
import math
import os
import random

here = os.path.dirname(os.path.abspath(__file__))
random.seed(11)


def curve(p0, p1, p2, p3, n=14):
    return [tuple((1 - t) ** 3 * a + 3 * (1 - t) ** 2 * t * b + 3 * (1 - t) * t * t * c + t ** 3 * d
                  for a, b, c, d in zip(p0, p1, p2, p3)) for t in (i / n for i in range(n + 1))]


def ellipse(cx, cy, rx, ry, a=0.0, n=40):
    c, s = math.cos(a), math.sin(a)
    return [(cx + rx * math.cos(t) * c - ry * math.sin(t) * s, cy + rx * math.cos(t) * s + ry * math.sin(t) * c)
            for t in (2 * math.pi * i / n for i in range(n))]


def rounded(x, y, w, h, r, n=8):
    out = []
    for cx, cy, a in ((x + w - r, y + r, -90), (x + w - r, y + h - r, 0), (x + r, y + h - r, 90), (x + r, y + r, 180)):
        out += [(cx + r * math.cos(math.radians(a + 90 * i / n)), cy + r * math.sin(math.radians(a + 90 * i / n))) for i in range(n + 1)]
    return out


def feather(x, y, angle, length, width):
    """A blade from its root to its tip, its trailing edge bent down."""
    a = math.radians(angle)
    ux, uy, vx, vy = math.cos(a), math.sin(a), -math.sin(a), math.cos(a)
    p = lambda u, v: (x + u * ux + v * vx, y + u * uy + v * vy)
    top = curve(p(0, -width * 0.3), p(length * 0.35, -width * 0.75), p(length * 0.8, -width * 0.6), p(length, 0))
    low = curve(p(length, 0), p(length * 0.85, width * 0.45), p(length * 0.4, width * 0.6), p(0, width * 0.4))
    shade = [p(length, 0)] + curve(p(length, 0), p(length * 0.85, width * 0.45), p(length * 0.4, width * 0.6), p(0, width * 0.4)) + [p(0, width * 0.1)]
    return top + low, shade


def emblem():
    """Polygons (points, fill), about 5 wide and 2.6 high, centred on the skull."""
    out = []
    for side in (-1, 1):
        flip = lambda pts: [(side * px, py) for px, py in pts]
        rows = (((0.55, 0.50), (1.00, -0.55), 8, (28, -58), (1.25, 1.75), 0.30),
                ((0.50, 0.35), (0.92, -0.50), 7, (20, -62), (0.85, 1.15), 0.27),
                ((0.45, 0.20), (0.85, -0.42), 6, (10, -66), (0.50, 0.66), 0.25))
        for (x0, y0), (x1, y1), n, (a0, a1), (l0, l1), w in rows:
            for i in range(n):
                t = i / (n - 1)
                f, s = feather(x0 + (x1 - x0) * t, y0 + (y1 - y0) * t, a0 + (a1 - a0) * t, l0 + (l1 - l0) * t, w)
                grow = [(px + (px - (x0 + 0.5)) * 0.022, py + (py - 0.0) * 0.022) for px, py in f]
                out += [(flip(grow), "#0b0b0d"), (flip(f), "#f4f4f0"), (flip(s), "#b9bac2")]
    # the disc behind the skull: a red burst in a studded ring
    out += [(ellipse(0, 0.02, 0.98, 0.98), "#0b0b0d"), (ellipse(0, 0.02, 0.93, 0.93), "#f4f4f0"), (ellipse(0, 0.02, 0.89, 0.89), "#0b0b0d")]
    out += [(ellipse(0.83 * math.cos(t), 0.02 + 0.83 * math.sin(t), 0.042, 0.042, n=12), "#ffd500") for t in (2 * math.pi * i / 28 for i in range(28))]
    burst = []
    for i in range(72):
        r, t = (0.76 if i % 2 else 0.66), 2 * math.pi * i / 72
        burst.append((r * math.cos(t), 0.02 + r * math.sin(t)))
    out.append((burst, "#d5101f"))
    # the skull: a toy figure's head
    head = "#f7f7f3"
    for grow, c in ((0.045, "#0b0b0d"), (0, head)):
        out += [(rounded(-0.25 - grow, -0.68 - grow, 0.5 + 2 * grow, 0.3, 0.05), c),
                (rounded(-0.30 - grow, 0.42, 0.6 + 2 * grow, 0.18 + grow, 0.05), c),
                (rounded(-0.55 - grow, -0.53 - grow, 1.10 + 2 * grow, 1.04 + 2 * grow, 0.27 + grow), c)]
    out += [(rounded(-0.25, -0.57, 0.5, 0.045, 0.02), "#c4c5cc"), (rounded(0.40, -0.30, 0.09, 0.58, 0.045), "#d3d4da")]
    ink = "#0b0b0d"
    for side in (-1, 1):
        out.append((ellipse(side * 0.235, -0.13, 0.145, 0.175, side * 0.12), ink))
        out.append(([(side * 0.012, 0.055), (side * 0.085, 0.165), (side * 0.045, 0.185), (side * 0.012, 0.150)], ink))
    mouth = curve((-0.37, 0.215), (-0.20, 0.345), (0.20, 0.345), (0.37, 0.215), 24)
    out.append(([(x, y - 0.018) for x, y in mouth] + [(x, y + 0.022) for x, y in reversed(mouth)], ink))
    for i in range(7):
        x, y = mouth[2 + i * 20 // 6]
        out.append((rounded(x - 0.018, y - 0.062, 0.036, 0.13, 0.015, 3), ink))
    return out


def shade(c, k):
    return "#" + "".join(f"{max(0, min(255, round(int(c[i:i + 2], 16) * k))):02x}" for i in (1, 3, 5))


def background():
    o = ['<svg xmlns="http://www.w3.org/2000/svg" width="1280" height="760" viewBox="0 0 1280 760"><defs>'
         '<radialGradient id="g" cx="900" cy="330" r="760" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#2b2d38"/>'
         '<stop offset="0.45" stop-color="#14151b"/><stop offset="1" stop-color="#08080a"/></radialGradient>'
         '<linearGradient id="f" x1="0" y1="560" x2="0" y2="760" gradientUnits="userSpaceOnUse"><stop offset="0" stop-color="#08080a" stop-opacity="0"/>'
         '<stop offset="1" stop-color="#08080a" stop-opacity="0.85"/></linearGradient></defs><rect width="1280" height="760" fill="url(#g)"/>']
    path = lambda pts, fill, op=1: o.append('<path d="M' + "L".join(f"{x:.1f} {y:.1f}" for x, y in pts) + f'Z" fill="{fill}"' + (f' fill-opacity="{op}"' if op != 1 else "") + "/>")
    cx, cy = 900, 330
    for i in range(48):  # the rays
        t, w = 2 * math.pi * i / 48, 0.018
        r = 430 if i % 2 else 330
        path([(cx + 150 * math.cos(t - w), cy + 150 * math.sin(t - w)), (cx + r * math.cos(t), cy + r * math.sin(t)),
              (cx + 150 * math.cos(t + w), cy + 150 * math.sin(t + w))], "#e8e8ea", 0.20)
    # tentacles of studs, curling in at their tips
    arms = [(1290, 700, 200, 1, "#1f7ae0", 30), (1130, 790, 262, -1, "#2fae5b", 28), (980, 790, 285, 1, "#8b45d6", 26),
            (760, 790, 262, -1, "#1f7ae0", 25), (1300, 160, 170, -1, "#8b45d6", 26), (1300, 20, 160, 1, "#2fae5b", 24),
            (600, 790, 280, 1, "#2fae5b", 22), (1080, -30, 110, -1, "#1f7ae0", 21)]
    for x, y, a, turn, c, r in arms:
        beads, a = [], math.radians(a)
        for k in range(64):
            beads.append((x, y, r))
            x, y = x + math.cos(a) * r * 0.75, y + math.sin(a) * r * 0.75
            a += turn * (0.015 + 0.0052 * k)
            r *= 0.962
        for x, y, r in beads:
            path(ellipse(x, y, r + 2.5, r + 2.5, n=20), "#050506")
        for x, y, r in beads:
            path(ellipse(x, y, r, r, n=20), shade(c, 0.62))
        for k, (x, y, r) in enumerate(beads):
            if k % 2 == 0 and r > 4:
                path(ellipse(x, y, r * 0.58, r * 0.58, n=16), shade(c, 0.40))
                path(ellipse(x - r * 0.05, y - r * 0.08, r * 0.46, r * 0.46, n=16), shade(c, 0.95))
    s = 142
    for pts, fill in emblem():
        path([(cx + s * px, cy + s * py) for px, py in pts], fill)
    # a course of bricks along the bottom
    colors = ["#d5101f", "#ffd500", "#1f7ae0", "#2fae5b", "#f07a1a"]
    x, last = -20, None
    while x < 1280:
        n, c = random.choice([2, 3, 4, 4]), random.choice([k for k in colors if k != last])
        last, base = c, shade(c, 0.8)
        for k in range(n):
            path(rounded(x + k * 34 + 7, 683, 20, 12, 2.5, 3), shade(c, 0.95))
        path(rounded(x, 692, n * 34 - 1.5, 70, 2.5, 3), base)
        path([(x + 2, 692), (x + n * 34 - 3.5, 692), (x + n * 34 - 3.5, 696), (x + 2, 696)], shade(c, 1.0))
        x += n * 34
    o.append('<rect y="560" width="1280" height="200" fill="url(#f)"/></svg>\n')
    with open(os.path.join(here, "background.svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(o))


def emblem_svg():
    """emblem.svg: the skull in its ring, for the header."""
    o = ['<svg xmlns="http://www.w3.org/2000/svg" width="200" height="200" viewBox="0 0 200 200">']
    for pts, fill in emblem()[2 * 3 * (8 + 7 + 6):]:
        o.append('<path d="M' + "L".join(f"{100 + 98 * x:.1f} {98 + 98 * y:.1f}" for x, y in pts) + f'Z" fill="{fill}"/>')
    with open(os.path.join(here, "emblem.svg"), "w", encoding="utf-8", newline="\n") as f:
        f.write("\n".join(o) + "</svg>\n")


def icon():
    from PIL import Image, ImageDraw
    big = 2048
    im = Image.new("RGBA", (big, big))
    d = ImageDraw.Draw(im)
    u = big / 24
    d.rounded_rectangle((u * 0.4, u * 0.4, big - u * 0.4, big - u * 0.4), u * 4, fill="#ffd500")
    d.rounded_rectangle((u * 1.3, u * 1.3, big - u * 1.3, big - u * 1.3), u * 3.2, fill="#101014")
    for i in range(40):
        t = 2 * math.pi * i / 40
        r = u * (10.2 if i % 2 else 8.6)
        d.polygon([(big / 2 + u * 3 * math.cos(t - 0.03), big / 2 + u * 3 * math.sin(t - 0.03)), (big / 2 + r * math.cos(t), big / 2 + r * math.sin(t)),
                   (big / 2 + u * 3 * math.cos(t + 0.03), big / 2 + u * 3 * math.sin(t + 0.03))], fill="#3a3b45")
    # The wings folded in, the skull larger than in the emblem: it has to read at 16 pixels.
    shapes, wings = emblem(), 2 * 3 * (8 + 7 + 6)
    for k, (pts, fill) in enumerate(shapes):
        s, sx = (u * 5.6, 0.70) if k < wings else (u * 7.4, 1.0)
        d.polygon([(big / 2 + s * sx * x, big / 2 + s * y + (u * 0.6 if k < wings else 0)) for x, y in pts], fill=fill)
    mask = Image.new("L", (big, big))
    ImageDraw.Draw(mask).rounded_rectangle((u * 0.4, u * 0.4, big - u * 0.4, big - u * 0.4), u * 4, fill=255)
    im.putalpha(mask)
    sizes = [16, 20, 24, 32, 40, 48, 64, 128, 256]
    frames = [im.resize((s, s), Image.LANCZOS) for s in sizes]
    frames[-1].save(os.path.join(here, "..", "..", "res", "icon.ico"), sizes=[(s, s) for s in sizes], append_images=frames[:-1])
    return frames


def logo():
    """../../docs/images/logo.png: the emblem over the name, for the README."""
    from PIL import Image, ImageDraw, ImageFont
    w, h, k = 1400, 1010, 2
    im = Image.new("RGBA", (w * k, h * k))
    d = ImageDraw.Draw(im)
    s, cx, cy = 210 * k, w * k / 2, 440 * k
    for pts, fill in emblem():
        d.polygon([(cx + s * x, cy + s * y) for x, y in pts], fill=fill)
    font = ImageFont.truetype(os.path.join(here, "..", "..", "recomp_launcher", "fonts", "texgyreadventor-bold.otf"), 150 * k)
    word, rest = "BRICK", "BAND"
    a, b, pad, gap = d.textlength(word, font), d.textlength(rest, font), 36 * k, 34 * k
    x, y, height = (w * k - (a + 2 * pad + gap + b)) / 2, 790 * k, 180 * k
    step = (a + 2 * pad) / 5
    for i in range(5):
        d.rounded_rectangle((x + step * (i + 0.2), y - 24 * k, x + step * (i + 0.8), y + 10 * k), 8 * k, fill="#ffe24a", outline="#0b0b0d", width=4 * k)
    d.rounded_rectangle((x, y, x + a + 2 * pad, y + height), 10 * k, fill="#ffd500", outline="#0b0b0d", width=5 * k)
    d.rectangle((x + 6 * k, y + height - 20 * k, x + a + 2 * pad - 6 * k, y + height - 6 * k), fill="#b89a00")
    d.text((x + pad, y + height / 2 - 4 * k), word, font=font, fill="#151200", anchor="lm")
    d.text((x + a + 2 * pad + gap, y + height / 2 - 4 * k), rest, font=font, fill="#f7f7f3", anchor="lm", stroke_width=7 * k, stroke_fill="#0b0b0d")
    im = im.resize((w, h), Image.LANCZOS)
    os.makedirs(os.path.join(here, "..", "..", "docs", "images"), exist_ok=True)
    im.crop(im.getbbox()).save(os.path.join(here, "..", "..", "docs", "images", "logo.png"), optimize=True)


if __name__ == "__main__":
    background()
    emblem_svg()
    icon()
    logo()
