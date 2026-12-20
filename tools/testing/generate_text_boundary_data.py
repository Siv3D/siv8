#!/usr/bin/env python3
"""Regenerate the Siv3D Unicode boundary table and both conformance inputs."""

import argparse
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
VERSION = "17.0.0"
UCD_URL = f"https://www.unicode.org/Public/{VERSION}/ucd/"
LIMIT = 0x110000

LICENSE = """UNICODE LICENSE V3

COPYRIGHT AND PERMISSION NOTICE

Copyright © 1991-2026 Unicode, Inc.

NOTICE TO USER: Carefully read the following legal agreement. BY
DOWNLOADING, INSTALLING, COPYING OR OTHERWISE USING DATA FILES, AND/OR
SOFTWARE, YOU UNEQUIVOCALLY ACCEPT, AND AGREE TO BE BOUND BY, ALL OF THE
TERMS AND CONDITIONS OF THIS AGREEMENT. IF YOU DO NOT AGREE, DO NOT
DOWNLOAD, INSTALL, COPY, DISTRIBUTE OR USE THE DATA FILES OR SOFTWARE.

Permission is hereby granted, free of charge, to any person obtaining a
copy of data files and any associated documentation (the "Data Files") or
software and any associated documentation (the "Software") to deal in the
Data Files or Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, and/or sell
copies of the Data Files or Software, and to permit persons to whom the
Data Files or Software are furnished to do so, provided that either (a)
this copyright and permission notice appear with all copies of the Data
Files or Software, or (b) this copyright and permission notice appear in
associated Documentation.

THE DATA FILES AND SOFTWARE ARE PROVIDED "AS IS", WITHOUT WARRANTY OF ANY
KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF
MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT OF
THIRD PARTY RIGHTS.

IN NO EVENT SHALL THE COPYRIGHT HOLDER OR HOLDERS INCLUDED IN THIS NOTICE
BE LIABLE FOR ANY CLAIM, OR ANY SPECIAL INDIRECT OR CONSEQUENTIAL DAMAGES,
OR ANY DAMAGES WHATSOEVER RESULTING FROM LOSS OF USE, DATA OR PROFITS,
WHETHER IN AN ACTION OF CONTRACT, NEGLIGENCE OR OTHER TORTIOUS ACTION,
ARISING OUT OF OR IN CONNECTION WITH THE USE OR PERFORMANCE OF THE DATA
FILES OR SOFTWARE.

Except as contained in this notice, the name of a copyright holder shall
not be used in advertising or otherwise to promote the sale, use or other
dealings in these Data Files or Software without prior written
authorization of the copyright holder."""

DECLARATIONS = """# pragma once
# include <cstdint>

namespace s3d::TextBoundaryData
{
	enum class LB : std::uint8_t
	{
		AI, AK, AL, AP, AS, B2, BA, BB, BK, CB, CJ, CL, CM, CP, CR, EB, EM,
		EX, GL, H2, H3, HH, HL, HY, ID, Inseparable, IS, JL, JT, JV, LF, NL,
		NS, NU, OP, PO, PR, QU, RI, SA, SG, SP, SY, VF, VI, WJ, XX, ZW, ZWJ,
	};

	enum class GCB : std::uint8_t
	{
		Other, CR, LF, Control, Extend, SpacingMark, Prepend, ZWJ, Regional_Indicator, L, V, T, LV, LVT,
	};

	enum class InCB : std::uint8_t
	{
		Other, Extend, Linker, Consonant,
	};

	enum class JoiningType : std::uint8_t
	{
		NonJoining, Right, Left, Dual, Causing, Transparent,
	};

	struct Properties
	{
		LB lb;
		GCB gcb;
		InCB incb;
		bool extendedPictographic;
		bool unassigned;
		bool eastAsian;
		bool initialQuote;
		bool finalQuote;
	};
"""


def notice(marker):
    lines = [
        f"Derived from the Unicode Character Database {VERSION}.",
        "© 2025 Unicode®, Inc. https://www.unicode.org/license.txt",
        "", *LICENSE.splitlines(),
    ]
    return "\n".join(f"{marker} {line}".rstrip() for line in lines)


def read_ucd(path):
    lines = path.read_text(encoding="utf-8").splitlines()
    tag = (f"# Version: {VERSION.rsplit('.', 1)[0]}" if path.name == "emoji-data.txt"
           else f"# {path.stem}-{VERSION}.txt")
    if tag not in lines[:12] or lines[-1] not in ("# EOF", "#EOF"):
        raise ValueError(f"{path} is incomplete or from a different Unicode release")
    return lines


def cases(path):
    lines = read_ucd(path)
    tests = [case for line in lines if (case := line.partition("#")[0].strip())]
    if f"# Lines: {len(tests)}" not in lines:
        raise ValueError(f"Unexpected test count in {path}")
    print(f"{path.name}: {len(tests)} cases")
    return (f"# {path.stem}-{VERSION}.txt, stripped of individual case comments.\n"
            f"# {UCD_URL}auxiliary/{path.name}\n{notice('#')}\n"
            + "\n".join(tests) + "\n")


def property_values(path, default, name=None):
    values = [default] * LIMIT
    for line in read_ucd(path):
        record = line.partition("#")[0].strip()
        if not record:
            continue
        span, key, *fields = (part.strip() for part in record.split(";"))
        if name is not None and key != name:
            continue
        value = key if name is None else (fields[0] if fields else True)
        start, _, end = span.partition("..")
        first = int(start, 16)
        stop = int(end or start, 16) + 1
        if not 0 <= first < stop <= LIMIT:
            raise ValueError(f"Invalid range in {path}: {span}")
        values[first:stop] = [value] * (stop - first)
    return values


def properties(ucd):
    lines = property_values(ucd / "LineBreak.txt", "XX")
    graphemes = property_values(ucd / "auxiliary/GraphemeBreakProperty.txt", "Other")
    conjuncts = property_values(ucd / "DerivedCoreProperties.txt", "None", "InCB")
    pictographs = property_values(ucd / "emoji/emoji-data.txt", False, "Extended_Pictographic")
    categories = property_values(ucd / "extracted/DerivedGeneralCategory.txt", "Cn")
    widths = property_values(ucd / "EastAsianWidth.txt", "N")
    joining = property_values(ucd / "extracted/DerivedJoiningType.txt", "U")

    # Resolve UAX #14 LB1 except CJ, which remains available for Japanese tailoring.
    # Avoid the Windows IN and X11 None macros in the C++ names.
    aliases = {"AI": "AL", "SG": "AL", "XX": "AL", "IN": "Inseparable"}
    for lb, gcb, incb, ep, gc, width, jt in zip(lines, graphemes, conjuncts, pictographs, categories, widths, joining):
        if lb == "SA":
            lb = "CM" if gc in ("Mn", "Mc") else "AL"
        yield (aliases.get(lb, lb), gcb, "Other" if incb == "None" else incb,
               ep, gc == "Cn", width in ("F", "W", "H"), gc == "Pi", gc == "Pf", gc.startswith("M"), jt)


def intern(items):
    """Keep each distinct item once, in order of its first code point."""
    indices = {}
    refs = [indices.setdefault(item, len(indices)) for item in items]
    return list(indices), refs


def rows(values, indent):
    return "\n".join(indent + ", ".join(map(str, values[i:i + 32])) + ","
                     for i in range(0, len(values), 32))


def header(ucd):
    entries, refs = intern(properties(ucd))
    # Put U+FFFD's record in every surrogate slot, keeping the runtime bounds check simple.
    refs[0xD800:0xE000] = [refs[0xFFFD]] * 0x800
    pages, indices = intern(bytes(refs[i:i + 256]) for i in range(0, LIMIT, 256))
    if len(pages) > 256:
        raise ValueError("Too many distinct pages for 8-bit page indices")
    print(f"{len(entries)} property combinations, {len(pages)} pages, "
          f"{len(pages) * 256 + len(indices)} index bytes")

    records = []
    # Keep the eight-byte records of the grapheme and line break loops intact.
    marks_cpp = rows([int(entry[-2]) for entry in entries], "\t\t\t")
    types = {"U": "NonJoining", "R": "Right", "L": "Left", "D": "Dual", "C": "Causing", "T": "Transparent"}
    joining_cpp = "\n".join("\t\t\tJoiningType::" + types[entry[-1]] + "," for entry in entries)
    for lb, gcb, incb, *flags, _, _ in entries:
        flags_cpp = ", ".join("true" if flag else "false" for flag in flags)
        records.append(f"\t\t\t{{ LB::{lb}, GCB::{gcb}, InCB::{incb}, {flags_cpp} }},")
    records_cpp = "\n".join(records)
    indices_cpp = rows(indices, "\t\t\t")
    pages_cpp = "\n".join("\t\t\t{\n" + rows(page, "\t\t\t\t") + "\n\t\t\t}," for page in pages)
    return f"""// Generated by python3 tools/testing/generate_text_boundary_data.py <extracted UCD directory>
// Source: {UCD_URL}UCD.zip
{notice('//')}

{DECLARATIONS}
	namespace detail
	{{
		inline constexpr Properties Records[] =
		{{
{records_cpp}
		}};

		inline constexpr bool Marks[] =
		{{
{marks_cpp}
		}};

		inline constexpr JoiningType Joining[] =
		{{
{joining_cpp}
		}};

		inline constexpr std::uint8_t PageIndex[] =
		{{
{indices_cpp}
		}};

		inline constexpr std::uint8_t Pages[][256] =
		{{
{pages_cpp}
		}};

		// Surrogate slots already contain the properties of U+FFFD.
		[[nodiscard]]
		constexpr std::uint8_t RecordIndex(char32_t ch) noexcept
		{{
			if (0x10FFFF < ch)
			{{
				ch = 0xFFFD;
			}}

			const auto page = PageIndex[ch >> 8];
			return Pages[page][ch & 0xFF];
		}}
	}}

	[[nodiscard]]
	constexpr Properties Lookup(const char32_t ch) noexcept
	{{
		return detail::Records[detail::RecordIndex(ch)];
	}}

	[[nodiscard]]
	constexpr JoiningType GetJoiningType(const char32_t ch) noexcept
	{{
		return detail::Joining[detail::RecordIndex(ch)];
	}}

	[[nodiscard]]
	constexpr bool IsMark(const char32_t ch) noexcept
	{{
		return detail::Marks[detail::RecordIndex(ch)];
	}}
}}
"""


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("ucd", type=Path, help=f"directory extracted from {UCD_URL}UCD.zip")
    parser.add_argument("--check", action="store_true", help="check the generated files without changing them")
    args = parser.parse_args()
    ucd = args.ucd
    try:
        outputs = {ROOT / "Siv3D/src/Siv3D/Unicode/TextBoundaryData.hpp": header(ucd)}
        for name in ("GraphemeBreakTest.txt", "LineBreakTest.txt"):
            outputs[ROOT / "Test/data/unicode" / name] = cases(ucd / "auxiliary" / name)
    except (OSError, ValueError) as error:
        parser.error(str(error))

    for path, text in outputs.items():
        data = text.encode("utf-8")
        if not path.exists() or path.read_bytes() != data:
            if args.check:
                parser.error(f"Regeneration needed: {path}")
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_bytes(data)


if __name__ == "__main__":
    main()
