#!/usr/bin/env python3
"""Build small original OpenType fixtures for Arabic joining and fallback tests."""

import argparse
from io import BytesIO
from pathlib import Path

from fontTools.feaLib.builder import addOpenTypeFeaturesFromString
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen


DEST = Path(__file__).resolve().parents[2] / "Test/data/font"


def make_font(variant):
    # The alternate has both noon and alef but still lacks teh.
    primary = variant == "primary"
    alternate = variant == "alternate"
    cmap = {0x20: "space", 0x628: "beh", 0x644: "lam"}
    if primary or alternate:
        cmap[0x646] = "noon"
        if alternate:
            cmap[0x627] = "alef"
    else:
        cmap.update({0x62A: "teh", 0x627: "alef", 0x64E: "fatha"})
    dual = ["beh", "lam", "noon" if 0x646 in cmap else "teh"]
    glyphs = [".notdef", *cmap.values()]
    features = "languagesystem arab dflt;\n"
    for form in ("init", "medi", "fina"):
        letters = dual + (["alef"] if not primary and form == "fina" else [])
        features += "feature " + form + " {\n"
        for name in letters:
            glyphs.append(f"{name}.{form}")
            features += f"    sub {name} by {name}.{form};\n"
        features += "} " + form + ";\n"
    if not primary:
        glyphs += ["lam_alef", "lam_alef.fina"]
        features += """
            feature rlig {
                sub lam.init alef.fina by lam_alef;
                sub lam.medi alef.fina by lam_alef.fina;
            } rlig;
        """
    if alternate:
        # An artificial optional ligature to exercise two independent clusters
        # within one joining group and to distinguish liga from rlig.
        glyphs.append("noon_noon")
        features += """
            feature liga {
                sub noon.init noon.medi by noon_noon;
            } liga;
        """
    elif not primary:
        features += """
            feature kern {
                pos teh.medi lam_alef.fina -50;
            } kern;
            markClass fatha <anchor 0 0> @above;
            feature mark {
                pos base [beh beh.init beh.medi beh.fina teh teh.init teh.medi teh.fina]
                    <anchor 300 450> mark @above;
            } mark;
        """

    outlines, metrics = {}, {}
    for name in glyphs:
        pen = TTGlyphPen(None)
        width = {"primary": 500, "fallback": 600, "alternate": 700}[variant]
        if name == "fatha":
            width, left, right = 0, 0, 100
        else:
            left = 0 if name.endswith((".init", ".medi")) else 100
            right = width if name.endswith((".medi", ".fina")) else width - 100
        # Only connected sides reach the advance boundary.
        if name != "space":
            pen.moveTo((left, 0))
            pen.lineTo((left, 100))
            pen.lineTo((right, 100))
            pen.lineTo((right, 0))
            pen.closePath()
        outlines[name] = pen.glyph()
        metrics[name] = (width, left)

    font = FontBuilder(1000, isTTF=True)
    font.setupGlyphOrder(glyphs)
    font.setupCharacterMap(cmap)
    font.setupGlyf(outlines)
    font.setupHorizontalMetrics(metrics)
    font.setupHorizontalHeader(ascent=800, descent=-200)
    family = "Siv3D Joining " + variant.title()
    font.setupNameTable({"familyName": family, "styleName": "Regular", "psName": family.replace(" ", "")})
    font.setupOS2(sTypoAscender=800, sTypoDescender=-200, usWinAscent=800, usWinDescent=200)
    font.setupPost()
    font.setupMaxp()
    addOpenTypeFeaturesFromString(font.font, features)
    font.font["head"].created = font.font["head"].modified = 3800000000
    font.font.recalcTimestamp = False
    data = BytesIO()
    font.save(data)
    return data.getvalue()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true", help="verify all fixtures without writing")
    args = parser.parse_args()
    for variant in ("primary", "fallback", "alternate"):
        path = DEST / f"joining-{variant}.ttf"
        data = make_font(variant)
        if not path.exists() or path.read_bytes() != data:
            if args.check:
                parser.error(f"Regeneration needed: {path}")
            path.write_bytes(data)


if __name__ == "__main__":
    main()
