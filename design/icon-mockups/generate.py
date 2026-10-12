#!/usr/bin/env python3
"""Generates the instrument and chord-diagram icon mockups as 1024x1024 SVGs.

The chord icons are drawn from real fingerings, and the instruments share one shape
definition, so variants stay consistent. Diagonal instruments always have the neck pointing
up and to the right. Run from this directory; render with the iconrender tool (see README).
"""

W = 1024


def svg(body, defs=""):
    return (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{W}" viewBox="0 0 {W} {W}">\n'
            f'  <defs>{defs}</defs>\n{body}\n</svg>\n')


# --- Backgrounds -------------------------------------------------------------------------

def solid(colour):
    return f'  <rect width="{W}" height="{W}" fill="{colour}"/>', ""


def vertical(top, bottom):
    defs = (f'<linearGradient id="bg" x1="0" y1="0" x2="0" y2="1">'
            f'<stop offset="0" stop-color="{top}"/><stop offset="1" stop-color="{bottom}"/></linearGradient>')
    return f'  <rect width="{W}" height="{W}" fill="url(#bg)"/>', defs


def fuzzy(base, blobs):
    """Soft colour splashes: circles with radial gradients fading to transparent, like the
    Pastel theme's song list. blobs is a list of (x, y, radius, colour)."""
    defs, body = [], [f'  <rect width="{W}" height="{W}" fill="{base}"/>']
    for i, (x, y, r, c) in enumerate(blobs):
        defs.append(f'<radialGradient id="b{i}" cx="{x}" cy="{y}" r="{r}" gradientUnits="userSpaceOnUse">'
                    f'<stop offset="0" stop-color="{c}" stop-opacity="0.95"/>'
                    f'<stop offset="0.55" stop-color="{c}" stop-opacity="0.55"/>'
                    f'<stop offset="1" stop-color="{c}" stop-opacity="0"/></radialGradient>')
        body.append(f'  <circle cx="{x}" cy="{y}" r="{r}" fill="url(#b{i})"/>')
    return "\n".join(body), "".join(defs)


PASTEL = [(150, 170, 520, "#fae3a0"), (930, 120, 420, "#f6c4bd"), (900, 900, 560, "#bcd5f2"), (90, 980, 380, "#f6c4bd")]
GREENS = [(160, 150, 560, "#3f6b4f"), (950, 900, 600, "#2d5440"), (950, 120, 380, "#5c7f52")]

# --- Instruments ---------------------------------------------------------------------------
# Drawn pointing straight up around the canvas centre, then rotated so the neck leans right.


def guitar(body, detail, strings=None, angle=35):
    s = [
        f'<ellipse cx="512" cy="700" rx="190" ry="175" fill="{body}"/>',
        f'<ellipse cx="512" cy="505" rx="145" ry="135" fill="{body}"/>',
        f'<rect x="455" y="560" width="114" height="80" fill="{body}"/>',
        f'<rect x="482" y="140" width="60" height="380" rx="8" fill="{body}"/>',
        f'<path d="M462 70 L562 70 L552 160 L472 160 Z" fill="{body}"/>',
        f'<circle cx="512" cy="600" r="62" fill="{detail}"/>',
        f'<rect x="452" y="745" width="120" height="22" rx="6" fill="{detail}"/>',
    ]
    if strings:
        s += [f'<rect x="{x}" y="150" width="4" height="605" fill="{strings}"/>' for x in (494, 503, 512, 521, 530)]
    return f'  <g transform="rotate({angle} 512 512) translate(0 30)">' + "".join(s) + '</g>'


def ukulele(body, neck, hole, strings=None, angle=30):
    s = [
        f'<ellipse cx="512" cy="690" rx="160" ry="150" fill="{body}"/>',
        f'<ellipse cx="512" cy="520" rx="126" ry="120" fill="{body}"/>',
        f'<rect x="455" y="560" width="114" height="80" fill="{body}"/>',
        f'<rect x="485" y="190" width="54" height="340" rx="8" fill="{neck}"/>',
        f'<path d="M466 110 L558 110 L549 200 L475 200 Z" fill="{neck}"/>',
        f'<circle cx="512" cy="605" r="54" fill="{hole}"/>',
        f'<rect x="458" y="735" width="108" height="20" rx="6" fill="{neck}"/>',
    ]
    if strings:
        s += [f'<rect x="{x}" y="195" width="4" height="550" fill="{strings}"/>' for x in (496, 506, 516, 526)]
    return f'  <g transform="rotate({angle} 512 512) translate(0 20)">' + "".join(s) + '</g>'


# Orchestra model (OM/000) body: square shoulders, a high, gentle waist, and a broad lower
# bout with a fairly flat bottom. Drawn to that body type's proportions, with the body 0.8 times
# as wide as it is tall (top 372, bottom 888): upper bout widest at 0.13 of the height (0.71 of
# the lower bout's width), waist at 0.31 (0.60), lower bout widest at 0.71.
OM_OUTLINE = ("M512 372 "
              "C600 370 659 384 659 439 "      # flat top into a squared shoulder
              "C659 482 636 500 636 532 "      # upper bout into the waist
              "C636 596 718 650 718 738 "      # waist into the lower bout
              "C718 846 628 888 512 888 "      # lower bout into a broad, fairly flat bottom
              "C396 888 306 846 306 738 "
              "C306 650 388 596 388 532 "
              "C388 500 365 482 365 439 "
              "C365 384 424 370 512 372 Z")


def acoustic(body, neck, hole, strings, angle=30, silhouette=False, outline=None, neck_end=570):
    """An acoustic guitar with a smooth body outline: one curved path, so the waist between the
    upper and lower bouts is a smooth curve rather than a point where two circles meet.
    outline replaces the default (rounder) body; neck_end is where the fretboard stops."""
    outline = outline or ("M512 372 "
               "C590 372 660 420 660 500 "      # upper bout, right
               "C660 556 617 572 617 604 "      # into the waist
               "C617 640 706 652 706 732 "      # lower bout, right
               "C706 826 620 888 512 888 "      # bottom
               "C404 888 318 826 318 732 "      # lower bout, left
               "C318 652 407 640 407 604 "
               "C407 572 364 556 364 500 "
               "C364 420 434 372 512 372 Z")
    if silhouette:
        # One colour, with the soundhole cut out (a second subpath, removed by the even-odd
        # rule) so it reads as a guitar rather than a blob. No strings.
        hole_path = "M570 612 A58 58 0 1 0 454 612 A58 58 0 1 0 570 612 Z"
        s = [
            f'<path d="{outline} {hole_path}" fill="{body}" fill-rule="evenodd"/>',
            f'<rect x="488" y="150" width="48" height="396" rx="6" fill="{body}"/>',
            f'<path d="M466 66 L558 66 L548 160 L476 160 Z" fill="{body}"/>',
        ]
        return f'  <g transform="rotate({angle} 512 512) translate(0 -8)">' + "".join(s) + '</g>'
    s = [
        f'<path d="{outline}" fill="{body}"/>',
        f'<rect x="488" y="150" width="48" height="{neck_end - 150}" rx="6" fill="{neck}"/>',
        f'<path d="M466 66 L558 66 L548 160 L476 160 Z" fill="{neck}"/>',
        f'<circle cx="512" cy="612" r="58" fill="{hole}"/>',
        f'<rect x="450" y="772" width="124" height="22" rx="6" fill="{neck}"/>',
    ]
    # six thin strings, from the nut to the bridge
    s += [f'<rect x="{491 + i * 8.4:.1f}" y="156" width="2.4" height="628" fill="{strings}"/>' for i in range(6)]
    return f'  <g transform="rotate({angle} 512 512) translate(0 -8)">' + "".join(s) + '</g>'


def scaled_path(path, cx, top, scale, dy):
    """Scales an outline path drawn around (cx, top) by scale, then moves it down by dy."""
    import re as _re
    nums = _re.findall(r"-?\d+(?:\.\d+)?", path)
    out, i = path, 0
    pieces = _re.split(r"(-?\d+(?:\.\d+)?)", path)
    res = []
    coord = 0
    for piece in pieces:
        if _re.fullmatch(r"-?\d+(?:\.\d+)?", piece):
            v = float(piece)
            v = cx + (v - cx) * scale if coord % 2 == 0 else top + (v - top) * scale + dy
            res.append(f"{v:.1f}")
            coord += 1
        else:
            res.append(piece)
    return "".join(res)


def traced_body(top, height):
    """The body outline traced from guitar-shape.png (see trace_reference.py), placed so its
    outer edge runs from top to top + height, centred on x 512."""
    import json, re
    with open("traced-guitar.json") as f:
        t = json.load(f)
    ref_top, ref_bottom = t["body_outer"]
    scale = height / (ref_bottom - ref_top)
    values = iter(re.findall(r"-?\d+(?:\.\d+)?", t["body"]))
    # potrace's paths only use absolute M, L and C, so the numbers are x, y pairs
    place = lambda m: f"{512 + (float(m.group(1)) - 136) * scale:.1f} {top + (float(m.group(2)) - ref_top) * scale:.1f}"
    return re.sub(r"(-?\d+(?:\.\d+)?) (-?\d+(?:\.\d+)?)", place, t["body"])


def guitar_proportioned(body, neck, hole, strings, angle=30, silhouette=False, head="slim", pegs=False,
                        body_shape="om", body_outline=None, outline_width=9):
    """A guitar drawn to the proportions of a real acoustic (measured from the reference line
    drawing guitar-shape.png), with the orchestra model body outline:
      - the whole guitar is 2.0 body heights long; the neck, nut to body, is 0.66 of one
      - the soundhole is centred 0.30 of the body height below its top, level with the waist,
        and the fretboard runs onto the body up to it
      - the bridge is 0.67 of the way down the body and 0.44 of the body's width
    Upright, centred on the canvas, before the rotation. head is "slim" (#16's headstock) or
    "reference" (shaped like guitar-shape.png's); pegs adds tuners to the "reference" head.
    body_shape is "om" (the orchestra model outline) or "traced" (guitar-shape.png's body, as
    in 20); body_outline, if given, is the colour of a line around the body only, outline_width
    wide."""
    height = 430                                  # body height
    width = 0.8 * height                          # body width (the OM outline's proportion)
    top = 512                                     # body top; headstock top is 512 - 430 = 82
    if body_shape == "traced":
        outline = traced_body(top, height)
    else:
        outline = scaled_path(OM_OUTLINE, 512, 372, height / 516, top - 372)
    hole_y, hole_r = top + 0.30 * height, 0.14 * width
    nut_y, head_top = top - 0.66 * height, top - height
    bridge_y, bridge_w = top + 0.67 * height, 0.44 * width
    neck_w, neck_w_end = 0.15 * width, 0.17 * width
    # The headstock barely widens from the nut, and its top is rounded, like the reference's
    head_w = 0.19 * width
    headstock = (f"M{512 - neck_w / 2:.1f} {nut_y:.1f} "
                 f"L{512 - head_w / 2:.1f} {head_top + 20:.1f} "
                 f"Q{512 - head_w / 2:.1f} {head_top:.1f} 512 {head_top:.1f} "
                 f"Q{512 + head_w / 2:.1f} {head_top:.1f} {512 + head_w / 2:.1f} {head_top + 20:.1f} "
                 f"L{512 + neck_w / 2:.1f} {nut_y:.1f} Z")
    tuners = []
    if head == "reference":
        # Like guitar-shape.png's: a short flare from the nut into straight, parallel sides, 0.2 of
        # the body height wide, with a rounded top
        hw = 0.098 * height                       # half the headstock's width
        shoulder_y = top - 0.70 * height
        r = 0.06 * height                         # top corner radius
        headstock = (f"M{512 - neck_w / 2:.1f} {nut_y:.1f} "
                     f"C{512 - neck_w / 2:.1f} {shoulder_y + 6:.1f} {512 - hw:.1f} {shoulder_y + 8:.1f} {512 - hw:.1f} {shoulder_y:.1f} "
                     f"L{512 - hw:.1f} {head_top + r:.1f} "
                     f"C{512 - hw:.1f} {head_top + r * 0.3:.1f} {512 - hw * 0.55:.1f} {head_top:.1f} 512 {head_top:.1f} "
                     f"C{512 + hw * 0.55:.1f} {head_top:.1f} {512 + hw:.1f} {head_top + r * 0.3:.1f} {512 + hw:.1f} {head_top + r:.1f} "
                     f"L{512 + hw:.1f} {shoulder_y:.1f} "
                     f"C{512 + hw:.1f} {shoulder_y + 8:.1f} {512 + neck_w / 2:.1f} {shoulder_y + 6:.1f} {512 + neck_w / 2:.1f} {nut_y:.1f} Z")
        if pegs:
            # three tuners a side: a knob on a short shaft, and a string post on the face
            for frac in (0.907, 0.814, 0.722):
                y = top - frac * height
                for side in (-1, 1):
                    knob_x = 512 + side * (hw + 0.035 * height)
                    tuners.append((knob_x, y, side))
    fretboard = (f"M{512 - neck_w / 2:.1f} {nut_y:.1f} L{512 + neck_w / 2:.1f} {nut_y:.1f} "
                 f"L{512 + neck_w_end / 2:.1f} {hole_y - hole_r:.1f} L{512 - neck_w_end / 2:.1f} {hole_y - hole_r:.1f} Z")
    hole_path = (f"M{512 + hole_r:.1f} {hole_y:.1f} A{hole_r:.1f} {hole_r:.1f} 0 1 0 {512 - hole_r:.1f} {hole_y:.1f} "
                 f"A{hole_r:.1f} {hole_r:.1f} 0 1 0 {512 + hole_r:.1f} {hole_y:.1f} Z")
    group = lambda parts: f'  <g transform="rotate({angle} 512 512)">' + "".join(parts) + '</g>'
    if silhouette:
        # One colour with the soundhole cut out (even-odd rule); no strings or bridge
        return group([f'<path d="{outline} {hole_path}" fill="{body}" fill-rule="evenodd"/>',
                      f'<path d="{headstock}" fill="{body}"/>',
                      f'<path d="{fretboard}" fill="{body}"/>']
                     + [f'<circle cx="{x:.1f}" cy="{y:.1f}" r="{0.024 * height:.1f}" fill="{body}"/>' for x, y, _ in tuners])
    stroke = f' stroke="{body_outline}" stroke-width="{outline_width}" stroke-linejoin="round"' if body_outline else ""
    parts = [
        f'<path d="{outline}" fill="{body}" fill-rule="evenodd"{stroke}/>',
        # rosette: a ring around the soundhole
        f'<circle cx="512" cy="{hole_y:.1f}" r="{hole_r + 14:.1f}" fill="none" stroke="{neck}" stroke-width="6"/>',
        f'<circle cx="512" cy="{hole_y:.1f}" r="{hole_r:.1f}" fill="{hole}"/>',
        f'<path d="{headstock}" fill="{neck}"/>',
        f'<path d="{fretboard}" fill="{neck}"/>',
        f'<rect x="{512 - bridge_w / 2:.1f}" y="{bridge_y - 12:.1f}" width="{bridge_w:.1f}" height="24" rx="8" fill="{neck}"/>',
    ]
    # six thin strings, fanning slightly from the nut to the bridge
    for i in range(6):
        x0 = 512 + (i - 2.5) * (neck_w - 14) / 5
        x1 = 512 + (i - 2.5) * (bridge_w * 0.36) / 5
        parts.append(f'<path d="M{x0:.1f} {nut_y + 2:.1f} L{x1:.1f} {bridge_y:.1f}" stroke="{strings}" stroke-width="2.4" stroke-linecap="round"/>')
    for knob_x, y, side in tuners:
        post_x = 512 + side * 0.044 * height
        parts.append(f'<rect x="{min(knob_x, 512 + side * hw) - 1:.1f}" y="{y - 3:.1f}" width="{abs(knob_x - (512 + side * hw)) + 2:.1f}" height="6" fill="{neck}"/>')
        parts.append(f'<circle cx="{knob_x:.1f}" cy="{y:.1f}" r="{0.024 * height:.1f}" fill="{neck}"/>')
        parts.append(f'<circle cx="{post_x:.1f}" cy="{y:.1f}" r="5" fill="{strings}"/>')
    return group(parts)


def traced(body, dark, angle=30, filled=False):
    """The reference drawing guitar-shape.png itself, traced (see trace_reference.py), scaled to
    the same length as guitar_proportioned's and rotated. The body is filled in; filled also
    makes the headstock, neck, fretboard and soundhole solid dark, as in 16."""
    import json
    with open("traced-guitar.json") as f:
        t = json.load(f)
    scale = 860 / (412 - 17)                      # the drawing spans y 17 to 412, centred on x 136
    place = f'rotate({angle} 512 512) translate(512 512) scale({scale:.4f}) translate(-136 -214.5)'
    path = lambda d, colour: f'<path d="{d}" fill="{colour}" fill-rule="evenodd"/>'
    parts = [path(t["silhouette"], body)]
    parts += [path(t["zones"], dark), path(t["lines_outside"], dark)] if filled else [path(t["lines"], dark)]
    return f'  <g transform="{place}">' + "".join(parts) + '</g>'


# --- Chord diagrams ------------------------------------------------------------------------

def chord(frets, line, dots, markers=None, fret_count=4, box=(262, 262, 762, 822)):
    """A chord diagram with no card behind it: strings, frets, a thick nut, and coloured finger
    dots. frets lists each string from low to high: -1 not played, 0 open, n fretted.
    markers, if given, is the colour for the open/muted symbols above the nut."""
    left, top, right, bottom = box
    n = len(frets)
    gap = (right - left) / (n - 1)
    fret_h = (bottom - top) / fret_count
    out = [f'<rect x="{left - 6}" y="{top - 28}" width="{right - left + 12}" height="34" rx="6" fill="{line}"/>']
    out += [f'<rect x="{left + i * gap - 7}" y="{top}" width="14" height="{bottom - top}" rx="7" fill="{line}"/>' for i in range(n)]
    out += [f'<rect x="{left - 6}" y="{top + (j + 1) * fret_h - 6}" width="{right - left + 12}" height="12" rx="6" fill="{line}"/>' for j in range(fret_count)]
    fretted = [(i, f) for i, f in enumerate(frets) if f > 0]
    for k, (i, f) in enumerate(fretted):
        out.append(f'<circle cx="{left + i * gap}" cy="{top + (f - 0.5) * fret_h}" r="{min(gap, fret_h) * 0.36}" fill="{dots[k % len(dots)]}"/>')
    if markers:
        for i, f in enumerate(frets):
            cx, cy = left + i * gap, top - 80
            if f == 0:
                out.append(f'<circle cx="{cx}" cy="{cy}" r="22" fill="none" stroke="{markers}" stroke-width="10"/>')
            elif f < 0:
                out.append(f'<path d="M{cx - 20} {cy - 20} L{cx + 20} {cy + 20} M{cx + 20} {cy - 20} L{cx - 20} {cy + 20}" stroke="{markers}" stroke-width="10" stroke-linecap="round"/>')
    return "  " + "".join(out)


C = [-1, 3, 2, 0, 1, 0]
G = [3, 2, 0, 0, 0, 3]
D = [-1, -1, 0, 2, 3, 2]
AM = [-1, 0, 2, 2, 1, 0]
EM = [0, 2, 2, 0, 0, 0]
UKE_C = [0, 0, 0, 3]

PRIMARY = ["#e07a6a", "#f0c24f", "#6f9fd8"]   # warm red, yellow, blue
PASTEL_DOTS = ["#e9968a", "#efc65c", "#7fa9dc"]
CREAM_LINE = "#2e2820"


def write(name, background, body):
    bg, defs = background
    with open(name + ".svg", "w") as f:
        f.write(svg(bg + "\n" + body, defs))


# 2 and 3, redrawn with the neck to the right and no note
write("2-guitar-forest", vertical("#25412f", "#13221a"), guitar("#e6eedf", "#1c3025"))
write("3-ukulele", fuzzy("#fffcf6", PASTEL), ukulele("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6"))

# Combinations of 2 and 3: fuzzy backgrounds with minimal or more realistic instruments
write("9-fuzzy-pastel-minimal-guitar", fuzzy("#fffcf6", PASTEL), guitar("#272632", "#fffcf6"))
write("10-fuzzy-pastel-ukulele-light-wood", fuzzy("#fffcf6", PASTEL), ukulele("#e3b07c", "#6b4a33", "#6b4a33", strings="#fffcf6"))
write("11-fuzzy-forest-minimal-guitar", fuzzy("#13221a", GREENS), guitar("#e9dfc4", "#1c3025"))
write("12-fuzzy-pastel-minimal-ukulele", fuzzy("#fffcf6", PASTEL), ukulele("#3d5a80", "#3d5a80", "#fffcf6"))
write("13-fuzzy-forest-guitar-strings", fuzzy("#13221a", GREENS), guitar("#d7a86e", "#3b2a1c", strings="#f6efe2"))

# 1 variants: chord diagrams with no card
write("1b-chord-C-cream", vertical("#f6efe2", "#ecdfc6"), chord(C, CREAM_LINE, PRIMARY))
write("1c-chord-C-cream-markers", vertical("#f6efe2", "#ecdfc6"), chord(C, CREAM_LINE, PRIMARY, markers=CREAM_LINE, box=(262, 312, 762, 842)))
write("1d-chord-C-forest", vertical("#25412f", "#13221a"), chord(C, "#e9dfc4", PASTEL_DOTS))
write("1e-chord-C-fuzzy-pastel", fuzzy("#fffcf6", PASTEL), chord(C, "#272632", ["#d9675a", "#e2a92c", "#4f86c6"]))
write("1f-chord-G-cream", vertical("#f6efe2", "#ecdfc6"), chord(G, CREAM_LINE, PRIMARY))
write("1g-chord-D-navy", solid("#2f4a6b"), chord(D, "#f6efe2", PASTEL_DOTS))
write("1h-chord-Am-forest", vertical("#25412f", "#13221a"), chord(AM, "#e9dfc4", PASTEL_DOTS))
write("1i-chord-Em-cream", vertical("#f6efe2", "#ecdfc6"), chord(EM, CREAM_LINE, PRIMARY))
write("1j-chord-ukulele-C-pastel", fuzzy("#fffcf6", PASTEL), chord(UKE_C, "#272632", ["#d9675a"], box=(322, 262, 702, 822)))

# 3 with an acoustic guitar body and six strings
write("14-acoustic-guitar-pastel", fuzzy("#fffcf6", PASTEL), acoustic("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6"))

# 14 with the orchestra model (OM) body; the fretboard ends at the soundhole
write("15-om-guitar-pastel", fuzzy("#fffcf6", PASTEL),
      acoustic("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", outline=OM_OUTLINE, neck_end=556))

# 15 with the neck length, soundhole and bridge placed to a real acoustic's proportions: the
# chosen app icon
write("16-proportioned-guitar-pastel", fuzzy("#fffcf6", PASTEL),
      guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6"))

# 16 with a headstock shaped like guitar-shape.png's, without and with tuning pegs, each at the
# current tilt and three flatter ones. Labelled by the neck's angle above horizontal.
for deg in (60, 55, 50, 45):
    write(f"17-reference-head-{deg}deg", fuzzy("#fffcf6", PASTEL),
          guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", angle=90 - deg, head="reference"))
    write(f"18-reference-head-pegs-{deg}deg", fuzzy("#fffcf6", PASTEL),
          guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", angle=90 - deg, head="reference", pegs=True))

# 18 with 20's body shape: plain, and with a dark brown or black line around the body
for deg in (60, 55, 50, 45):
    write(f"21-pegs-traced-body-{deg}deg", fuzzy("#fffcf6", PASTEL),
          guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", angle=90 - deg,
                              head="reference", pegs=True, body_shape="traced"))
    write(f"22-pegs-traced-body-outlined-{deg}deg", fuzzy("#fffcf6", PASTEL),
          guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", angle=90 - deg,
                              head="reference", pegs=True, body_shape="traced", body_outline="#2e1f17"))
    write(f"23-pegs-traced-body-black-outline-{deg}deg", fuzzy("#fffcf6", PASTEL),
          guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", angle=90 - deg,
                              head="reference", pegs=True, body_shape="traced", body_outline="#000000"))

# 22 with the outline in the neck's colour, at 50 degrees, in three thicknesses (9 is 22's).
# 24-outline-7-50deg is the chosen app icon; APP_ICON below must match it.
for width in (9, 7, 5):
    write(f"24-outline-{width}-50deg", fuzzy("#fffcf6", PASTEL),
          guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", angle=40, head="reference",
                              pegs=True, body_shape="traced", body_outline="#4a3428", outline_width=width))

# The reference drawing itself, traced, coloured like 16 and rotated: as line art on the body
# colour, and with the neck, headstock and soundhole filled dark
for deg in (60, 55, 50, 45):
    write(f"19-traced-lines-{deg}deg", fuzzy("#fffcf6", PASTEL), traced("#c97b5a", "#4a3428", angle=90 - deg))
    write(f"20-traced-filled-{deg}deg", fuzzy("#fffcf6", PASTEL),
          traced("#c97b5a", "#4a3428", angle=90 - deg, filled=True))

# Layers for the Android adaptive icon, drawn with the same settings as the chosen icon. The
# launcher crops the icon to its own shape (circle, squircle, ...) and only the centre 66 of 108
# units is guaranteed visible, so the guitar is scaled to fit that safe zone: its furthest points
# from the centre (the headstock tip, and the body's bottom edge with its outline, 434 away) land
# at 304, inside the safe zone's radius of 313. The monochrome layer is the silhouette Android 13+
# tints for themed icons.
import os
os.makedirs("app-icon", exist_ok=True)
SAFE = '<g transform="translate(512 512) scale(0.7) translate(-512 -512)">{}</g>'
APP_ICON = dict(angle=40, head="reference", pegs=True, body_shape="traced")
guitar_layer = guitar_proportioned("#c97b5a", "#4a3428", "#4a3428", strings="#fffcf6", body_outline="#4a3428",
                                   outline_width=7, **APP_ICON)
with open("app-icon/android-background.svg", "w") as f:
    bg, defs = fuzzy("#fffcf6", PASTEL)
    f.write(svg(bg, defs))
with open("app-icon/android-foreground.svg", "w") as f:
    f.write(svg(SAFE.format(guitar_layer)))
with open("app-icon/android-monochrome.svg", "w") as f:
    f.write(svg(SAFE.format(guitar_proportioned("#000000", None, None, None, silhouette=True, **APP_ICON))))
