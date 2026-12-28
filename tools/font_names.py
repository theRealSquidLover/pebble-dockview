# SPDX-FileCopyrightText: 2026 theRealSquidLover
# SPDX-License-Identifier: GPL-3.0-only

"""Prints the names of the bundled fonts as SVG paths, for FONT_NAMES in
src/js/pebble-js-app.js. Outlines are far smaller than embedding the fonts.

Run with: .venv/bin/python tools/font_names.py
"""

import os

import freetype

FONTS = os.path.join(os.path.dirname(__file__), '..', 'resources', 'fonts')
CAP_HEIGHT = 140  # In SVG units, with the baseline at y = 0.


def name_path(filename, name):
    face = freetype.Face(os.path.join(FONTS, filename))
    face.load_char('M', freetype.FT_LOAD_NO_SCALE)
    scale = CAP_HEIGHT / face.glyph.metrics.horiBearingY
    out = []
    x = 0

    def point(p):
        return '%d %d' % (round((x + p.x) * scale), round(-p.y * scale))

    def move(to, _):
        out.append('M' + point(to))

    def line(to, _):
        out.append('L' + point(to))

    def conic(control, to, _):
        out.append('Q' + point(control) + ' ' + point(to))

    def cubic(first, second, to, _):
        out.append('C' + ' '.join(map(point, (first, second, to))))

    for char in name:
        face.load_char(char, freetype.FT_LOAD_NO_SCALE)
        face.glyph.outline.decompose(None, move_to=move, line_to=line, conic_to=conic,
                                     cubic_to=cubic)
        x += face.glyph.advance.x
    return round(x * scale), ''.join(out)


for filename, name in (('Inconsolata-Bold.ttf', 'Mono'), ('NotoSerif-Bold.ttf', 'Serif')):
    width, path = name_path(filename, name)
    print('%s, %d wide:\n%s\n' % (name, width, path))
