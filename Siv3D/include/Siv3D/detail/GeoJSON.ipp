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

# pragma once

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONGeometry
	//
	////////////////////////////////////////////////////////////////

	inline GeoJSONType GeoJSONGeometry::type() const noexcept
	{
		return m_type;
	}

	inline std::span<const double> GeoJSONGeometry::bbox() const noexcept
	{
		return m_bbox;
	}

	inline std::span<const Vec2> GeoJSONGeometry::coordinates() const noexcept
	{
		return m_coordinates;
	}

	inline std::span<const Optional<double>> GeoJSONGeometry::altitudes() const noexcept
	{
		return m_altitudes;
	}

	inline std::span<const GeoJSONPart> GeoJSONGeometry::parts() const noexcept
	{
		return m_parts;
	}

	inline std::span<const GeoJSONGeometry> GeoJSONGeometry::geometries() const noexcept
	{
		return m_geometries;
	}

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSONFeature
	//
	////////////////////////////////////////////////////////////////

	inline std::span<const double> GeoJSONFeature::bbox() const noexcept
	{
		return m_bbox;
	}

	inline const Optional<JSON>& GeoJSONFeature::id() const noexcept
	{
		return m_id;
	}

	inline const JSON& GeoJSONFeature::properties() const noexcept
	{
		return m_properties;
	}

	inline const GeoJSONGeometry* GeoJSONFeature::geometry() const noexcept
	{
		return ((m_geometry.type() == GeoJSONType::Invalid) ? nullptr : &m_geometry);
	}

	inline Result<Array<Vec2>, GeoJSONError> GeoJSONFeature::toPoints(const GeoJSON2DOptions& options) const
	{
		return m_geometry.toPoints(options);
	}

	inline Result<Array<LineString>, GeoJSONError> GeoJSONFeature::toLineStrings(const GeoJSON2DOptions& options) const
	{
		return m_geometry.toLineStrings(options);
	}

	inline Result<MultiPolygon, GeoJSONError> GeoJSONFeature::toMultiPolygon(const GeoJSON2DOptions& options) const
	{
		return m_geometry.toMultiPolygon(options);
	}

	////////////////////////////////////////////////////////////////
	//
	//	GeoJSON
	//
	////////////////////////////////////////////////////////////////

	inline bool GeoJSON::isValid() const noexcept
	{
		return (m_type != GeoJSONType::Invalid);
	}

	inline bool GeoJSON::isInvalid() const noexcept
	{
		return (not isValid());
	}

	inline GeoJSON::operator bool() const noexcept
	{
		return isValid();
	}

	inline GeoJSONType GeoJSON::type() const noexcept
	{
		return m_type;
	}

	inline std::span<const double> GeoJSON::bbox() const noexcept
	{
		return m_bbox;
	}

	inline std::span<const GeoJSONFeature> GeoJSON::features() const noexcept
	{
		return m_features;
	}

	inline const GeoJSONGeometry* GeoJSON::geometry() const noexcept
	{
		return ((m_geometry.type() == GeoJSONType::Invalid) ? nullptr : &m_geometry);
	}

	template <ReaderObject Reader>
	GeoJSON GeoJSON::Load(Reader&& reader)
	{
		Reader owned(std::move(reader));
		return Load(owned);
	}

	template <ReaderObject Reader>
	Result<GeoJSON, GeoJSONError> GeoJSON::LoadResult(Reader&& reader)
	{
		Reader owned(std::move(reader));
		return LoadResult(owned);
	}
}
