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

# pragma once
# include <Siv3D/PointsAndVectors.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Array.hpp>
# include <Siv3D/Polygon.hpp>

SIV3D_DISABLE_MSVC_WARNINGS_PUSH(5311)
# include <boost/geometry/core/cs.hpp>
# include <boost/geometry/geometries/ring.hpp>
# include <boost/geometry/geometries/polygon.hpp>
# include <boost/geometry/geometries/multi_polygon.hpp>
# include <boost/geometry/geometries/register/point.hpp>
# include <boost/geometry/geometries/register/segment.hpp>
# include <boost/geometry/geometries/register/linestring.hpp>
# include <boost/geometry/geometries/register/multi_point.hpp>
SIV3D_DISABLE_MSVC_WARNINGS_POP()

namespace s3d
{
	using CwOpenPolygon			= boost::geometry::model::polygon<Vec2, false, false, Array, Array>;
	using CwOpenMultiPolygon	= boost::geometry::model::multi_polygon<CwOpenPolygon>;
	using CWOpenRing			= boost::geometry::model::ring<Vec2, false, false, Array>;

	namespace detail
	{
		// Boost.Geometry と Siv3D の輪郭は、外周が画面座標で時計回り、穴が反時計回り。
		[[nodiscard]]
		std::span<const Vec2> OpenRingView(std::span<const Vec2> ring) noexcept;

		[[nodiscard]]
		Array<Array<Vec2>> CopyPolygonHoles(const CwOpenPolygon& polygon);

		[[nodiscard]]
		Polygon ToPolygon(const CwOpenPolygon& polygon);

		// 演算結果の閉点を取り除き、検証に成功した場合だけ Polygon に変換する。
		[[nodiscard]]
		Polygon ValidateAndConvertPolygon(CwOpenPolygon& polygon);

		[[nodiscard]]
		CwOpenPolygon ToCwOpenPolygon(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes);

		[[nodiscard]]
		CwOpenPolygon ToCwOpenPolygon(const Polygon& polygon);

		[[nodiscard]]
		PolygonFailureType ValidatePolygon(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes);

		[[nodiscard]]
		PolygonFailureType ValidatePolygon(const CwOpenPolygon& polygon);

		// 修復と検証を行い、三角形化していない有効な輪郭を返す。
		[[nodiscard]]
		CwOpenMultiPolygon CorrectPolygonRings(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes = {});

		[[nodiscard]]
		size_t CalculateCircleQuality(double r) noexcept;
	}
}

BOOST_GEOMETRY_REGISTER_POINT_2D(s3d::Point, s3d::int32, boost::geometry::cs::cartesian, x, y)
BOOST_GEOMETRY_REGISTER_POINT_2D(s3d::Float2, float, boost::geometry::cs::cartesian, x, y)
BOOST_GEOMETRY_REGISTER_POINT_2D(s3d::Vec2, double, boost::geometry::cs::cartesian, x, y)
BOOST_GEOMETRY_REGISTER_SEGMENT(s3d::Line, s3d::Vec2, start, end)
BOOST_GEOMETRY_REGISTER_LINESTRING(s3d::LineString)
BOOST_GEOMETRY_REGISTER_MULTI_POINT(s3d::Array<s3d::Vec2>)
