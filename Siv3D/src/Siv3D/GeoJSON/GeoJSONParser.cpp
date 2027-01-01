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
// Original author: torin (yurkth)
//-----------------------------------------------

# include <Siv3D/GeoJSON.hpp>
# include <array>
# include <cmath>

namespace s3d
{
	namespace
	{
		using Value = JSON::json_base;
		using Code = GeoJSONErrorCode;
		using Type = GeoJSONType;

		constexpr std::array<std::string_view, 10> TypeNames = {
			"Invalid", "Point", "MultiPoint", "LineString", "MultiLineString",
			"Polygon", "MultiPolygon", "GeometryCollection", "Feature", "FeatureCollection"
		};

		[[noreturn]]
		void Fail(const Code code, const char32* reason, const std::string& location)
		{
			throw GeoJSONError{ code, reason, {}, Unicode::FromUTF8(location) };
		}

		[[nodiscard]]
		const Value& Member(const Value& object, const char* key, const std::string& location)
		{
			const auto it = object.find(key);
			if (it == object.end())
			{
				Fail(Code::InvalidObject, U"Missing required member", (location + '/' + key));
			}
			return *it;
		}

		[[nodiscard]]
		Type ObjectType(const Value& object, const std::string& location)
		{
			if (not object.is_object())
			{
				Fail(Code::InvalidObject, U"Expected a GeoJSON object", location);
			}
			const auto& type = Member(object, "type", location);
			if (type.is_string())
			{
				const auto& name = type.get_ref<const std::string&>();
				for (size_t i = 1; i < TypeNames.size(); ++i)
				{
					if (name == TypeNames[i])
					{
						return static_cast<Type>(i);
					}
				}
			}
			Fail(Code::InvalidObject, U"Unknown GeoJSON type", (location + "/type"));
		}

		[[nodiscard]]
		Array<double> ReadBBox(const Value& object, const std::string& location)
		{
			const auto it = object.find("bbox");
			if (it == object.end())
			{
				return {};
			}
			if ((not it->is_array()) || ((it->size() != 4) && (it->size() != 6)))
			{
				Fail(Code::InvalidObject, U"Expected four or six numbers", (location + "/bbox"));
			}

			Array<double> result;
			result.reserve(it->size());
			for (const auto& v : *it)
			{
				if ((not v.is_number()) || (not std::isfinite(v.get<double>())))
				{
					Fail(Code::InvalidObject, U"Expected a finite number", (location + "/bbox/" + std::to_string(result.size())));
				}
				result.push_back(v.get<double>());
			}
			return result;
		}

		// 座標の走査中は添字を文字列化せず、失敗した経路だけ JSON Pointer を組み立てる。
		template <class Function>
		void ForEachCoordinate(const Value& values, Function visit)
		{
			size_t i = 0;
			try
			{
				for (const auto& value : values)
				{
					visit(value, i);
					++i;
				}
			}
			catch (GeoJSONError& e)
			{
				e.location = (U"/" + ToString(i) + e.location);
				throw;
			}
		}

		void RequireArray(const Value& value, const size_t minimum)
		{
			if ((not value.is_array()) || (value.size() < minimum))
			{
				Fail(Code::InvalidCoordinates, U"Expected a coordinate array with enough positions", {});
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONParser
	//
	////////////////////////////////////////////////////////////////

	struct detail::GeoJSONParser
	{
		std::shared_ptr<const FilePath> path;

		static void ReadPosition(GeoJSONGeometry& dst, const Value& position)
		{
			if ((not position.is_array()) || ((position.size() != 2) && (position.size() != 3)))
			{
				Fail(Code::InvalidCoordinates, U"Expected [longitude, latitude] with optional altitude", {});
			}

			double xyz[3];
			for (size_t i = 0; i < position.size(); ++i)
			{
				const auto& v = position[i];
				if (not v.is_number())
				{
					Fail(Code::InvalidCoordinates, U"Expected a numeric coordinate", ("/" + std::to_string(i)));
				}
				xyz[i] = v.get<double>();
				if (not std::isfinite(xyz[i]))
				{
					Fail(Code::InvalidCoordinates, U"Expected a finite coordinate", ("/" + std::to_string(i)));
				}
			}

			if (position.size() == 3)
			{
				if (dst.m_altitudes.isEmpty())
				{
					dst.m_altitudes.resize(dst.m_coordinates.size());
				}
				dst.m_altitudes.emplace_back(xyz[2]);
			}
			else if (not dst.m_altitudes.isEmpty())
			{
				dst.m_altitudes.emplace_back(none);
			}
			dst.m_coordinates.emplace_back(xyz[0], xyz[1]);
		}

		static void ReadSequence(GeoJSONGeometry& dst, const Value& values, const size_t polygonIndex = 0, const size_t ringIndex = 0)
		{
			const bool ring = ((dst.m_type == Type::Polygon) || (dst.m_type == Type::MultiPolygon));
			RequireArray(values, (ring ? 4 : 2));
			const size_t offset = dst.m_coordinates.size();
			if (offset == 0)
			{
				// 最初の線や外周を一度に確保する。以降は点列ごとの再確保を避ける。
				dst.m_coordinates.reserve(values.size());
			}
			ForEachCoordinate(values, [&](const Value& position, size_t)
			{
				ReadPosition(dst, position);
			});

			if (ring && ((dst.m_coordinates[offset] != dst.m_coordinates.back())
				|| ((not dst.m_altitudes.isEmpty()) && (dst.m_altitudes[offset] != dst.m_altitudes.back()))))
			{
				Fail(Code::InvalidCoordinates, U"Ring must end at its first position", ("/" + std::to_string(values.size() - 1)));
			}
			dst.m_parts.push_back({ offset, values.size(), polygonIndex, ringIndex });
		}

		static void ReadPolygon(GeoJSONGeometry& dst, const Value& rings, const size_t polygonIndex)
		{
			RequireArray(rings, 1);
			ForEachCoordinate(rings, [&](const Value& ring, const size_t i)
			{
				ReadSequence(dst, ring, polygonIndex, i);
			});
		}

		static void ReadCoordinates(GeoJSONGeometry& dst, const Value& values)
		{
			RequireArray(values, 0);
			if (values.empty())
			{
				return;
			}

			switch (dst.m_type)
			{
			case Type::Point:
				ReadPosition(dst, values);
				break;
			case Type::MultiPoint:
				dst.m_coordinates.reserve(values.size());
				ForEachCoordinate(values, [&](const Value& position, size_t)
				{
					ReadPosition(dst, position);
				});
				break;
			case Type::LineString:
				ReadSequence(dst, values);
				break;
			case Type::MultiLineString:
				dst.m_parts.reserve(values.size());
				ForEachCoordinate(values, [&](const Value& line, size_t)
				{
					ReadSequence(dst, line);
				});
				break;
			case Type::Polygon:
				ReadPolygon(dst, values, 0);
				break;
			case Type::MultiPolygon:
				dst.m_parts.reserve(values.size());
				ForEachCoordinate(values, [&](const Value& polygon, const size_t i)
				{
					ReadPolygon(dst, polygon, i);
				});
				break;
			default:
				break;
			}
		}

		void readGeometry(GeoJSONGeometry& dst, const Value& object, const Type type,
			std::string location, const size_t depth = 0) const
		{
			if ((type == Type::Feature) || (type == Type::FeatureCollection))
			{
				Fail(Code::InvalidObject, U"Expected a Geometry", (location + "/type"));
			}
			dst.m_type = type;
			dst.m_path = path;
			dst.m_location = std::move(location);
			dst.m_bbox = ReadBBox(object, dst.m_location);

			if (type == Type::GeometryCollection)
			{
				if (64 <= depth)
				{
					Fail(Code::TooDeep, U"GeometryCollection nesting exceeds 64 levels", dst.m_location);
				}
				const auto& children = Member(object, "geometries", dst.m_location);
				if (not children.is_array())
				{
					Fail(Code::InvalidObject, U"Expected an array of geometries", (dst.m_location + "/geometries"));
				}
				dst.m_geometries.reserve(children.size());
				for (const auto& child : children)
				{
					const auto childLocation = (dst.m_location + "/geometries/" + std::to_string(dst.m_geometries.size()));
					readGeometry(dst.m_geometries.emplace_back(), child, ObjectType(child, childLocation), childLocation, (depth + 1));
				}
				return;
			}

			const auto& coordinates = Member(object, "coordinates", dst.m_location);
			try
			{
				ReadCoordinates(dst, coordinates);
			}
			catch (GeoJSONError& e)
			{
				e.location = (Unicode::FromUTF8(dst.m_location) + U"/coordinates" + e.location);
				throw;
			}
		}

		void readFeature(GeoJSONFeature& dst, const Value& object, const std::string& location) const
		{
			dst.m_bbox = ReadBBox(object, location);
			const auto& properties = Member(object, "properties", location);
			if ((not properties.is_object()) && (not properties.is_null()))
			{
				Fail(Code::InvalidObject, U"Expected an object or null", (location + "/properties"));
			}
			// DOM の子の参照は残さない。数値 ID も元の符号・精度で所有する。
			dst.m_properties = JSON(properties);
			if (const auto id = object.find("id"); id != object.end())
			{
				if ((not id->is_string()) && ((not id->is_number()) || (not std::isfinite(id->get<double>()))))
				{
					Fail(Code::InvalidObject, U"Expected a string or numeric ID", (location + "/id"));
				}
				dst.m_id.emplace(*id);
			}

			const auto& geometry = Member(object, "geometry", location);
			if (not geometry.is_null())
			{
				const auto geometryLocation = (location + "/geometry");
				readGeometry(dst.m_geometry, geometry, ObjectType(geometry, geometryLocation), geometryLocation);
			}
		}

		[[nodiscard]]
		GeoJSON parse(const Value& root) const
		{
			GeoJSON result;
			result.m_type = ObjectType(root, {});
			if (result.m_type == Type::FeatureCollection)
			{
				result.m_bbox = ReadBBox(root, {});
				const auto& features = Member(root, "features", {});
				if (not features.is_array())
				{
					Fail(Code::InvalidObject, U"Expected an array of features", "/features");
				}
				result.m_features.reserve(features.size());
				for (const auto& feature : features)
				{
					const auto location = ("/features/" + std::to_string(result.m_features.size()));
					if (ObjectType(feature, location) != Type::Feature)
					{
						Fail(Code::InvalidObject, U"Expected a Feature", (location + "/type"));
					}
					readFeature(result.m_features.emplace_back(), feature, location);
				}
			}
			else if (result.m_type == Type::Feature)
			{
				readFeature(result.m_features.emplace_back(), root, {});
				result.m_bbox = result.m_features.front().m_bbox;
			}
			else
			{
				readGeometry(result.m_geometry, root, result.m_type, {});
				result.m_bbox = result.m_geometry.m_bbox;
			}
			return result;
		}
	};

	namespace
	{
		template <class Read>
		[[nodiscard]]
		Result<GeoJSON, GeoJSONError> ParseDocument(Read read, const FilePathView path = U"")
		{
			try
			{
				detail::GeoJSONParser parser;
				if (not path.isEmpty())
				{
					parser.path = std::make_shared<const FilePath>(path);
				}
				return parser.parse(read().base());
			}
			catch (GeoJSONError& e)
			{
				e.path = path;
				return Err{ std::move(e) };
			}
			catch (const Error& e)
			{
				return Err{ GeoJSONError{ Code::LoadFailed, e.message(), FilePath{ path }, {} } };
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Load, Parse, FromJSON
	//
	////////////////////////////////////////////////////////////////

	GeoJSON GeoJSON::Load(const FilePathView path)
	{
		return LoadResult(path).value_or(GeoJSON{});
	}

	GeoJSON GeoJSON::Load(IReader& reader)
	{
		return LoadResult(reader).value_or(GeoJSON{});
	}

	GeoJSON GeoJSON::Load(std::unique_ptr<IReader> reader)
	{
		return LoadResult(std::move(reader)).value_or(GeoJSON{});
	}

	Result<GeoJSON, GeoJSONError> GeoJSON::LoadResult(const FilePathView path)
	{
		return ParseDocument([&] { return JSON::Load(path, AllowExceptions::Yes); }, path);
	}

	Result<GeoJSON, GeoJSONError> GeoJSON::LoadResult(IReader& reader)
	{
		return ParseDocument([&] { return JSON::Load(reader, AllowExceptions::Yes); });
	}

	Result<GeoJSON, GeoJSONError> GeoJSON::LoadResult(std::unique_ptr<IReader> reader)
	{
		return ParseDocument([&] { return JSON::Load(std::move(reader), AllowExceptions::Yes); });
	}

	GeoJSON GeoJSON::Parse(const std::string_view content)
	{
		return ParseResult(content).value_or(GeoJSON{});
	}

	GeoJSON GeoJSON::Parse(const StringView content)
	{
		return ParseResult(content).value_or(GeoJSON{});
	}

	Result<GeoJSON, GeoJSONError> GeoJSON::ParseResult(const std::string_view content)
	{
		return ParseDocument([&] { return JSON::Parse(content, AllowExceptions::Yes); });
	}

	Result<GeoJSON, GeoJSONError> GeoJSON::ParseResult(const StringView content)
	{
		return ParseDocument([&] { return JSON::Parse(content, AllowExceptions::Yes); });
	}

	GeoJSON GeoJSON::FromJSON(const JSON& data)
	{
		return FromJSONResult(data).value_or(GeoJSON{});
	}

	Result<GeoJSON, GeoJSONError> GeoJSON::FromJSONResult(const JSON& data)
	{
		return ParseDocument([&]() -> const JSON& { return data; });
	}

	void Formatter(FormatData& formatData, const GeoJSONType value)
	{
		formatData.string += Unicode::FromUTF8(TypeNames[FromEnum(value)]);
	}
}
