//-----------------------------------------------
//
//	This file is part of the Siv3D Engine.
//
//	Copyright (c) 2008-2026 Ryo Suzuki
//	Copyright (c) 2016-2026 OpenSiv3D Project
//
//	Licensed under the MIT License.
//
//-----------------------------------------------

# include "Mesh3DTestHelper.hpp"

namespace
{
	void CheckMetrics(const MeshGlyph& glyph, const GlyphInfo& reference)
	{
		CHECK(glyph.glyphIndex == reference.glyphIndex);
		CHECK(glyph.bufferThickness == reference.bufferThickness);
		CHECK(glyph.left == reference.left);
		CHECK(glyph.top == reference.top);
		CHECK(glyph.width == reference.width);
		CHECK(glyph.height == reference.height);
		CHECK(glyph.ascender == reference.ascender);
		CHECK(glyph.descender == reference.descender);
		CHECK(glyph.advance == reference.advance);
	}

	void CheckExtrusion(const MeshGlyph& glyph, const PolygonGlyph& source, const double depth)
	{
		CheckMetrics(glyph, source);
		const Mesh3D& mesh = glyph.mesh;
		Mesh3DTest::CheckMeshGeometry(mesh);
		const Box box = mesh.computeBoundingBox();
		CHECK(box.center.x == Test::Approx(source.left + source.width * 0.5));
		CHECK(box.center.y == Test::Approx(source.top - source.height * 0.5));
		CHECK(box.center.z == 0.0);
		CHECK(box.size.x == Test::Approx(source.width));
		CHECK(box.size.y == Test::Approx(source.height));
		CHECK(box.size.z == Test::Approx(depth));

		for (const auto& v : mesh.vertices)
		{
			if (v.normal.z != 0.0f)
			{
				// Every component uses the same UV rectangle on each cap.
				const double u = ((v.pos.x - source.left) / source.width);
				const double t = ((source.top - v.pos.y) / source.height);
				CHECK(v.tex.x == Test::Approx(u));
				CHECK(v.tex.y == Test::Approx((v.normal.z < 0) ? t : (1.0 - t)));
			}
		}

		double front = 0.0, back = 0.0, sides = 0.0, volume = 0.0;
		for (const auto& triangle : mesh.indices)
		{
			const Vec3 a = mesh.vertices[triangle.i0].pos;
			const Vec3 b = mesh.vertices[triangle.i1].pos;
			const Vec3 c = mesh.vertices[triangle.i2].pos;
			const Vec3 cross = (b - a).cross(c - a);
			volume += (a.dot(cross) / 6.0);

			if (cross.z < 0.0)
			{
				CHECK(a.z == (-depth * 0.5));
				front -= (cross.z * 0.5);
			}
			else if (0.0 < cross.z)
			{
				CHECK(a.z == (depth * 0.5));
				back += (cross.z * 0.5);
			}
			else
			{
				// The normal must point into empty space, including on the inner walls.
				const Vec3 center = ((a + b + c) / 3.0);
				const Vec2 point = (Vec2{ center.x, -center.y } - source.getBase());
				const Vec2 outward = (Vec2{ cross.x, -cross.y }.normalized() * 0.01);
				CHECK(source.polygons.intersects(point - outward));
				CHECK_FALSE(source.polygons.intersects(point + outward));
				sides += (cross.length() * 0.5);
			}
		}
		CHECK(front == Test::Approx(source.polygons.area()));
		CHECK(back == Test::Approx(front));
		CHECK(sides == Test::Approx(source.polygons.perimeter() * depth));
		CHECK(volume == Test::Approx(front * depth));
	}

	bool HasSmoothSide(const Mesh3D& mesh)
	{
		for (const auto& triangle : mesh.indices)
		{
			const auto& n = mesh.vertices[triangle.i0].normal;
			if ((n != mesh.vertices[triangle.i1].normal) || (n != mesh.vertices[triangle.i2].normal))
			{
				return true;
			}
		}
		return false;
	}
}

TEST_CASE("MeshGlyph.caps_walls_and_baseline")
{
	const Font font{ 100, Typeface::Mplus_Regular };
	REQUIRE(font);
	for (const char32 ch : U"F田iB8"_sv)
	{
		CAPTURE(ch);
		const auto source = font.generatePolygonGlyph(ch);
		REQUIRE_FALSE(source.polygons.isEmpty());
		if (ch == U'i')
		{
			REQUIRE(source.polygons.size() == 2);
		}
		if ((ch == U'田') || (ch == U'B') || (ch == U'8'))
		{
			REQUIRE(source.polygons.front().inners().size() == ((ch == U'田') ? 4 : 2));
		}
		const auto glyph = font.generateMeshGlyph(ch, 7.5);
		CheckExtrusion(glyph, source, 7.5);
		if (ch == U'B')
		{
			CHECK(HasSmoothSide(glyph.mesh));
			const auto hard = source.toMeshGlyph(2.0, { .smoothingAngle = 0.0 });
			CHECK_FALSE(HasSmoothSide(hard.mesh));
			CheckExtrusion(hard, source, 2.0);
		}
		if (ch == U'F')
		{
			CHECK_FALSE(HasSmoothSide(glyph.mesh));
		}
	}
}

TEST_CASE("MeshGlyph.overloads_and_fallback")
{
	const Font primary{ 32, U"../../Test/data/font/strikes.ttf" };
	const Font fallback{ 80, Typeface::Mplus_Regular };
	REQUIRE(primary.addFallback(fallback));
	for (const auto direction : { ReadingDirection::LeftToRight, ReadingDirection::TopToBottom })
	{
		CAPTURE(direction);
		const auto single = primary.generateMeshGlyph(U"A", 6.0, direction);
		CheckExtrusion(single, primary.generatePolygonGlyph(U'A', direction), 6.0);
		const auto indexed = primary.generateMeshGlyphByGlyphIndex(single.glyphIndex, 6.0, direction);
		Mesh3DTest::CheckMeshDataEqual(indexed.mesh, single.mesh);
		CheckMetrics(indexed, single);

		const auto glyphs = primary.generateMeshGlyphs(U"Ai\n ", 6.0, { .direction = direction });
		REQUIRE(glyphs.size() == 4);
		Mesh3DTest::CheckMeshDataEqual(glyphs[0].mesh, single.mesh);
		CheckExtrusion(glyphs[1], fallback.generatePolygonGlyph(U'i', direction), 6.0);
		CHECK(glyphs[2].mesh.isEmpty());
		CHECK(glyphs[2].advance == 0);
		CHECK(glyphs[3].mesh.isEmpty());
		CHECK(glyphs[3].advance > 0);
		CheckMetrics(glyphs[3], primary.generatePolygonGlyph(U' ', direction));
	}
	CHECK(primary.generateMeshGlyphs(U"", 2.0).isEmpty());
}

TEST_CASE("MeshGlyph.empty_or_invalid")
{
	const Font font{ 64, Typeface::Mplus_Regular };
	REQUIRE(font);
	auto source = font.generatePolygonGlyph(U'i');
	REQUIRE_FALSE(source.polygons.isEmpty());
	for (const double depth : { 0.0, -1.0, Math::Inf })
	{
		const auto glyph = font.generateMeshGlyph(U'i', depth);
		CHECK(glyph.mesh.isEmpty());
		CheckMetrics(glyph, source);
	}
	CHECK(font.generateMeshGlyphByGlyphIndex(font.glyphCount(), 4.0).mesh.isEmpty());
	CHECK(source.toMeshGlyph(4.0, { .smoothingAngle = -1.0 }).mesh.isEmpty());

	// Never return just the components preceding a failed extrusion.
	source.polygons.push_back(Polygon{});
	const auto partial = source.toMeshGlyph(4.0);
	CHECK(partial.mesh.isEmpty());
	CheckMetrics(partial, source);
}
