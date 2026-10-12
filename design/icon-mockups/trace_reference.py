#!/usr/bin/env python3
"""Traces the reference line drawing guitar-shape.png into SVG paths, for the traced icon
mockups (19-...) that generate.py draws. Writes traced-guitar.json; generate.py only reads that
file, so this only needs running again if the reference or the tracing changes.

Needs potracer (a pure Python port of potrace), numpy and pillow:
    python3 -m venv venv && venv/bin/pip install potracer numpy pillow
    venv/bin/python trace_reference.py

The paths are in the reference's pixel coordinates, in four layers:
  silhouette     the whole guitar, filled (everything the outside can't reach)
  body           the silhouette below the neck and above the strap button, smoothed: the
                 body's shape, for the drawn icons (21-...)
  zones          the parts the "filled" icons colour solid dark: headstock, neck, fretboard,
                 soundhole
  lines          all of the drawing's lines
  lines_outside  the lines outside the zones (the zones are drawn without their strings and
                 frets, which are so dense in the drawing that they read as a light fretboard)
"""

import json

import numpy as np
import potrace
from PIL import Image, ImageFilter

UP = 4                     # traced at 4x the reference's size, for smoother curves
CENTRE_X = 136             # the guitar's centre line
NUT_Y = 86                 # where the headstock meets the neck
BODY_TOP_Y = 212
BODY_OUTER = (210, 406)    # the body's outer edge, top and bottom (the strap button is below it)
FRETBOARD_END_Y = 240      # the fretboard stops at the soundhole's rosette
HOLE = (136, 271, 20)      # soundhole centre and radius, inside the rosette's inner ring
NECK_HALF = 10             # half the fretboard's width, between the neck's outlines


def shift(a, dy, dx):
    out = np.zeros_like(a)
    h, w = a.shape
    out[max(dy, 0):h + min(dy, 0), max(dx, 0):w + min(dx, 0)] = a[max(-dy, 0):h + min(-dy, 0), max(-dx, 0):w + min(-dx, 0)]
    return out


def dilate(a):
    return a | shift(a, 1, 0) | shift(a, -1, 0) | shift(a, 0, 1) | shift(a, 0, -1)


def erode(a, n):
    for _ in range(n):
        a = a & shift(a, 1, 0) & shift(a, -1, 0) & shift(a, 0, 1) & shift(a, 0, -1)
    return a


def smooth(mask):
    """Evens out the small wobbles a hand-drawn edge has, so a line can be drawn along it."""
    blurred = Image.fromarray(mask.astype(np.uint8) * 255).filter(ImageFilter.GaussianBlur(3 * UP))
    return np.asarray(blurred) >= 128


def to_path(mask):
    """potrace's curves for a mask as SVG path data, in the reference's pixel coordinates."""
    f = lambda p: f"{p.x / UP:.2f} {p.y / UP:.2f}"
    d = []
    # potracer's Bitmap treats True as white (background), so the mask goes in inverted
    for curve in potrace.Bitmap(~mask).trace(turdsize=8, alphamax=1.0, opticurve=True, opttolerance=0.2):
        d.append(f"M{f(curve.start_point)}")
        for seg in curve.segments:
            d.append(f"L{f(seg.c)} L{f(seg.end_point)}" if seg.is_corner else f"C{f(seg.c1)} {f(seg.c2)} {f(seg.end_point)}")
        d.append("Z")
    return " ".join(d)


def main():
    image = Image.open("guitar-shape.png").convert("L")
    image = image.resize((image.width * UP, image.height * UP), Image.Resampling.LANCZOS)
    lines = np.asarray(image) < 128
    h, w = lines.shape

    # Flood the background from the border; the guitar is whatever the flood can't reach
    outside = np.zeros_like(lines)
    outside[0, :] = outside[-1, :] = outside[:, 0] = outside[:, -1] = True
    outside &= ~lines
    while True:
        grown = dilate(outside) & ~lines
        if (grown == outside).all():
            break
        outside = grown
    silhouette = ~outside

    # Dark zones: the silhouette shrunk past its outline above the body (headstock and neck,
    # which also drops the tuner knobs), the fretboard between the neck's outlines on the body,
    # and the soundhole
    ys, xs = np.mgrid[0:h, 0:w] / UP
    inner = erode(silhouette, 4 * UP)
    zones = (inner & (ys < BODY_TOP_Y)) \
        | ((abs(xs - CENTRE_X) <= NECK_HALF) & (ys >= NUT_Y) & (ys < FRETBOARD_END_Y)) \
        | ((xs - HOLE[0]) ** 2 + (ys - HOLE[1]) ** 2 <= HOLE[2] ** 2)
    zones &= silhouette

    layers = {
        "size": [w / UP, h / UP],
        "silhouette": to_path(silhouette),
        "body_outer": BODY_OUTER,
        "body": to_path(smooth(silhouette & (ys >= BODY_OUTER[0]) & (ys <= BODY_OUTER[1]))),
        "zones": to_path(zones),
        "lines": to_path(lines),
        "lines_outside": to_path(lines & ~zones),
    }
    with open("traced-guitar.json", "w") as f:
        json.dump(layers, f, indent=1)
    print("Wrote traced-guitar.json")


if __name__ == "__main__":
    main()
