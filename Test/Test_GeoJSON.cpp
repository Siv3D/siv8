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

# include "Siv3DTest.hpp"
# include <algorithm>
# include <array>
# include <limits>

TEST_CASE("GeoJSON.invalidAndEmpty")
{
	const GeoJSON invalid;
	CHECK_FALSE(invalid);
	CHECK(invalid.isInvalid());
	CHECK(invalid.type() == GeoJSONType::Invalid);
	CHECK(invalid.features().empty());
	CHECK(invalid.bbox().empty());
	CHECK(invalid.geometry() == nullptr);
	CHECK_FALSE(GeoJSON::Parse("{"));
	CHECK_FALSE(GeoJSON::FromJSON(JSON::Invalid()));
	CHECK_FALSE(GeoJSON::Parse(R"({"type":"FeatureCollection","features":[{"type":"Point","coordinates":[1,2]}]})"));
	CHECK_FALSE(GeoJSON::Parse(R"({"type":"GeometryCollection","geometries":[{"type":"Feature","geometry":null,"properties":{}}]})"));

	const auto collection = GeoJSON::ParseResult(UR"({"type":"FeatureCollection","features":[]})");
	REQUIRE(collection);
	CHECK(collection->isValid());
	CHECK(collection->type() == GeoJSONType::FeatureCollection);
	CHECK(collection->features().empty());
	CHECK(collection->geometry() == nullptr);

	const GeoJSON single = GeoJSON::Parse(UR"({"type":"Feature","geometry":null,"properties":null})");
	REQUIRE(single.type() == GeoJSONType::Feature);
	CHECK(single.geometry() == nullptr);
	REQUIRE(single.features().size() == 1);
	const auto& feature = single.features().front();
	CHECK_FALSE(feature.id());
	CHECK(feature.properties().isNull());
	CHECK(feature.geometry() == nullptr);
	CHECK(feature.toPoints().value().isEmpty());
	CHECK(feature.toLineStrings().value().isEmpty());
	CHECK(feature.toMultiPolygon().value().isEmpty());

	for (const std::string_view type : { "Point", "MultiPoint", "LineString", "MultiLineString", "Polygon", "MultiPolygon" })
	{
		INFO(type);
		const GeoJSON empty = GeoJSON::Parse(R"({"type":")" + std::string{ type } + R"(","coordinates":[]})");
		REQUIRE(empty.geometry());
		CHECK(empty.geometry()->coordinates().empty());
		CHECK(empty.geometry()->altitudes().empty());
		CHECK(empty.geometry()->parts().empty());
	}
}

TEST_CASE("GeoJSON.readersAndLoadFailures")
{
	constexpr std::string_view source = R"(prefix{"type":"Point","coordinates":[139,35]})";
	MemoryViewReader reader{ source.data(), source.size() };
	reader.setPos(6);
	const auto result = GeoJSON::LoadResult(reader);
	REQUIRE(result);
	REQUIRE(result->geometry());
	CHECK(result->geometry()->toPoints().value() == Array<Vec2>{ { 139, -35 } });
	CHECK(reader.getPos() == reader.size());

	constexpr auto bytes = source.substr(6);
	CHECK(GeoJSON::Load(MemoryViewReader{ bytes.data(), bytes.size() }));
	CHECK(GeoJSON::LoadResult(MemoryViewReader{ bytes.data(), bytes.size() }));
	CHECK(GeoJSON::Load(std::make_unique<MemoryViewReader>(bytes.data(), bytes.size())));
	CHECK_FALSE(GeoJSON::Load(reader));

	const auto missing = Test::OutputPath(U"geojson/missing.geojson");
	const auto file = GeoJSON::LoadResult(missing);
	REQUIRE_FALSE(file);
	CHECK(file.error().code == GeoJSONErrorCode::LoadFailed);
	CHECK(file.error().path == missing);
	for (const auto& failure : { GeoJSON::LoadResult(std::unique_ptr<IReader>{}), GeoJSON::ParseResult("{") })
	{
		REQUIRE_FALSE(failure);
		CHECK(failure.error().code == GeoJSONErrorCode::LoadFailed);
		CHECK(failure.error().path.isEmpty());
		CHECK_FALSE(failure.error().description.isEmpty());
	}
}

TEST_CASE("GeoJSON.ownedFeaturesAndBounds")
{
	GeoJSON map;
	{
		JSON input = JSON::Parse(UR"({"type":"FeatureCollection","bbox":[177,-20,-178,-16],"features":[
			{"type":"Feature","id":18446744073709551615,"properties":{"names":["島"]},
			 "bbox":[179,-19,-2,179,-19,-2],
			 "geometry":{"type":"Point","bbox":[179,-19,179,-19],"coordinates":[179,-19,-2]}},
			{"type":"Feature","id":"007","properties":{},"geometry":null}
		]})");
		map = GeoJSON::FromJSON(input);
		input["features"][0]["properties"]["names"][0] = "changed";
		input["features"][0]["id"] = 1;
		input["features"][0]["geometry"]["coordinates"][0] = 0;
	}

	REQUIRE(map);
	CHECK(std::ranges::equal(map.bbox(), std::array{ 177, -20, -178, -16 }));
	REQUIRE(map.features().size() == 2);
	const auto& first = map.features()[0];
	REQUIRE(first.id());
	CHECK(first.id()->get<uint64>() == std::numeric_limits<uint64>::max());
	CHECK(first.properties()["names"][0].getString() == U"島");
	CHECK(std::ranges::equal(first.bbox(), std::array{ 179, -19, -2, 179, -19, -2 }));
	REQUIRE(first.geometry());
	CHECK(std::ranges::equal(first.geometry()->bbox(), std::array{ 179, -19, 179, -19 }));
	CHECK(first.toPoints().value() == Array<Vec2>{ { 179, 19 } });
	REQUIRE(map.features()[1].id());
	CHECK(map.features()[1].id()->getString() == U"007");
}

TEST_CASE("GeoJSON.nestedGeometries")
{
	const auto doc = GeoJSON::FromJSONResult(JSON::Parse(R"({
		"type":"GeometryCollection","bbox":[0,0,20,20],"geometries":[
			{"type":"Point","coordinates":[1,2]},
			{"type":"GeometryCollection","geometries":[
				{"type":"MultiPoint","coordinates":[[3,4],[5,6,0],[7,8]]},
				{"type":"LineString","coordinates":[[1,2],[2,3],[3,4]]}
			]},
			{"type":"MultiLineString","coordinates":[[[4,5],[5,6,9]],[[7,8],[8,9],[9,10]]]},
			{"type":"GeometryCollection","geometries":[]}
		]})"));
	REQUIRE(doc);
	CHECK(doc->features().empty());
	CHECK(std::ranges::equal(doc->bbox(), std::array{ 0, 0, 20, 20 }));
	const auto* root = doc->geometry();
	REQUIRE(root);
	CHECK(root->type() == GeoJSONType::GeometryCollection);
	CHECK(root->coordinates().empty());
	REQUIRE(root->geometries().size() == 4);
	CHECK(root->geometries()[0].altitudes().empty());
	const auto children = root->geometries()[1].geometries();
	REQUIRE(children.size() == 2);
	const auto& points = children[0];
	CHECK(points.type() == GeoJSONType::MultiPoint);
	CHECK(points.parts().empty());
	CHECK(std::ranges::equal(points.coordinates(), std::array{ Vec2{ 3, 4 }, Vec2{ 5, 6 }, Vec2{ 7, 8 } }));
	REQUIRE(points.altitudes().size() == 3);
	CHECK_FALSE(points.altitudes()[0]);
	CHECK(points.altitudes()[1].value() == 0.0);
	CHECK_FALSE(points.altitudes()[2]);
	CHECK(root->toPoints().value() == Array<Vec2>{ { 1, -2 }, { 3, -4 }, { 5, -6 }, { 7, -8 } });

	const auto& multi = root->geometries()[2];
	const auto parts = multi.parts();
	REQUIRE(parts.size() == 2);
	CHECK(parts[0].offset == 0);
	CHECK(parts[0].count == 2);
	CHECK(parts[1].offset == 2);
	CHECK(parts[1].count == 3);
	REQUIRE(multi.altitudes().size() == 5);
	CHECK(multi.altitudes()[1].value() == 9);
	CHECK_FALSE(multi.altitudes()[2]);
	const auto lines = root->toLineStrings({ .origin = { 1, 2 }, .scale = { 2, 3 } });
	REQUIRE(lines);
	REQUIRE(lines->size() == 3);
	CHECK((*lines)[0] == LineString{ { 0, 0 }, { 2, 3 }, { 4, 6 } });
	CHECK((*lines)[1] == LineString{ { 6, 9 }, { 8, 12 } });
	CHECK((*lines)[2] == LineString{ { 12, 18 }, { 14, 21 }, { 16, 24 } });
	CHECK(children[1].toPoints().value().isEmpty());
	CHECK(children[1].toLineStrings({ .simplifyTolerance = 0 }).value().front().size() == 3);
	CHECK(points.toLineStrings().value().isEmpty());
}

TEST_CASE("GeoJSON.lineToleranceUsesTransformedUnits")
{
	const GeoJSON doc = GeoJSON::Parse(R"({"type":"Feature","properties":{},
		"geometry":{"type":"LineString","coordinates":[[0,0],[1,0.25],[2,0]]}})");
	REQUIRE(doc.features().size() == 1);
	const auto& feature = doc.features()[0];
	const auto reduced = feature.toLineStrings({ .simplifyTolerance = 0.5 });
	const auto scaled = feature.toLineStrings({ .scale = { 1, -4 }, .simplifyTolerance = 0.5 });
	REQUIRE(reduced.value().size() == 1);
	REQUIRE(scaled.value().size() == 1);
	CHECK(reduced->front() == LineString{ { 0, 0 }, { 2, 0 } });
	CHECK(scaled->front() == LineString{ { 0, 0 }, { 1, -1 }, { 2, 0 } });
}

TEST_CASE("GeoJSON.structureAndCoordinates")
{
	using Code = GeoJSONErrorCode;
	const auto check = [](const std::string_view input, const Code code, const StringView location)
	{
		INFO(input);
		const auto result = GeoJSON::ParseResult(input);
		REQUIRE_FALSE(result);
		CHECK(result.error().code == code);
		CHECK(result.error().location == location);
		CHECK(result.error().message().contains(location));
		CHECK_FALSE(result.error().description.isEmpty());
	};
	check(R"({"type":"Other"})", Code::InvalidObject, U"/type");
	check(R"({"type":"GeometryCollection","coordinates":[]})", Code::InvalidObject, U"/geometries");
	check(R"({"type":"Feature","properties":{}})", Code::InvalidObject, U"/geometry");
	check(R"({"type":"Feature","geometry":null})", Code::InvalidObject, U"/properties");
	check(R"({"type":"Feature","geometry":null,"properties":[]})", Code::InvalidObject, U"/properties");
	check(R"({"type":"Feature","geometry":null,"properties":{},"id":false})", Code::InvalidObject, U"/id");
	check(R"({"type":"Point","coordinates":[1,2],"bbox":[1,2,3]})", Code::InvalidObject, U"/bbox");
	check(R"({"type":"Point","coordinates":[0]})", Code::InvalidCoordinates, U"/coordinates");
	check(R"({"type":"Point","coordinates":[1,2,3,4]})", Code::InvalidCoordinates, U"/coordinates");
	check(R"({"type":"LineString","coordinates":[[1,2]]})", Code::InvalidCoordinates, U"/coordinates");
	check(R"({"type":"MultiLineString","coordinates":[[]]})", Code::InvalidCoordinates, U"/coordinates/0");
	check(R"({"type":"MultiPolygon","coordinates":[[]]})", Code::InvalidCoordinates, U"/coordinates/0");
	check(R"({"type":"FeatureCollection","features":[
		{"type":"Feature","properties":{},"geometry":{"type":"GeometryCollection","geometries":[
			{"type":"Point","coordinates":[0,1]}, {"type":"MultiPoint","coordinates":[[1,"2"]]}
		]}}]})", Code::InvalidCoordinates, U"/features/0/geometry/geometries/1/coordinates/0/1");
}

TEST_CASE("GeoJSON.geometryCollectionDepth")
{
	std::string input = R"({"type":"Point","coordinates":[0,1]})";
	const auto nest = [&input]()
	{
		input = R"({"type":"GeometryCollection","geometries":[)" + input + "]}";
	};
	for (size_t i = 0; i < 64; ++i)
	{
		nest();
	}
	const auto deepest = GeoJSON::ParseResult(input);
	REQUIRE(deepest);
	REQUIRE(deepest->geometry());
	CHECK(deepest->geometry()->toPoints().value() == Array<Vec2>{ { 0, -1 } });
	nest();
	const auto overflow = GeoJSON::ParseResult(input);
	REQUIRE_FALSE(overflow);
	CHECK(overflow.error().code == GeoJSONErrorCode::TooDeep);
}

TEST_CASE("GeoJSON.Polygon.normalizes_rings")
{
	// A repeated vertex and rings with the same winding must not change the hole.
	const auto doc = GeoJSON::Parse(R"({"type":"Polygon","coordinates":[
		[[100,40],[104,40],[104,40],[104,44],[100,44],[100,40]],
		[[101,41],[103,41],[103,43],[101,43],[101,41]]]})");
	const auto* geometry = doc.geometry();
	REQUIRE(geometry);
	for (const double sx : { 2.0, -2.0 })
	{
		CAPTURE(sx);
		const auto result = geometry->toMultiPolygon({ .origin = { 100, 40 }, .scale = { sx, -3 } });
		REQUIRE(result);
		REQUIRE(result->size() == 1);
		const Polygon& polygon = result->front();
		CHECK(polygon.outer().size() == 4);
		REQUIRE(polygon.holeCount() == 1);
		CHECK(polygon.inners().front().size() == 4);
		CHECK(Geometry2D::IsClockwise(polygon.outer()));
		CHECK_FALSE(Geometry2D::IsClockwise(polygon.inners().front()));
		CHECK(polygon.area() == 72.0);
		CHECK(polygon.contains(Vec2{ sx, -1 }));
		CHECK_FALSE(polygon.contains(Vec2{ 2 * sx, -6 }));
	}
	// Source rings retain their closing points, original order and duplicates.
	REQUIRE(geometry->parts().size() == 2);
	CHECK(geometry->parts()[0].count == 6);
	CHECK(geometry->parts()[1].offset == 6);
	CHECK(geometry->parts()[1].ringIndex == 1);
	REQUIRE(geometry->coordinates().size() == 11);
	CHECK(geometry->coordinates()[1] == Vec2{ 104, 40 });
	CHECK(geometry->coordinates()[2] == geometry->coordinates()[1]);
}

TEST_CASE("GeoJSON.Polygon.simplifies_in_output_units")
{
	const auto doc = GeoJSON::Parse(R"({"type":"Polygon","coordinates":[
		[[0,0],[5,-0.25],[10,0],[10,10],[0,10],[0,0]],
		[[1,1],[1,1.25],[1.25,1.25],[1.25,1],[1,1]]]})");
	const auto* geometry = doc.geometry();
	REQUIRE(geometry);
	const auto reduced = geometry->toMultiPolygon({ .simplifyTolerance = 0.5 });
	REQUIRE(reduced);
	REQUIRE(reduced->size() == 1);
	CHECK(reduced->front().outer().size() == 4);
	CHECK(reduced->front().holeCount() == 1);
	CHECK_FALSE(reduced->front().contains(Vec2{ 1.125, -1.125 }));

	const auto zoomed = geometry->toMultiPolygon({ .scale = { 1, -4 }, .simplifyTolerance = 0.5 });
	REQUIRE(zoomed);
	REQUIRE(zoomed->size() == 1);
	CHECK(zoomed->front().outer().size() == 5);
	const auto original = geometry->toMultiPolygon();
	REQUIRE(original);
	REQUIRE(original->size() == 1);
	CHECK(original->front().outer().size() == 5);
	CHECK(original->front().inners() == reduced->front().inners());
}

TEST_CASE("GeoJSON.Polygon.keeps_outer_when_simplification_would_exclude_a_hole")
{
	const auto doc = GeoJSON::Parse(R"({"type":"Polygon","coordinates":[
		[[0,0],[20,0],[20,6],[26,6],[26,14],[20,14],[20,20],[0,20],[0,0]],
		[[21,8],[21,12],[24,12],[24,8],[21,8]]]})");
	REQUIRE(doc.geometry());
	const auto result = doc.geometry()->toMultiPolygon({ .scale = { 1, 1 }, .simplifyTolerance = 8.0 });
	REQUIRE(result);
	REQUIRE(result->size() == 1);
	CHECK(result->front().outer().size() == 8);
	CHECK(result->front().holeCount() == 1);
	CHECK_FALSE(result->front().contains(Vec2{ 23, 9 }));
}

TEST_CASE("GeoJSON.Polygon.invalid_topology_returns_no_partial_result")
{
	// A valid island followed by a self-intersection and an outside hole.
	const auto multi = GeoJSON::Parse(R"({"type":"MultiPolygon","coordinates":[
		[[[20,0],[24,0],[20,4],[20,0]]],
		[[[0,0],[4,4],[0,4],[4,0],[0,0]]],
		[[[10,0],[14,0],[14,4],[10,4],[10,0]],[[15,1],[15,2],[16,1],[15,1]]]]})");
	REQUIRE(multi.geometry());
	const auto failed = multi.geometry()->toMultiPolygon();
	REQUIRE_FALSE(failed);
	CHECK(failed.error().code == GeoJSONErrorCode::InvalidPolygon);
	CHECK(failed.error().location == U"/coordinates/1");

	const auto outside = GeoJSON::Parse(R"({"type":"Polygon","coordinates":[
		[[10,0],[14,0],[14,4],[10,4],[10,0]],[[15,1],[15,2],[16,1],[15,1]]]})");
	REQUIRE(outside.geometry());
	const auto invalid = outside.geometry()->toMultiPolygon();
	REQUIRE_FALSE(invalid);
	CHECK(invalid.error().code == GeoJSONErrorCode::InvalidPolygon);
	CHECK(invalid.error().location == U"/coordinates");
}

TEST_CASE("GeoJSON.Polygon.invalid_options_and_coordinates")
{
	const auto doc = GeoJSON::Parse(R"({"type":"Polygon","coordinates":[[[0,0],[1,0],[0,1],[0,0]]]})");
	REQUIRE(doc.geometry());
	constexpr double inf = std::numeric_limits<double>::infinity();
	constexpr double nanValue = std::numeric_limits<double>::quiet_NaN();
	for (const auto& options : {
		GeoJSON2DOptions{ .origin = { inf, 0 } },
		GeoJSON2DOptions{ .scale = { 0, 1 } },
		GeoJSON2DOptions{ .scale = { 1, 0 } },
		GeoJSON2DOptions{ .scale = { 1, nanValue } },
		GeoJSON2DOptions{ .simplifyTolerance = -1.0 },
		GeoJSON2DOptions{ .simplifyTolerance = inf },
		GeoJSON2DOptions{ .simplifyTolerance = nanValue } })
	{
		const auto result = doc.geometry()->toMultiPolygon(options);
		REQUIRE_FALSE(result);
		CHECK(result.error().code == GeoJSONErrorCode::InvalidOptions);
	}
	CHECK(doc.geometry()->toMultiPolygon({ .simplifyTolerance = 0.0 }));
	const auto huge = doc.geometry()->toMultiPolygon({ .scale = { 1e40, -1 } });
	REQUIRE_FALSE(huge);
	CHECK(huge.error().code == GeoJSONErrorCode::InvalidCoordinates);

	const auto wide = GeoJSON::Parse(R"({"type":"Polygon","coordinates":[[[0,0],[1e40,0],[0,1],[0,0]]]})");
	REQUIRE(wide.geometry());
	const auto unscaled = wide.geometry()->toMultiPolygon();
	REQUIRE_FALSE(unscaled);
	CHECK(unscaled.error().code == GeoJSONErrorCode::InvalidCoordinates);
	CHECK(wide.geometry()->toMultiPolygon({ .scale = { 1e-40, -1 } }));
}

TEST_CASE("GeoJSON.Polygon.vertex_limit_per_component_before_triangulation")
{
	// Integer samples of a convex parabola avoid trigonometry, decimal formatting
	// and long collinear runs. Each outer ring starts with two copies of [0,0].
	for (const size_t count : { 65535u, 65536u, 65537u })
	{
		CAPTURE(count);
		const bool multi = (count == 65535);
		const bool withHole = (count == 65537);
		const size_t outerCount = (count - (withHole ? 4 : 0));
		std::string source = multi ? R"({"type":"MultiPolygon","coordinates":[[)" : R"({"type":"Polygon","coordinates":[)";
		source.reserve(20 * count);
		source += "[[0,0],";
		for (uint64 x = 0; x < outerCount; ++x)
		{
			source += '[';
			source += std::to_string(x);
			source += ',';
			source += std::to_string(x * x);
			source += "],";
		}
		source += "[0,0]]";
		if (withHole)
		{
			source += ",[[30000,1500000000],[30000,1550000000],[30000,1600000000],[35000,1500000000],[30000,1500000000]]";
		}
		source += multi ? "],[[[-2,0],[-1,0],[-1,65536],[-2,0]]]]}" : "]}";
		const auto doc = GeoJSON::Parse(source);
		const auto* geometry = doc.geometry();
		REQUIRE(geometry);
		GeoJSON2DOptions options{ .scale = { 1, -1.0 / 65536 } };
		const auto full = geometry->toMultiPolygon(options);
		if (multi)
		{
			// The first component exactly fits and the complete geometry exceeds the limit.
			REQUIRE(full);
			REQUIRE(full->size() == 2);
			CHECK(full->front().vertices().size() == 65535);
			CHECK(full->back().vertices().size() == 3);
			continue;
		}

		REQUIRE_FALSE(full);
		CHECK(full.error().code == GeoJSONErrorCode::TooManyVertices);
		CHECK(full.error().location == U"/coordinates");
		CHECK(full.error().originalVertexCount == count);
		CHECK(full.error().vertexCount == count);
		CHECK(full.error().limit == 65535);
		CHECK(full.error().message().contains(U"65535"));
		if (withHole)
		{
			// Removing the collinear midpoint of the hole still leaves one vertex too many.
			options.simplifyTolerance = 1e-6;
			const auto almost = geometry->toMultiPolygon(options);
			REQUIRE_FALSE(almost);
			CHECK(almost.error().code == GeoJSONErrorCode::TooManyVertices);
			CHECK(almost.error().originalVertexCount == 65537);
			CHECK(almost.error().vertexCount == 65536);
			CHECK(almost.error().limit == 65535);
		}

		options.simplifyTolerance = 256.0;
		const auto reduced = geometry->toMultiPolygon(options);
		REQUIRE(reduced);
		REQUIRE(reduced->size() == 1);
		CHECK(reduced->front().vertices().size() < 100);
		CHECK(reduced->front().triangleCount() > 0);
		CHECK(reduced->front().holeCount() == (withHole ? 1 : 0));
	}
}

TEST_CASE("GeoJSON.ringAndCoordinateDiagnostics")
{
	for (const auto input : {
		R"({"type":"Polygon","coordinates":[[[0,0],[1,0],[0,1],[0,2]]]})",
		R"({"type":"Polygon","coordinates":[[[0,0,1],[1,0],[0,1],[0,0,2]]]})" })
	{
		const auto doc = GeoJSON::ParseResult(input);
		REQUIRE_FALSE(doc);
		CHECK(doc.error().code == GeoJSONErrorCode::InvalidCoordinates);
		CHECK(doc.error().location == U"/coordinates/0/3");
	}
	auto input = R"({"type":"Point","coordinates":[0,1]})"_json;
	input["coordinates"][1] = std::numeric_limits<double>::infinity();
	const auto invalid = GeoJSON::FromJSONResult(input);
	REQUIRE_FALSE(invalid);
	CHECK(invalid.error().location == U"/coordinates/1");

	const auto path = Test::OutputPath(U"geojson/broken.geojson");
	REQUIRE(R"({"type":"FeatureCollection","features":[{"type":"Feature","properties":null,
		"geometry":{"type":"GeometryCollection","geometries":[
			{"type":"Polygon","coordinates":[[[0,0],[1,1],[1,0],[0,1],[0,0]]]}
		]}}]})"_json.save(path));
	const auto map = GeoJSON::Load(path);
	REQUIRE(map);
	const auto result = map.features()[0].toMultiPolygon();
	REQUIRE_FALSE(result);
	CHECK(result.error().path == path);
	CHECK(result.error().location == U"/features/0/geometry/geometries/0/coordinates");
	CHECK(Format(result.error()) == result.error().message());
}

TEST_CASE("GeoJSON.exampleMaps")
{
	for (const bool japan : { true, false })
	{
		const FilePath path = japan ? U"example/geojson/japan.geojson" : U"example/geojson/countries.geojson";
		CAPTURE(path);
		const auto map = GeoJSON::LoadResult(path);
		REQUIRE(map);
		CHECK(Format(map->type()) == U"FeatureCollection");
		REQUIRE(map->features().size() == (japan ? 47 : 242));

		size_t components = 0;
		size_t holes = 0;
		size_t vertices = 0;
		for (const auto& feature : map->features())
		{
			REQUIRE(feature.id());
			const String id = feature.id()->getString();
			CAPTURE(id);
			CHECK_FALSE(feature.properties()["name_ja"].getString().isEmpty());
			CHECK_FALSE(feature.properties()["name_en"].getString().isEmpty());
			auto shape = feature.toMultiPolygon();
			REQUIRE(shape);
			REQUIRE_FALSE(shape->isEmpty());
			components += shape->size();
			for (const auto& polygon : *shape)
			{
				CHECK(polygon.triangleCount() > 0);
				holes += polygon.holeCount();
				vertices += polygon.vertices().size();
			}
			if (id == U"JP-46")
			{
				CHECK(shape->contains(Vec2{ 129.49, -28.33 }));
			}
			if (id == U"JPN")
			{
				// The world map includes Okinawa and keeps Kyushu separate from Honshu.
				CHECK(shape->size() == 5);
				CHECK(shape->contains(Vec2{ 127.68, -26.21 }));
			}
			if (id == U"SGP")
			{
				CHECK(shape->contains(Vec2{ 103.85, -1.30 }));
			}
			if ((id == U"ITA") || (id == U"SMR"))
			{
				CHECK(shape->contains(Vec2{ 12.445, -43.94 }) == (id == U"SMR"));
			}
			if (id == U"ZAF")
			{
				CHECK_FALSE(shape->contains(Vec2{ 28.25, 29.5 }));
			}
		}
		CHECK(components == (japan ? 157 : 571));
		CHECK(holes == (japan ? 0 : 12));
		CHECK(vertices == (japan ? 12510 : 13566));
	}
}
