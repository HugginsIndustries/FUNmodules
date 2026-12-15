#!/usr/bin/env python3
"""Writes a line of text as an SVG of a font's glyph outlines, for a panel's art, such as a module's title or the maker's
wordmark. Rack draws a panel's SVGs with nanosvg, which draws no <text>, so text drawn from an SVG has to be outlines,
and the font itself needn't ship.

The text is set as the font sets it: each glyph's advance, with the font's kerning from its kern table. A font with GSUB
or GPOS tables, whose ligatures and kerning this doesn't apply, is refused rather than set wrongly.

The SVG's box is the text's ink across, and up and down a band every text in the font shares: from the lowest to the
highest point of the font's letters and digits, whatever letters the text holds. So two texts drawn at one height are at
one font size, their baselines level, and a text reaching outside the band, such as one with brackets, is refused. The
outlines are filled black, which the panel recolours by its theme.

Usage: outline_text.py FONT TEXT OUTPUT [--height-mm H], such as
    outline_text.py /usr/local/share/fonts/r/Righteous_Regular.ttf "Huggins Industries" res/wordmark.svg
Needs fontTools (pip install fonttools).
"""
import argparse
import string
import sys

from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.ttLib import TTFont

BAND_CHARACTERS = string.ascii_letters + string.digits


def number(value, places=2):
    """A number to `places` decimal places at most, without trailing zeros: two for a coordinate in font units."""
    text = "%.*f" % (places, value)
    return text.rstrip("0").rstrip(".") if "." in text else text


def main():
    parser = argparse.ArgumentParser(description="Writes a line of text as an SVG of a font's glyph outlines.")
    parser.add_argument("font", help="the font file, TrueType or OpenType, as installed")
    parser.add_argument("text", help="the text, on one line")
    parser.add_argument("output", help="the SVG to write")
    parser.add_argument("--height-mm", type=float, default=4.38,
                        help="the band's height in mm, the size the SVG gives itself; 4.38, the height of the art in "
                             "PolyQuanta's strips above and below its sections, by default")
    args = parser.parse_args()

    font = TTFont(args.font)
    if "GSUB" in font or "GPOS" in font:
        sys.exit("%s has GSUB or GPOS tables, whose ligatures and kerning this doesn't apply" % args.font)
    cmap = font.getBestCmap()
    glyphs = font.getGlyphSet()
    advances = font["hmtx"]
    kerning = {}
    if "kern" in font:
        for table in font["kern"].kernTables:
            if table.format == 0:
                kerning.update(table.kernTable)

    def bounds(name):
        pen = BoundsPen(glyphs)
        glyphs[name].draw(pen)
        return pen.bounds

    missing = sorted({c for c in args.text if ord(c) not in cmap})
    if missing:
        sys.exit("%s has no glyph for %s" % (args.font, " ".join(repr(c) for c in missing)))
    band = [bounds(cmap[ord(c)]) for c in BAND_CHARACTERS if ord(c) in cmap]
    bottom = min(b[1] for b in band if b)
    top = max(b[3] for b in band if b)

    # Each glyph's pen position, kerned against the glyph before it
    names = [cmap[ord(c)] for c in args.text]
    placed = []
    x = 0
    for i, name in enumerate(names):
        if i > 0:
            x += kerning.get((names[i - 1], name), 0)
        placed.append((name, x))
        x += advances[name][0]

    left = right = None
    for (name, x), character in zip(placed, args.text):
        b = bounds(name)
        if b is None:
            continue
        if b[1] < bottom or b[3] > top:
            sys.exit("%r reaches outside the band of the font's letters and digits, %d to %d units" % (character, bottom, top))
        left = x + b[0] if left is None else min(left, x + b[0])
        right = x + b[2] if right is None else max(right, x + b[2])
    if left is None:
        sys.exit("the text draws nothing")

    # Font units, y up from the baseline, into the box's, y down from the band's top
    pen = SVGPathPen(glyphs, ntos=number)
    for name, x in placed:
        glyphs[name].draw(TransformPen(pen, (1, 0, 0, -1, x - left, top)))
    width, height = right - left, top - bottom
    mm = args.height_mm / height
    family = font["name"].getDebugName(1) or "the font"
    style = font["name"].getDebugName(2) or ""
    with open(args.output, "w", encoding="utf-8") as out:
        out.write('<?xml version="1.0" encoding="UTF-8"?>\n')
        out.write("<!-- \"%s\" in %s %s, from its glyph outlines by helpers/outline_text.py -->\n" % (args.text, family, style))
        out.write('<svg xmlns="http://www.w3.org/2000/svg" width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
                  % (number(width * mm, 5), number(args.height_mm, 5), number(width), number(height)))
        out.write('<path fill="#000000" d="%s"/>\n</svg>\n' % pen.getCommands())


if __name__ == "__main__":
    main()
