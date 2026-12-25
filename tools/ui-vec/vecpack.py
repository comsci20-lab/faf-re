#!/usr/bin/env python3
# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
"""Compiles the interface's SVG pictures into the vector picture pack the engine draws on the GPU (scfa-vec.bin).

The format is src/moho/ui/UiVecFormat.h. Every outline becomes quadratic Bezier segments: lines as quadratics with the
middle as control point, cubics split until a quadratic stays within a tolerance, arcs turned into cubics first.
Transforms are applied here, so the game reads plain segments. Only the SVG the interface uses is understood: an
element, attribute or value outside it stops the build with the file and what was found; nothing is guessed.

    python tools/ui-vec/vecpack.py --out scfa-vec.bin pictures/*.svg      (a picture's name is its file's stem)
"""

import argparse
import math
import re
import struct
import sys
import xml.etree.ElementTree as ET
from pathlib import Path

MAGIC = 0x43455653
VERSION = 2  # 2: a paint carries up to 4 gradient stops with their offsets (8 with a PAINT_STOPS row after it)
MAX_STOPS = 8  # over 4: stops 4-7 go in a PAINT_STOPS record right after the gradient's
FILL_NONZERO, FILL_EVENODD, STROKE = 0, 1, 2
STROKE_BUTT, STROKE_SQUARE = 3, 4  # strokes whose open ends are cut flat, or squared half the width past the end
PAINT_SOLID, PAINT_LINEAR, PAINT_CURRENT, PAINT_STRIPES, PAINT_STOPS = 0, 1, 2, 3, 4
CLIP_NONZERO, CLIP_EVENODD = 5, 6  # a clip-path outline: the layers naming it (group >> 16) show only inside it
TOLERANCE = 1.0 / 64.0  # picture units: how far a quadratic may stray from the cubic it replaces

SVG_NS = '{http://www.w3.org/2000/svg}'
NAMED = {'black': 0x000000, 'white': 0xffffff, 'red': 0xff0000, 'green': 0x008000, 'blue': 0x0000ff,
         'yellow': 0xffff00, 'gray': 0x808080, 'grey': 0x808080, 'orange': 0xffa500}


class VecError(Exception):
    pass


def name_hash(name):
    h = 2166136261
    for b in name.encode('utf-8'):
        h ^= b
        h = (h * 16777619) & 0xffffffff
    return h


# ---------------------------------------------------------------- transforms (a, b, c, d, e, f as SVG's matrix)

IDENTITY = (1.0, 0.0, 0.0, 1.0, 0.0, 0.0)


def mul(m, n):
    a, b, c, d, e, f = m
    a2, b2, c2, d2, e2, f2 = n
    return (a * a2 + c * b2, b * a2 + d * b2, a * c2 + c * d2, b * c2 + d * d2, a * e2 + c * f2 + e, b * e2 + d * f2 + f)


def apply(m, p):
    a, b, c, d, e, f = m
    return (a * p[0] + c * p[1] + e, b * p[0] + d * p[1] + f)


def scale_of(m):
    return math.sqrt(abs(m[0] * m[3] - m[1] * m[2]))


def parse_transform(text, where):
    m = IDENTITY
    for name, args in re.findall(r'([a-zA-Z]+)\s*\(([^)]*)\)', text or ''):
        v = [float(x) for x in re.findall(r'[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?', args)]
        if name == 'translate':
            t = (1, 0, 0, 1, v[0], v[1] if len(v) > 1 else 0.0)
        elif name == 'scale':
            t = (v[0], 0, 0, v[1] if len(v) > 1 else v[0], 0, 0)
        elif name == 'rotate':
            r = math.radians(v[0])
            t = (math.cos(r), math.sin(r), -math.sin(r), math.cos(r), 0, 0)
            if len(v) == 3:
                t = mul(mul((1, 0, 0, 1, v[1], v[2]), t), (1, 0, 0, 1, -v[1], -v[2]))
        elif name == 'matrix' and len(v) == 6:
            t = tuple(v)
        else:
            raise VecError('%s: transform %s(%s) is not supported' % (where, name, args))
        m = mul(m, t)
    return m


# ---------------------------------------------------------------- colours and paints

def parse_color(text, where):
    text = text.strip()
    if text.startswith('#'):
        h = text[1:]
        if len(h) == 3:
            h = ''.join(ch * 2 for ch in h)
        if len(h) != 6:
            raise VecError('%s: colour %s' % (where, text))
        return 0xff000000 | int(h, 16)
    m = re.match(r'rgba?\(([^)]*)\)$', text)
    if m:
        parts = [p.strip() for p in m.group(1).split(',')]
        r, g, b = (int(round(float(p.rstrip('%')) * (2.55 if p.endswith('%') else 1))) for p in parts[:3])
        a = int(round(float(parts[3]) * 255)) if len(parts) > 3 else 255
        return (a << 24) | (r << 16) | (g << 8) | b
    if text in NAMED:
        return 0xff000000 | NAMED[text]
    raise VecError('%s: colour %s is not supported' % (where, text))


def with_alpha(argb, opacity):
    a = int(round(((argb >> 24) & 0xff) * max(0.0, min(1.0, opacity))))
    return (a << 24) | (argb & 0xffffff)


# ---------------------------------------------------------------- outlines: lists of subpaths, each a list of segments
# A segment is ('L', p0, p1), ('Q', p0, p1, p2) or ('C', p0, p1, p2, p3); points are (x, y) in the element's units.

NUM = re.compile(r'[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?')
TOKEN = re.compile(r'[MmLlHhVvCcSsQqTtAaZz]|[-+]?(?:\d+\.?\d*|\.\d+)(?:[eE][-+]?\d+)?')


def arc_to_cubics(p0, rx, ry, phi, large, sweep, p1):
    """SVG endpoint arc to cubic Beziers (the SVG spec's appendix: centre form, then quarter-turn pieces)."""
    if p0 == p1:
        return []
    if rx == 0 or ry == 0:
        return [('L', p0, p1)]
    rx, ry = abs(rx), abs(ry)
    cos_p, sin_p = math.cos(phi), math.sin(phi)
    dx, dy = (p0[0] - p1[0]) / 2.0, (p0[1] - p1[1]) / 2.0
    x1 = cos_p * dx + sin_p * dy
    y1 = -sin_p * dx + cos_p * dy
    lam = (x1 * x1) / (rx * rx) + (y1 * y1) / (ry * ry)
    if lam > 1:
        s = math.sqrt(lam)
        rx, ry = rx * s, ry * s
    num = rx * rx * ry * ry - rx * rx * y1 * y1 - ry * ry * x1 * x1
    den = rx * rx * y1 * y1 + ry * ry * x1 * x1
    co = math.sqrt(max(0.0, num / den)) if den else 0.0
    if large == sweep:
        co = -co
    cx1, cy1 = co * rx * y1 / ry, -co * ry * x1 / rx
    cx = cos_p * cx1 - sin_p * cy1 + (p0[0] + p1[0]) / 2.0
    cy = sin_p * cx1 + cos_p * cy1 + (p0[1] + p1[1]) / 2.0

    def angle(ux, uy, vx, vy):
        return math.atan2(ux * vy - uy * vx, ux * vx + uy * vy)

    t1 = angle(1, 0, (x1 - cx1) / rx, (y1 - cy1) / ry)
    dt = angle((x1 - cx1) / rx, (y1 - cy1) / ry, (-x1 - cx1) / rx, (-y1 - cy1) / ry)
    if not sweep and dt > 0:
        dt -= 2 * math.pi
    elif sweep and dt < 0:
        dt += 2 * math.pi
    pieces = max(1, int(math.ceil(abs(dt) / (math.pi / 2) - 1e-9)))
    step = dt / pieces
    k = 4.0 / 3.0 * math.tan(step / 4.0)
    out = []
    prev = p0
    for i in range(pieces):
        a0, a1 = t1 + step * i, t1 + step * (i + 1)

        # points and tangents of the ellipse at a0 and a1, in its own axes
        e0 = (rx * math.cos(a0), ry * math.sin(a0))
        e1 = (rx * math.cos(a1), ry * math.sin(a1))
        d0 = (-rx * math.sin(a0), ry * math.cos(a0))
        d1 = (-rx * math.sin(a1), ry * math.cos(a1))

        def to_world(x, y):
            return (cos_p * x - sin_p * y + cx, sin_p * x + cos_p * y + cy)

        c1 = to_world(e0[0] + k * d0[0], e0[1] + k * d0[1])
        c2 = to_world(e1[0] - k * d1[0], e1[1] - k * d1[1])
        end = p1 if i == pieces - 1 else to_world(*e1)
        out.append(('C', prev, c1, c2, end))
        prev = end
    return out


def parse_path(d, where):
    toks = TOKEN.findall(d or '')
    subpaths, cur = [], []
    i, cmd = 0, None
    pos = start = (0.0, 0.0)
    last_c = last_q = None

    def num():
        nonlocal i
        if i >= len(toks) or not NUM.fullmatch(toks[i]):
            raise VecError('%s: path data ends or breaks near token %d' % (where, i))
        i += 1
        return float(toks[i - 1])

    def flag():
        # an arc flag is one character, and the SVG grammar lets the next number follow it with no separator
        nonlocal i
        if i >= len(toks) or toks[i][:1] not in ('0', '1'):
            raise VecError('%s: arc flag expected near token %d' % (where, i))
        t = toks[i]
        if len(t) > 1 and t[1] != '.':
            toks[i] = t[1:]
        else:
            i += 1
            if t not in ('0', '1'):
                raise VecError('%s: arc flag %s' % (where, t))
        return t[0] == '1'

    while i < len(toks):
        if not NUM.fullmatch(toks[i]):
            cmd = toks[i]
            i += 1
        elif cmd is None:
            raise VecError('%s: path data starts with a number' % where)
        elif cmd in 'Mm':
            cmd = 'L' if cmd == 'M' else 'l'  # numbers after a move continue as lines
        rel = cmd.islower()
        c = cmd.upper()
        base = pos if rel else (0.0, 0.0)
        if c == 'Z':
            if cur:
                if pos != start:
                    cur.append(('L', pos, start))
                subpaths.append(cur)
                cur = []
            pos = start
            last_c = last_q = None
            continue
        if c == 'M':
            if cur:
                subpaths.append(cur)
                cur = []
            x, y = num(), num()
            pos = start = (base[0] + x, base[1] + y)
            last_c = last_q = None
            continue
        if c == 'L':
            p = (base[0] + num(), base[1] + num())
            cur.append(('L', pos, p))
            pos, last_c, last_q = p, None, None
        elif c == 'H':
            p = ((pos[0] if rel else 0.0) + num(), pos[1])
            cur.append(('L', pos, p))
            pos, last_c, last_q = p, None, None
        elif c == 'V':
            p = (pos[0], (pos[1] if rel else 0.0) + num())
            cur.append(('L', pos, p))
            pos, last_c, last_q = p, None, None
        elif c == 'C':
            c1 = (base[0] + num(), base[1] + num())
            c2 = (base[0] + num(), base[1] + num())
            p = (base[0] + num(), base[1] + num())
            cur.append(('C', pos, c1, c2, p))
            pos, last_c, last_q = p, c2, None
        elif c == 'S':
            c1 = (2 * pos[0] - last_c[0], 2 * pos[1] - last_c[1]) if last_c else pos
            c2 = (base[0] + num(), base[1] + num())
            p = (base[0] + num(), base[1] + num())
            cur.append(('C', pos, c1, c2, p))
            pos, last_c, last_q = p, c2, None
        elif c == 'Q':
            q = (base[0] + num(), base[1] + num())
            p = (base[0] + num(), base[1] + num())
            cur.append(('Q', pos, q, p))
            pos, last_c, last_q = p, None, q
        elif c == 'T':
            q = (2 * pos[0] - last_q[0], 2 * pos[1] - last_q[1]) if last_q else pos
            p = (base[0] + num(), base[1] + num())
            cur.append(('Q', pos, q, p))
            pos, last_c, last_q = p, None, q
        elif c == 'A':
            rx, ry, rot = num(), num(), num()
            large = flag()
            sweep = flag()
            p = (base[0] + num(), base[1] + num())
            cur.extend(arc_to_cubics(pos, rx, ry, math.radians(rot), large, sweep, p))
            pos, last_c, last_q = p, None, None
        else:
            raise VecError('%s: path command %s is not supported' % (where, cmd))
    if cur:
        subpaths.append(cur)
    return subpaths


def ellipse_path(cx, cy, rx, ry):
    return parse_path('M%r %rA%r %r 0 1 0 %r %rA%r %r 0 1 0 %r %rZ' % (
        cx + rx, cy, rx, ry, cx - rx, cy, rx, ry, cx + rx, cy), 'ellipse')


def rect_path(x, y, w, h, rx, ry):
    if rx <= 0 and ry <= 0:
        return parse_path('M%r %rH%rV%rH%rZ' % (x, y, x + w, y + h, x), 'rect')
    rx, ry = min(rx or ry, w / 2), min(ry or rx, h / 2)
    return parse_path('M%r %rH%rA%r %r 0 0 1 %r %rV%rA%r %r 0 0 1 %r %rH%rA%r %r 0 0 1 %r %rV%rA%r %r 0 0 1 %r %rZ' % (
        x + rx, y, x + w - rx, rx, ry, x + w, y + ry, y + h - ry, rx, ry, x + w - rx, y + h, x + rx, rx, ry, x,
        y + h - ry, y + ry, rx, ry, x + rx, y), 'rect')


def points_path(text, close):
    v = [float(x) for x in NUM.findall(text or '')]
    pts = list(zip(v[0::2], v[1::2]))
    if len(pts) < 2:
        return []
    d = 'M%r %r' % pts[0] + ''.join('L%r %r' % p for p in pts[1:]) + ('Z' if close else '')
    return parse_path(d, 'points')


# ---------------------------------------------------------------- curves to quadratics

def cubic_to_quads(p0, p1, p2, p3, tol, depth=0):
    """Splits a cubic until one quadratic (control point from the two tangents) stays within `tol` of it."""
    q = ((3 * (p1[0] + p2[0]) - p0[0] - p3[0]) / 4.0, (3 * (p1[1] + p2[1]) - p0[1] - p3[1]) / 4.0)
    # the error of that quadratic is bounded by sqrt(3)/36 * |p3 - 3p2 + 3p1 - p0|
    ex = p3[0] - 3 * p2[0] + 3 * p1[0] - p0[0]
    ey = p3[1] - 3 * p2[1] + 3 * p1[1] - p0[1]
    if depth >= 10 or math.sqrt(ex * ex + ey * ey) * math.sqrt(3) / 36.0 <= tol:
        return [(p0, q, p3)]

    def mid(a, b):
        return ((a[0] + b[0]) / 2.0, (a[1] + b[1]) / 2.0)

    a, b, c = mid(p0, p1), mid(p1, p2), mid(p2, p3)
    d, e = mid(a, b), mid(b, c)
    m = mid(d, e)
    return cubic_to_quads(p0, a, d, m, tol, depth + 1) + cubic_to_quads(m, e, c, p3, tol, depth + 1)


def to_quads(subpaths, m, tol):
    out = []
    for sp in subpaths:
        for s in sp:
            pts = [apply(m, p) for p in s[1:]]
            if s[0] == 'L':
                a, b = pts
                out.append((a, ((a[0] + b[0]) / 2.0, (a[1] + b[1]) / 2.0), b))
            elif s[0] == 'Q':
                out.append(tuple(pts))
            else:
                out.extend(cubic_to_quads(pts[0], pts[1], pts[2], pts[3], tol))
    return out


# ---------------------------------------------------------------- dashes

def split_quad(q, t):
    """The quadratic q cut at t: (before, after)."""
    (x0, y0), (x1, y1), (x2, y2) = q
    ax, ay = x0 + (x1 - x0) * t, y0 + (y1 - y0) * t
    bx, by = x1 + (x2 - x1) * t, y1 + (y2 - y1) * t
    mx, my = ax + (bx - ax) * t, ay + (by - ay) * t
    return ((x0, y0), (ax, ay), (mx, my)), ((mx, my), (bx, by), (x2, y2))


def quad_point(q, t):
    (x0, y0), (x1, y1), (x2, y2) = q
    u = 1.0 - t
    return (u * u * x0 + 2 * u * t * x1 + t * t * x2, u * u * y0 + 2 * u * t * y1 + t * t * y2)


def quad_lengths(q, steps=16):
    """Cumulative arc length at t = i / steps."""
    out, total, prev = [0.0], 0.0, q[0]
    for i in range(1, steps + 1):
        p = quad_point(q, i / steps)
        total += math.hypot(p[0] - prev[0], p[1] - prev[1])
        out.append(total)
        prev = p
    return out


def t_at(lengths, d):
    """The t at arc length d along a quadratic, from its cumulative lengths."""
    steps = len(lengths) - 1
    for i in range(1, steps + 1):
        if lengths[i] >= d:
            span = lengths[i] - lengths[i - 1]
            f = (d - lengths[i - 1]) / span if span > 0 else 0.0
            return (i - 1 + f) / steps
    return 1.0


def dash_quads(runs, pattern, offset):
    """Each run (a subpath's quadratics in order) cut into the dashes of `pattern` (lengths, on, off, ...), starting
    `offset` into it, as SVG does; returns the quadratics that are drawn."""
    if len(pattern) % 2:
        pattern = pattern * 2  # an odd list repeats to make it even (SVG)
    period = sum(pattern)
    if period <= 0 or any(v < 0 for v in pattern):
        return [q for run in runs for q in run]
    out = []
    for run in runs:
        pos = offset % period
        index = 0
        while pos >= pattern[index]:
            pos -= pattern[index]
            index = (index + 1) % len(pattern)
        left = pattern[index] - pos  # what is left of the current dash or gap
        for q in run:
            lengths = quad_lengths(q)
            total = lengths[-1]
            start = 0.0
            while start < total:
                end = min(total, start + left)
                if index % 2 == 0 and end > start:
                    t0, t1 = t_at(lengths, start), t_at(lengths, end)
                    piece = split_quad(q, t0)[1]
                    if t0 < 1.0:
                        piece = split_quad(piece, (t1 - t0) / (1.0 - t0))[0]
                    out.append(piece)
                left -= end - start
                start = end
                if left <= 1e-9:
                    index = (index + 1) % len(pattern)
                    left = pattern[index]
    return out


def close_to(a, b):
    return math.isclose(a[0], b[0], rel_tol=1e-9, abs_tol=1e-9) and math.isclose(a[1], b[1], rel_tol=1e-9, abs_tol=1e-9)


def with_end_markers(quads):
    """A flat- or square-ended stroke's quadratics with an end marker (all three points at the end) before and after each
    open run of joined segments; a run ending where it starts is closed and gets none."""
    out, start = [], 0
    for i in range(1, len(quads) + 1):
        if i < len(quads) and close_to(quads[i - 1][2], quads[i][0]):
            continue
        run = quads[start:i]
        if close_to(run[-1][2], run[0][0]):
            out += run
        else:
            a, b = run[0][0], run[-1][2]
            out += [(a, a, a)] + run + [(b, b, b)]
        start = i
    return out


# ---------------------------------------------------------------- the document

PAINTED = {'path', 'circle', 'ellipse', 'rect', 'line', 'polygon', 'polyline'}
IGNORED = {'title', 'desc', 'metadata', 'defs', 'linearGradient', 'stop', 'clipPath', 'pattern'}
STYLE_KEYS = {'fill', 'stroke', 'stroke-width', 'opacity', 'fill-opacity', 'stroke-opacity', 'fill-rule',
              'stroke-linecap', 'stroke-linejoin', 'color', 'stroke-dasharray', 'stroke-dashoffset', 'paint-order',
              'filter', 'clip-path', 'clip-rule'}
BLUR = re.compile(r'^blur\(\s*([-+]?(?:\d+\.?\d*|\.\d+))(?:px)?\s*\)$')


def local(tag):
    return tag[len(SVG_NS):] if tag.startswith(SVG_NS) else tag


def style_of(el, inherited, where):
    st = dict(inherited)
    st.pop('opacity', None)  # opacity is not inherited: it multiplies down instead
    st['opacity_mul'] = inherited.get('opacity_mul', 1.0) * float(inherited.get('opacity', 1.0))
    attrs = dict(el.attrib)
    for part in (attrs.pop('style', '') or '').split(';'):
        if ':' in part:
            k, v = part.split(':', 1)
            attrs[k.strip()] = v.strip()
    for k, v in attrs.items():
        if k in STYLE_KEYS:
            st[k] = v
    return st


def compile_svg(text, name, tol=TOLERANCE):
    """Returns (viewBox, layers, paints); a layer is (kind, paint index, half width, quads, bounds)."""
    root = ET.fromstring(text)
    if local(root.tag) != 'svg':
        raise VecError('%s: the root element is %s, not svg' % (name, local(root.tag)))
    vb = [float(x) for x in NUM.findall(root.get('viewBox', ''))]
    if len(vb) != 4:
        w, h = float(root.get('width', '0').rstrip('px') or 0), float(root.get('height', '0').rstrip('px') or 0)
        if not w or not h:
            raise VecError('%s: no viewBox and no width and height' % name)
        vb = [0.0, 0.0, w, h]
    gradients = {}
    for el in root.iter():
        if local(el.tag) == 'linearGradient':
            stops = [s for s in el if local(s.tag) == 'stop']
            if not 2 <= len(stops) <= MAX_STOPS:
                # refused only where something is painted with it
                gradients[el.get('id')] = '%s: gradient %s has %d stops, 2 to %d are supported' % (
                    name, el.get('id'), len(stops), MAX_STOPS)
                continue
            cols = []
            last = 0.0
            for s in stops:
                st = style_of(s, {}, name)
                col = parse_color(s.get('stop-color') or st.get('stop-color') or '#000', name)
                op = float(s.get('stop-opacity', st.get('stop-opacity', '1')))
                off = s.get('offset', '0')
                off = float(off.rstrip('%')) / (100.0 if off.endswith('%') else 1.0)
                last = max(last, min(1.0, max(0.0, off)))  # an offset below the one before takes that one (SVG)
                cols.append((last, with_alpha(col, op)))
            units = el.get('gradientUnits', 'objectBoundingBox')
            coords = [el.get(k, d) for k, d in (('x1', '0'), ('y1', '0'), ('x2', '1'), ('y2', '0'))]
            vals = [float(c.rstrip('%')) / (100.0 if c.endswith('%') else 1.0) for c in coords]
            gradients[el.get('id')] = (cols, vals, units)
    # a pattern is drawn only as horizontal stripes: one rect across its whole tile, repeated down the picture
    patterns, clips = {}, {}
    for el in root.iter():
        if local(el.tag) == 'pattern':
            pid = el.get('id')
            if el.get('patternUnits') != 'userSpaceOnUse' or el.get('patternTransform') or el.get('viewBox'):
                raise VecError('%s: pattern %s: only userSpaceOnUse tiles without a transform are supported' % (name, pid))
            tile_w, tile_h = float(el.get('width', '0')), float(el.get('height', '0'))
            kids = [c for c in el if local(c.tag) not in ('title', 'desc')]
            r = kids[0] if len(kids) == 1 and local(kids[0].tag) == 'rect' else None
            rst = style_of(r, {}, name) if r is not None else {}
            if r is None or tile_w <= 0 or tile_h <= 0 or r.get('transform') or rst.get('stroke', 'none') != 'none':
                raise VecError('%s: pattern %s: only one unstroked rect in a tile is supported' % (name, pid))
            rx, ry = float(r.get('x', '0')), float(r.get('y', '0'))
            rw, rh = float(r.get('width', '0')), float(r.get('height', '0'))
            if rx > 0 or rx + rw < tile_w:
                raise VecError('%s: pattern %s: its rect must cross the whole tile (stripes)' % (name, pid))
            top, bottom = max(ry, 0.0), min(ry + rh, tile_h)
            alpha = float(rst.get('opacity', 1.0)) * float(rst.get('fill-opacity', 1.0))
            colour = with_alpha(parse_color(rst.get('fill', '#000'), name), alpha)
            patterns[pid] = (tile_h, max(0.0, bottom - top), float(el.get('y', '0')) + top, colour)
        elif local(el.tag) == 'clipPath':
            clips[el.get('id')] = el

    layers, paints = [], []

    def paint_for(value, opacity, color, where, bounds, m):
        value = value.strip()
        if value.startswith('url('):
            gid = value[4:].strip(')# ')
            if gid in patterns:
                if m[1] != 0 or m[2] != 0 or m[3] <= 0:
                    raise VecError('%s: pattern %s under a rotation or flip is not supported' % (where, gid))
                period, height, start, colour = patterns[gid]
                paints.append((PAINT_STRIPES, colour, 0, opacity, [period * m[3], height * m[3], start * m[3] + m[5],
                                                                   0.0], []))
                return len(paints) - 1
            if gid not in gradients:
                raise VecError('%s: gradient %s not found' % (where, gid))
            if isinstance(gradients[gid], str):
                raise VecError(gradients[gid])
            cols, v, units = gradients[gid]
            if units == 'objectBoundingBox':
                x0, y0, x1, y1 = bounds
                v = [x0 + v[0] * (x1 - x0), y0 + v[1] * (y1 - y0), x0 + v[2] * (x1 - x0), y0 + v[3] * (y1 - y0)]
            paints.append((PAINT_LINEAR, cols[0][1], cols[-1][1], opacity, v, cols))
        elif value == 'currentColor':
            if color:
                paints.append((PAINT_SOLID, parse_color(color, where), 0, opacity, [0, 0, 0, 0], []))
            else:
                paints.append((PAINT_CURRENT, 0xff000000, 0, opacity, [0, 0, 0, 0], []))
        else:
            paints.append((PAINT_SOLID, parse_color(value, where), 0, opacity, [0, 0, 0, 0], []))
        return len(paints) - 1

    def bounds_of(quads, pad):
        xs = [p[0] for q in quads for p in q]
        ys = [p[1] for q in quads for p in q]
        return [min(xs) - pad, min(ys) - pad, max(xs) + pad, max(ys) + pad]

    groups = [0]  # opacity groups handed out so far
    clip_count = [0]

    def outline_of(el, tag, where):
        f = lambda k, d='0': float(el.get(k, d))
        if tag == 'path':
            return parse_path(el.get('d'), where)
        if tag == 'circle':
            return ellipse_path(f('cx'), f('cy'), f('r'), f('r'))
        if tag == 'ellipse':
            return ellipse_path(f('cx'), f('cy'), f('rx'), f('ry'))
        if tag == 'rect':
            return rect_path(f('x'), f('y'), f('width'), f('height'), f('rx'), f('ry'))
        if tag == 'line':
            return parse_path('M%r %rL%r %r' % (f('x1'), f('y1'), f('x2'), f('y2')), where)
        return points_path(el.get('points'), tag == 'polygon')

    def closed_quads(sub, m):
        quads = to_quads(sub, m, tol)  # after the transform: the tolerance is in picture units
        # an open subpath is filled as if closed: add the closing line in the outline's units
        for sp in sub:
            first, last = apply(m, sp[0][1]), apply(m, sp[-1][-1])
            if first != last:
                quads.append((last, ((first[0] + last[0]) / 2, (first[1] + last[1]) / 2), first))
        return quads

    def start_clip(ref, m, st, where):
        """A clip-path reference: its outline as a clip layer; True when it hides everything."""
        ref = ref.strip()
        cid = ref[4:].strip(')# ') if ref.startswith('url(') else None
        if cid not in clips:
            raise VecError('%s: clip path %s not found' % (where, ref))
        if 'clip' in st:
            raise VecError('%s: a clip path inside another is not supported' % where)
        cel = clips[cid]
        if cel.get('clipPathUnits', 'userSpaceOnUse') != 'userSpaceOnUse':
            raise VecError('%s: clip path %s: only userSpaceOnUse is supported' % (where, cid))
        kids = [c for c in cel if local(c.tag) not in ('title', 'desc')]
        if len(kids) != 1 or local(kids[0].tag) not in PAINTED:
            raise VecError('%s: clip path %s: only one shape is supported' % (where, cid))
        child = kids[0]
        cm = mul(mul(m, parse_transform(cel.get('transform'), where)), parse_transform(child.get('transform'), where))
        sub = outline_of(child, local(child.tag), where)
        if not sub:
            return True
        rule = style_of(child, {}, where).get('clip-rule') or cel.get('clip-rule') or 'nonzero'
        quads = closed_quads(sub, cm)
        clip_count[0] += 1
        if clip_count[0] > 0xffff:
            raise VecError('%s: too many clip paths' % where)
        bounds = bounds_of(quads, 0.0)
        group, group_opacity = st.get('group', (0, 1.0))
        paints.append((PAINT_SOLID, 0, 0, 1.0, [0, 0, 0, 0], []))
        layers.append((CLIP_EVENODD if rule.strip() == 'evenodd' else CLIP_NONZERO, len(paints) - 1, 0.0, quads, bounds,
                       0.0, group | (clip_count[0] << 16), group_opacity))
        st['clip'] = (clip_count[0], bounds)
        return False

    def walk(el, m, inherited):
        tag = local(el.tag)
        where = '%s <%s>' % (name, tag)
        if tag in IGNORED:
            return
        if tag not in PAINTED and tag not in ('svg', 'g'):
            raise VecError('%s: element %s is not supported' % (name, tag))
        st = style_of(el, inherited, where)
        m = mul(m, parse_transform(el.get('transform'), where))
        # filter: blur(s) softens everything under the element by a Gaussian of deviation s (user units); blurs
        # under blurs add up as variances
        filt = st.pop('filter', None)
        if filt is not None and filt.strip() != 'none':
            found = BLUR.match(filt.strip())
            if not found:
                raise VecError('%s: filter %s is not supported (only blur(n))' % (where, filt))
            own = float(found.group(1)) * scale_of(m)
            st['blur'] = math.sqrt(inherited.get('blur', 0.0) ** 2 + own * own)
        # clip-path: what the element draws shows only inside the clip's outline (not inherited: it is the group's)
        clip_ref = st.pop('clip-path', None)
        if clip_ref is not None and clip_ref.strip() != 'none':
            if start_clip(clip_ref, m, st, where):
                return
        if tag in ('svg', 'g'):
            # a group's opacity applies once to what it draws: its layers are put together first (one opacity group;
            # deeper ones multiply into their layers)
            own = float(st.get('opacity', 1.0))
            if own < 1.0 and 'group' not in st:
                groups[0] += 1
                st['group'] = (groups[0], own)
                st['opacity'] = 1.0
            for child in el:
                walk(child, m, st)
            return
        sub = outline_of(el, tag, where)
        if not sub:
            return
        opacity = st['opacity_mul'] * float(st.get('opacity', 1.0))
        color = st.get('color')
        quads = to_quads(sub, m, tol)  # after the transform: the tolerance is in picture units
        fill = st.get('fill', '#000')
        group, group_opacity = st.get('group', (0, 1.0))
        clip, clip_bounds = st.get('clip', (0, None))
        extras = (st.get('blur', 0.0), group | (clip << 16), group_opacity)

        def clipped(b):
            # a clipped layer can show only inside its clip: its bounds shrink to the clip's
            if clip_bounds is None:
                return b
            return [max(b[0], clip_bounds[0]), max(b[1], clip_bounds[1]), min(b[2], clip_bounds[2]),
                    min(b[3], clip_bounds[3])]

        # paint-order 'stroke ...' puts the stroke under the fill
        stroke_first = (st.get('paint-order') or 'normal').split()[0] == 'stroke'
        fill_at = len(layers)
        if fill != 'none':
            closed = closed_quads(sub, m)
            b = bounds_of(closed, 3.0 * st.get('blur', 0.0))
            kind = FILL_EVENODD if st.get('fill-rule') == 'evenodd' else FILL_NONZERO
            pi = paint_for(fill, opacity * float(st.get('fill-opacity', 1.0)), color, where, b, m)
            layers.append((kind, pi, 0.0, closed, clipped(b)) + extras)
        stroke = st.get('stroke', 'none')
        if stroke != 'none':
            half = float(str(st.get('stroke-width', '1')).rstrip('px')) * scale_of(m) / 2.0
            dashes = st.get('stroke-dasharray', 'none')
            if dashes not in ('none', ''):
                # lengths are in user units: scaled like the width, cut after the transform
                pattern = [float(v) * scale_of(m) for v in NUM.findall(dashes)]
                offset = float(NUM.findall(st.get('stroke-dashoffset', '0'))[0]) * scale_of(m)
                runs = [to_quads([sp], m, tol) for sp in sub]
                quads = dash_quads(runs, pattern, offset)
                if not quads:
                    return
            b = bounds_of(quads, half + 3.0 * st.get('blur', 0.0))
            pi = paint_for(stroke, opacity * float(st.get('stroke-opacity', 1.0)), color, where, b, m)
            # SVG's default end is flat (butt)
            cap = (st.get('stroke-linecap') or 'butt').strip()
            kind = STROKE if cap == 'round' else STROKE_SQUARE if cap == 'square' else STROKE_BUTT
            if kind != STROKE:
                quads = with_end_markers(quads)
            layer = (kind, pi, half, quads, clipped(b)) + extras
            if stroke_first and fill != 'none':
                layers.insert(fill_at, layer)
            else:
                layers.append(layer)

    walk(root, IDENTITY, {})
    return vb, layers, paints


def quantise(value, origin, size):
    q = int(round((value - (origin - size * 0.5)) / (size * 2.0) * 65535.0))
    if q < 0 or q > 65535:
        raise VecError('a point at %.3f lies more than half the viewBox outside it' % value)
    return q


def pack(pictures):
    """pictures: list of (name, (viewBox, layers, paints)) -> bytes of the pack."""
    pic_rows, layer_rows, paint_rows, seg_rows, names = [], [], [], [], bytearray()
    for name, (vb, layers, paints) in sorted(pictures, key=lambda p: p[0]):
        name_off = len(names)
        names += name.encode('utf-8') + b'\0'
        paint_at = []  # a picture's paint i is row paint_at[i]: a gradient of over 4 stops takes two rows
        for kind, c0, c1, op, v, stops in paints:
            paint_at.append(len(paint_rows))
            # colours 0-1 then 2-3 after the ends; offsets 0-255 a byte each, stop 0 lowest
            cols = [c for _, c in stops] or [c0, c1]
            offs = [int(round(o * 255)) for o, _ in stops] or [0, 255]
            records = 2 if len(cols) > 4 else 1
            while len(cols) < 4 * records:
                cols.append(cols[-1])
                offs.append(255)
            packed = offs[0] | (offs[1] << 8) | (offs[2] << 16) | (offs[3] << 24)
            paint_rows.append(struct.pack('<IIIf4fIIII', kind, cols[0], cols[1], op, *v, cols[2], cols[3],
                                          max(len(stops), 2), packed))
            if records == 2:
                more = offs[4] | (offs[5] << 8) | (offs[6] << 16) | (offs[7] << 24)
                paint_rows.append(struct.pack('<IIIf4fIIII', PAINT_STOPS, cols[4], cols[5], 1.0, 0, 0, 0, 0,
                                              cols[6], cols[7], 2, more))
        first_layer = len(layer_rows)
        for kind, paint, half, quads, bounds, blur, group, group_opacity in layers:
            first_seg = len(seg_rows)
            for q in quads:
                seg_rows.append(struct.pack('<6H', *(quantise(q[i // 2][i % 2], vb[i % 2], vb[2 + i % 2])
                                                      for i in range(6))))
            layer_rows.append(struct.pack('<IIIIffIf4f', first_seg, len(quads), kind, paint_at[paint], half,
                                          blur, group, group_opacity, *bounds))
        pic_rows.append(struct.pack('<II4fII', name_off, name_hash(name), *vb, first_layer, len(layers)))
    while len(names) % 4:
        names.append(0)
    header = struct.pack('<8I', MAGIC, VERSION, len(pic_rows), len(layer_rows), len(paint_rows), len(seg_rows),
                         len(names), 0)
    return header + b''.join(pic_rows) + b''.join(layer_rows) + b''.join(paint_rows) + b''.join(seg_rows) + bytes(names)


ICON_LINE = re.compile(r"^\s*(\w+)\s*=\s*'([^']*)',?\s*$")
ICON_STROKE = 2.0  # Lucide's: a draw scales it (Bitmap:SetPicture's stroke)


def lua_icons(text, where):
    """The launcher's icon table (`Icons = { name = '<svg body>', ... }`): (name, svg text) on Lucide's 24-unit grid,
    stroked in currentColor with round ends, as ScfaUi_Icon draws them."""
    start = text.find('Icons = {')
    if start < 0:
        raise VecError('%s: no Icons table' % where)
    end = text.find('\n}', start)
    icons = []
    for number, line in enumerate(text[start:end].splitlines()[1:], start=text.count('\n', 0, start) + 2):
        stripped = line.strip()
        if not stripped or stripped.startswith('--'):
            continue
        m = ICON_LINE.match(line)
        if not m:
            raise VecError('%s:%d: not an icon line: %s' % (where, number, stripped[:60]))
        svg = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="currentColor" '
               'stroke-width="%g" stroke-linecap="round" stroke-linejoin="round">%s</svg>' % (ICON_STROKE, m.group(2)))
        icons.append(('icon_' + m.group(1), svg))
    return icons


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__.splitlines()[0])
    ap.add_argument('--out', required=True)
    ap.add_argument('--lua-icons', action='append', default=[], help='a Lua icon table (launcher/icons.lua)')
    ap.add_argument('--svg-dir', action='append', default=[],
                    help='DIR=PREFIX: every .svg under DIR, named PREFIX + its path under DIR; one this format cannot '
                         'hold is left out (and named), its drawing stays a texture')
    ap.add_argument('svgs', nargs='*')
    a = ap.parse_args(argv)
    pictures = []
    left_out = []
    try:
        for p in a.lua_icons:
            for name, svg in lua_icons(Path(p).read_text(encoding='utf-8'), p):
                pictures.append((name, compile_svg(svg, '%s %s' % (p, name))))
        for spec in a.svg_dir:
            folder, _, prefix = spec.partition('=')
            root = Path(folder)
            for path in sorted(root.rglob('*.svg')):
                name = prefix + path.relative_to(root).as_posix()
                text = path.read_text(encoding='utf-8')
                # a picture is drawn stretched over its bitmap; one keeping its aspect stays a texture
                aspect = ET.fromstring(text).get('preserveAspectRatio', 'xMidYMid meet').split()[0]
                if aspect != 'none':
                    left_out.append('%s: preserveAspectRatio %s' % (name, aspect))
                    continue
                try:
                    pictures.append((name, compile_svg(text, name)))
                except VecError as e:
                    left_out.append(str(e))
        for p in a.svgs:
            path = Path(p)
            pictures.append((path.stem, compile_svg(path.read_text(encoding='utf-8'), str(path))))
        data = pack(pictures)
    except (VecError, ET.ParseError, ValueError) as e:
        print('vecpack: %s' % e, file=sys.stderr)
        return 1
    Path(a.out).write_bytes(data)
    segs = struct.unpack_from('<I', data, 20)[0]
    print('vecpack: %d pictures, %d segments, %d bytes -> %s' % (len(pictures), segs, len(data), a.out))
    for why in left_out:
        print('vecpack: left out (drawn as a texture): %s' % why)
    return 0


if __name__ == '__main__':
    sys.exit(main())
