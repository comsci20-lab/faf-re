# scfa-re: Supreme Commander: Forged Alliance engine reconstruction.
# Copyright (c) 2025-2026 Draiget and contributors. SPDX-License-Identifier: AGPL-3.0-or-later
"""Tests of the vector picture converter: geometry against known shapes, the pack's layout, refusals.

    python -m unittest discover -s tools/ui-vec
"""

import math
import struct
import unittest

import vecpack as vp


def quad_point(q, t):
    (x0, y0), (x1, y1), (x2, y2) = q
    u = 1 - t
    return (u * u * x0 + 2 * u * t * x1 + t * t * x2, u * u * y0 + 2 * u * t * y1 + t * t * y2)


def drawn(quads):
    """A stroke's quadratics without its end markers."""
    return [q for q in quads if not (q[0] == q[1] == q[2])]


def svg(body, vb='0 0 24 24'):
    return '<svg xmlns="http://www.w3.org/2000/svg" viewBox="%s">%s</svg>' % (vb, body)


class Geometry(unittest.TestCase):
    def test_a_circle_stays_on_its_radius(self):
        vb, layers, paints = vp.compile_svg(svg('<circle cx="12" cy="12" r="10" fill="#fff"/>'), 'c')
        self.assertEqual(len(layers), 1)
        kind, paint, half, quads, bounds = layers[0][:5]
        self.assertEqual(kind, vp.FILL_NONZERO)
        worst = 0.0
        for q in quads:
            for i in range(11):
                x, y = quad_point(q, i / 10)
                worst = max(worst, abs(math.hypot(x - 12, y - 12) - 10))
        self.assertLess(worst, 0.05)
        self.assertAlmostEqual(bounds[0], 2, delta=0.2)
        self.assertAlmostEqual(bounds[3], 22, delta=0.2)

    def test_relative_commands_and_lines_close_a_square(self):
        vb, layers, _ = vp.compile_svg(svg('<path d="m4 4h16v16h-16z" fill="red"/>'), 's')
        quads = layers[0][3]
        self.assertEqual(len(quads), 4)
        for q in quads:
            for p in q:
                self.assertTrue(abs(p[0] - 4) < 1e-9 or abs(p[0] - 20) < 1e-9 or abs(p[1] - 4) < 1e-9 or
                                abs(p[1] - 20) < 1e-9, p)

    def test_a_group_transform_moves_and_scales(self):
        _, layers, _ = vp.compile_svg(svg('<g transform="translate(10 2) scale(2)"><path d="M0 0L1 0" '
                                          'stroke="#fff" stroke-width="1" fill="none"/></g>'), 't')
        kind, _, half, quads, _ = layers[0][:5]
        self.assertEqual(kind, vp.STROKE_BUTT)
        quads = drawn(quads)
        self.assertAlmostEqual(half, 1.0)  # width 1 scaled by 2, halved
        self.assertEqual(quads[0][0], (10.0, 2.0))
        self.assertEqual(quads[0][2], (12.0, 2.0))

    def test_a_cubic_splits_until_its_quadratics_fit(self):
        _, layers, _ = vp.compile_svg(svg('<path d="M2 12C2 2 22 2 22 12" stroke="#fff" fill="none"/>'), 'cu')
        quads = layers[0][3]
        self.assertGreater(len(quads), 1)

        def cubic(t):
            u = 1 - t
            return (u ** 3 * 2 + 3 * u * u * t * 2 + 3 * u * t * t * 22 + t ** 3 * 22,
                    u ** 3 * 12 + 3 * u * u * t * 2 + 3 * u * t * t * 2 + t ** 3 * 12)

        samples = [cubic(i / 400) for i in range(401)]
        for q in quads:
            for i in range(9):
                p = quad_point(q, i / 8)
                d = min(math.hypot(p[0] - s[0], p[1] - s[1]) for s in samples)
                self.assertLess(d, vp.TOLERANCE + 0.05)

    def test_an_arc_ends_where_it_was_asked_to(self):
        _, layers, _ = vp.compile_svg(svg('<path d="M4 12a8 8 0 0 1 16 0" stroke="#fff" fill="none"/>'), 'a')
        quads = layers[0][3]
        self.assertAlmostEqual(quads[0][0][0], 4)
        self.assertAlmostEqual(quads[-1][2][0], 20)
        self.assertAlmostEqual(quads[-1][2][1], 12)
        for q in quads:  # the upper half of the circle of radius 8 round (12, 12)
            for i in range(5):
                x, y = quad_point(q, i / 4)
                self.assertAlmostEqual(math.hypot(x - 12, y - 12), 8, delta=0.05)
                self.assertLessEqual(y, 12 + 1e-6)


    def test_arc_flags_may_run_into_the_next_number(self):
        a = vp.compile_svg(svg('<path d="M20 19A2 2 0 0022 17" stroke="#fff" fill="none"/>'), 'f')[1][0][3]
        b = vp.compile_svg(svg('<path d="M20 19A2 2 0 0 0 22 17" stroke="#fff" fill="none"/>'), 'f')[1][0][3]
        self.assertEqual(a, b)
        self.assertAlmostEqual(a[-1][2][0], 22)


class Paints(unittest.TestCase):
    def test_current_color_and_opacity(self):
        _, layers, paints = vp.compile_svg(svg('<path d="M0 0H4V4Z" fill="currentColor" opacity="0.5"/>'), 'p')
        kind, c0, _, op, _, _ = paints[layers[0][1]]
        self.assertEqual(kind, vp.PAINT_CURRENT)
        self.assertAlmostEqual(op, 0.5)

    def test_a_linear_gradient_takes_the_shape_bounds(self):
        body = ('<defs><linearGradient id="g" x1="0" y1="0" x2="0" y2="1"><stop offset="0" stop-color="#ff0000"/>'
                '<stop offset="1" stop-color="#0000ff" stop-opacity="0.5"/></linearGradient></defs>'
                '<rect x="2" y="4" width="10" height="8" fill="url(#g)"/>')
        _, layers, paints = vp.compile_svg(svg(body), 'g')
        kind, c0, c1, _, v, stops = paints[layers[0][1]]
        self.assertEqual(kind, vp.PAINT_LINEAR)
        self.assertEqual(c0, 0xffff0000)
        self.assertEqual(c1 >> 24, 128)
        self.assertEqual(v, [2, 4, 2, 12])
        self.assertEqual([o for o, _ in stops], [0.0, 1.0])

    def test_four_stops_keep_their_offsets_in_order(self):
        body = ('<defs><linearGradient id="g" x1="0" y1="0" x2="1" y2="0"><stop offset="0" stop-color="#000"/>'
                '<stop offset="40%" stop-color="#fff"/><stop offset="0.3" stop-color="#f00"/>'
                '<stop offset="1" stop-color="#00f"/></linearGradient></defs>'
                '<rect x="0" y="0" width="10" height="8" fill="url(#g)"/>')
        _, layers, paints = vp.compile_svg(svg(body), 'g4')
        stops = paints[layers[0][1]][5]
        # an offset below the one before it takes that one
        self.assertEqual([round(o, 3) for o, _ in stops], [0.0, 0.4, 0.4, 1.0])
        self.assertEqual(stops[2][1], 0xffff0000)
        packed = vp.pack([('g4', vp.compile_svg(svg(body), 'g4'))])
        header = struct.unpack_from('<8I', packed)
        self.assertEqual(header[1], 2)


class StrokeStyles(unittest.TestCase):
    def length(self, quads):
        return sum(vp.quad_lengths(q)[-1] for q in quads)

    def test_a_dashed_line_draws_only_its_dashes(self):
        body = '<path d="M0 10H20" stroke="#fff" stroke-dasharray="4 2" fill="none"/>'
        _, layers, _ = vp.compile_svg(svg(body), 'dash')
        quads = drawn(layers[0][3])
        # 0-4, 6-10, 12-16, 18-20: 14 units drawn in 4 dashes
        self.assertEqual(len(quads), 4)
        self.assertAlmostEqual(self.length(quads), 14.0, places=3)
        self.assertAlmostEqual(quads[1][0][0], 6.0, places=3)

    def test_a_dash_offset_shifts_the_pattern(self):
        body = '<path d="M0 10H20" stroke="#fff" stroke-dasharray="4 2" stroke-dashoffset="1" fill="none"/>'
        _, layers, _ = vp.compile_svg(svg(body), 'dash1')
        quads = drawn(layers[0][3])
        # 0-3, 5-9, 11-15, 17-20
        self.assertAlmostEqual(quads[0][2][0], 3.0, places=3)
        self.assertAlmostEqual(quads[3][0][0], 17.0, places=3)
        self.assertAlmostEqual(self.length(quads), 14.0, places=3)

    def test_paint_order_stroke_puts_the_stroke_under_the_fill(self):
        body = '<rect x="2" y="2" width="10" height="10" fill="#f00" stroke="#00f" paint-order="stroke"/>'
        _, layers, _ = vp.compile_svg(svg(body), 'po')
        self.assertEqual([l[0] for l in layers], [vp.STROKE_BUTT, vp.FILL_NONZERO])
        _, layers, _ = vp.compile_svg(svg(body.replace(' paint-order="stroke"', '')), 'po2')
        self.assertEqual([l[0] for l in layers], [vp.FILL_NONZERO, vp.STROKE_BUTT])


    def test_line_ends_follow_stroke_linecap(self):
        kinds = {}
        for cap, want in (('', vp.STROKE_BUTT), ('butt', vp.STROKE_BUTT), ('round', vp.STROKE), ('square', vp.STROKE_SQUARE)):
            attr = ' stroke-linecap="%s"' % cap if cap else ''
            _, layers, _ = vp.compile_svg(svg('<path d="M2 10H20" stroke="#fff" fill="none"%s/>' % attr), 'cap')
            kinds[cap] = layers[0][0]
            self.assertEqual(layers[0][0], want, cap)

    def test_an_open_run_gets_end_markers_and_a_closed_one_none(self):
        _, layers, _ = vp.compile_svg(svg('<path d="M2 10H20V18" stroke="#fff" fill="none"/>'), 'open')
        quads = layers[0][3]
        self.assertEqual(len(quads), 4)
        self.assertEqual(quads[0], ((2.0, 10.0),) * 3)
        self.assertEqual(quads[-1], ((20.0, 18.0),) * 3)
        _, layers, _ = vp.compile_svg(svg('<rect x="2" y="2" width="10" height="10" fill="none" stroke="#fff"/>'), 'shut')
        self.assertEqual(len(layers[0][3]), 4)
        _, layers, _ = vp.compile_svg(svg('<path d="M2 10H20" stroke="#fff" stroke-linecap="round" fill="none"/>'), 'rnd')
        self.assertEqual(len(layers[0][3]), 1)

    def test_each_dash_is_an_open_run(self):
        body = '<path d="M0 10H20" stroke="#fff" stroke-dasharray="4 2" fill="none"/>'
        _, layers, _ = vp.compile_svg(svg(body), 'dashcap')
        self.assertEqual(len(layers[0][3]), 12)  # 4 dashes, a marker each side


class PatternsAndClips(unittest.TestCase):
    SCAN = ('<defs><pattern id="scan" width="4" height="3" patternUnits="userSpaceOnUse"><rect width="4" height="1" '
            'fill="#fff" opacity=".5"/></pattern></defs>')

    def test_a_full_width_rect_pattern_becomes_stripes(self):
        _, layers, paints = vp.compile_svg(svg(self.SCAN + '<rect width="20" height="20" fill="url(#scan)"/>'), 'scan')
        kind, colour, _, op, v, _ = paints[layers[0][1]]
        self.assertEqual(kind, vp.PAINT_STRIPES)
        self.assertEqual(colour, 0x80ffffff)
        self.assertEqual(v[:3], [3.0, 1.0, 0.0])  # period, stripe height, first stripe's top

    def test_stripes_follow_scale_and_translation(self):
        body = '<g transform="translate(0 5) scale(2)"><rect width="10" height="10" fill="url(#scan)"/></g>'
        _, layers, paints = vp.compile_svg(svg(self.SCAN + body), 'scan2')
        self.assertEqual(paints[layers[0][1]][4][:3], [6.0, 2.0, 5.0])

    def test_other_patterns_are_refused(self):
        bad = ('<defs><pattern id="d" width="4" height="4" patternUnits="userSpaceOnUse"><circle r="1"/></pattern></defs>'
               '<rect width="4" height="4" fill="url(#d)"/>')
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg(bad), 'dots')

    def test_an_unused_gradient_with_too_many_stops_is_left_alone(self):
        stops = ''.join('<stop offset="%g" stop-color="#fff"/>' % (i / 8.0) for i in range(9))
        defs = '<defs><linearGradient id="g8">%s</linearGradient></defs>' % stops
        _, layers, _ = vp.compile_svg(svg(defs + '<rect width="4" height="4" fill="#f00"/>'), 'g8unused')
        self.assertEqual(len(layers), 1)
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg(defs + '<rect width="4" height="4" fill="url(#g8)"/>'), 'g8used')

    def test_eight_stops_take_a_second_paint_row(self):
        stops = ''.join('<stop offset="%g" stop-color="#%02x0000"/>' % (i / 7.0, i * 32) for i in range(8))
        body = ('<defs><linearGradient id="g">%s</linearGradient></defs><rect width="24" height="24" fill="url(#g)"/>'
                '<rect width="2" height="2" fill="#0f0"/>' % stops)
        data = vp.pack([('p', vp.compile_svg(svg(body), 'eight'))])
        header = struct.unpack_from('<8I', data, 0)
        self.assertEqual(header[4], 3)  # gradient, its stops 4-7, the green fill
        layer_at = 32 + 32 * header[2]
        paint_at = layer_at + 48 * header[3]
        second_layer_paint = struct.unpack_from('<IIII', data, layer_at + 48)[3]
        self.assertEqual(second_layer_paint, 2)
        more = struct.unpack_from('<IIIf4fIIII', data, paint_at + 48)
        self.assertEqual(more[0], vp.PAINT_STOPS)
        self.assertEqual(more[9], 0xffe00000)  # stop 7's colour in the row's 4th colour
        self.assertEqual(more[11] >> 24, 255)

    def test_a_clip_path_adds_its_outline_and_marks_the_clipped_layers(self):
        body = ('<clipPath id="c"><path d="M2 2H12V12H2Z" clip-rule="evenodd"/></clipPath>'
                '<g clip-path="url(#c)"><rect width="20" height="20" fill="#f00" filter="blur(1)"/></g>'
                '<rect width="4" height="4" fill="#0f0"/>')
        _, layers, _ = vp.compile_svg(svg(body), 'clip')
        self.assertEqual([l[0] for l in layers], [vp.CLIP_EVENODD, vp.FILL_NONZERO, vp.FILL_NONZERO])
        self.assertEqual(layers[0][6] >> 16, 1)
        self.assertEqual(layers[1][6] >> 16, 1)
        self.assertEqual(layers[2][6] >> 16, 0)  # after the group: not clipped
        self.assertEqual(layers[1][4], [2.0, 2.0, 12.0, 12.0])  # the blurred rect's bounds cut to the clip's

    def test_a_clip_keeps_the_groups_opacity_group(self):
        body = ('<clipPath id="c"><rect width="10" height="10"/></clipPath>'
                '<g opacity=".5"><g clip-path="url(#c)"><rect width="20" height="20" fill="#f00"/></g></g>')
        _, layers, _ = vp.compile_svg(svg(body), 'clipgroup')
        self.assertEqual(layers[0][6] & 0xffff, layers[1][6] & 0xffff)
        self.assertEqual(layers[1][6] & 0xffff, 1)

    def test_nested_clips_are_refused(self):
        body = ('<clipPath id="a"><rect width="9" height="9"/></clipPath><clipPath id="b"><rect width="5" height="5"/>'
                '</clipPath><g clip-path="url(#a)"><g clip-path="url(#b)"><rect width="4" height="4"/></g></g>')
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg(body), 'nested')


class Effects(unittest.TestCase):
    def test_a_blurred_group_softens_its_layers_and_grows_their_bounds(self):
        body = ('<g style="filter:blur(2)" transform="scale(2)"><rect x="2" y="2" width="4" height="4" fill="#fff"/>'
                '</g><rect x="10" y="10" width="4" height="4" fill="#fff"/>')
        _, layers, _ = vp.compile_svg(svg(body), 'blur')
        self.assertAlmostEqual(layers[0][5], 4.0)  # 2 units, scaled by 2
        self.assertEqual(layers[1][5], 0.0)
        self.assertAlmostEqual(layers[0][4][0], 4.0 - 12.0)  # bounds grown by 3 deviations
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg('<g style="filter:drop-shadow(1px 1px)"><rect width="2" height="2"/></g>'), 'f')

    def test_a_translucent_group_is_one_opacity_group(self):
        body = ('<g opacity="0.5"><rect x="0" y="0" width="4" height="4" fill="#fff"/>'
                '<rect x="2" y="2" width="4" height="4" fill="#fff" opacity="0.5"/></g>'
                '<rect x="8" y="8" width="4" height="4" fill="#fff"/>')
        _, layers, paints = vp.compile_svg(svg(body), 'grp')
        self.assertEqual([l[6] for l in layers], [1, 1, 0])
        self.assertAlmostEqual(layers[0][7], 0.5)
        # the group's opacity is not multiplied into its layers; a layer's own still is
        self.assertAlmostEqual(paints[layers[0][1]][3], 1.0)
        self.assertAlmostEqual(paints[layers[1][1]][3], 0.5)


class SvgDir(unittest.TestCase):
    def test_a_folder_packs_stretched_pictures_and_leaves_out_the_rest(self):
        import io, contextlib, os, tempfile
        with tempfile.TemporaryDirectory() as d:
            os.makedirs(os.path.join(d, 'uef', 'game'))
            doc = ('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 10 10" preserveAspectRatio="%s">'
                   '<rect x="1" y="1" width="8" height="8" fill="#fff"/></svg>')
            for file, aspect in (('a.svg', 'none'), ('b.svg', 'xMidYMid meet')):
                with open(os.path.join(d, 'uef', 'game', file), 'w', encoding='utf-8') as f:
                    f.write(doc % aspect)
            out = os.path.join(d, 'pack.bin')
            log = io.StringIO()
            with contextlib.redirect_stdout(log):
                self.assertEqual(vp.main(['--out', out, '--svg-dir', d + '=svg/']), 0)
            with open(out, 'rb') as f:
                data = f.read()
            self.assertEqual(struct.unpack_from('<8I', data)[2], 1)
            self.assertIn(b'svg/uef/game/a.svg', data)
            self.assertIn('svg/uef/game/b.svg: preserveAspectRatio xMidYMid', log.getvalue())


class Refusals(unittest.TestCase):
    def test_unknown_elements_and_transforms_stop_the_build(self):
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg('<text x="0" y="0">a</text>'), 'x')
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg('<g transform="skewX(10)"><path d="M0 0L1 1" stroke="#fff"/></g>'), 'x')
        with self.assertRaises(vp.VecError):
            vp.compile_svg(svg('<path d="M0 0L1 1" fill="hotpink"/>'), 'x')


class Pack(unittest.TestCase):
    def test_header_tables_and_quantised_points(self):
        pic = vp.compile_svg(svg('<path d="M0 0H24V24H0Z" fill="#fff"/>'), 'sq')
        data = vp.pack([('sq', pic)])
        magic, version, pics, layers, paints, segs, names, _ = struct.unpack_from('<8I', data, 0)
        self.assertEqual((magic, version, pics, layers, paints, segs), (vp.MAGIC, 2, 1, 1, 1, 4))
        self.assertEqual(len(data), 32 + 32 + 48 + 48 + 12 * 4 + names)
        name_off, h, x, y, w, hh, first, count = struct.unpack_from('<II4fII', data, 32)
        self.assertEqual(h, vp.name_hash('sq'))
        self.assertEqual((x, y, w, hh, first, count), (0, 0, 24, 24, 0, 1))
        seg = struct.unpack_from('<6H', data, 32 + 32 + 48 + 48)
        # value 0 sits half a viewBox left of the box: (0 - (-12)) / 48 * 65535
        self.assertEqual(seg[0], round(12 / 48 * 65535))

    def test_a_point_far_outside_the_box_is_refused(self):
        pic = vp.compile_svg(svg('<path d="M0 0L100 0" stroke="#fff"/>'), 'far')
        with self.assertRaises(vp.VecError):
            vp.pack([('far', pic)])



class LuaIcons(unittest.TestCase):
    TABLE = """-- notice
Icons = {
    -- Lucide `minus`.
    minus = '<path d="M5 12h14" />',
    dot = '<circle cx="12" cy="12" r="1" />',
}
"""

    def test_each_icon_is_a_stroked_picture_on_the_24_grid(self):
        icons = vp.lua_icons(self.TABLE, 'icons.lua')
        self.assertEqual([n for n, _ in icons], ['icon_minus', 'icon_dot'])
        box, layers, paints = vp.compile_svg(icons[0][1], 'minus')
        self.assertEqual(list(box), [0.0, 0.0, 24.0, 24.0])
        self.assertEqual(len(layers), 1)
        kind, _, half, quads, _ = layers[0][:5]
        self.assertEqual(kind, vp.STROKE)
        self.assertAlmostEqual(half, vp.ICON_STROKE / 2.0)

    def test_a_line_it_cannot_read_is_refused_with_its_place(self):
        with self.assertRaises(vp.VecError) as e:
            vp.lua_icons('Icons = {\n    broken = "<path/>",\n}\n', 'icons.lua')
        self.assertIn('icons.lua:2', str(e.exception))

if __name__ == '__main__':
    unittest.main()
