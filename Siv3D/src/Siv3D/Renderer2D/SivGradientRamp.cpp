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

# include <Siv3D/GradientRamp.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/OKLab.hpp>
# include <Siv3D/Pattern/LinearGradient.hpp>
# include <Siv3D/Pattern/RadialGradient.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	GradientRamp::GradientRamp(const std::initializer_list<ColorGradient::Stop> stops)
		: GradientRamp{ stops, ColorInterpolation::RGB } {}

	GradientRamp::GradientRamp(const std::initializer_list<ColorGradient::Stop> stops, const ColorInterpolation interpolation)
		: GradientRamp{ std::span<const ColorGradient::Stop>{ stops }, interpolation } {}

	GradientRamp::GradientRamp(const std::span<const ColorGradient::Stop> stops)
		: GradientRamp{ stops, ColorInterpolation::RGB } {}

	GradientRamp::GradientRamp(const std::span<const ColorGradient::Stop> stops, const ColorInterpolation interpolation)
		: m_interpolation{ interpolation }
	{
		if (stops.empty() || (MaxStops < stops.size()))
		{
			throw Error{ "GradientRamp requires 1 to 128 stops." };
		}

		// PS b2 には区間の両端と、補間する色空間でアルファを乗算した色を格納する。
		auto data = std::make_shared<Array<Float4>>(stops.size() * 2);
		const float count = static_cast<float>(stops.size());
		float previous = -1.0f;
		for (size_t i = 0; i < stops.size(); ++i)
		{
			const auto& [position, color] = stops[i];
			if (not ((0.0 <= position) && (position <= 1.0)))
			{
				throw Error{ "GradientRamp positions must be in [0, 1]." };
			}

			const float p = static_cast<float>(position);
			if (p <= previous)
			{
				throw Error{ "GradientRamp positions must be strictly increasing at float precision." };
			}

			if (i != 0)
			{
				(*data)[2 * (i - 1)].y = p;
			}

			// 単色でも補間の分母が 0 にならないようにする。
			(*data)[2 * i] = Float4{ ((stops.size() == 1) ? 0.0f : p), 1.0f, count, 0.0f };
			Float4& value = (*data)[2 * i + 1];
			if (interpolation == ColorInterpolation::OKLab)
			{
				const OKLab lab = color.toOKLab();
				value = Float4{ (lab.l * lab.alpha), (lab.a * lab.alpha), (lab.b * lab.alpha), lab.alpha };
			}
			else
			{
				value = color.premultiplied().toFloat4();
			}
			previous = p;
		}

		m_data = std::move(data);
	}

	////////////////////////////////////////////////////////////////
	//
	//	linear
	//
	////////////////////////////////////////////////////////////////

	Brush2D GradientRamp::linear(const Vec2 start, const Vec2 end) const noexcept
	{
		const PatternParameters pattern = Pattern::LinearGradient{ start, end };
		const auto& m = pattern.uvTransform;
		return{ m_data, m_interpolation, Float4{ m._11, m._21, m._31, 0.0f } };
	}

	////////////////////////////////////////////////////////////////
	//
	//	radial
	//
	////////////////////////////////////////////////////////////////

	Brush2D GradientRamp::radial(const Vec2 center, const double radius) const noexcept
	{
		const PatternParameters pattern = Pattern::RadialGradient{ center, radius };
		const auto& m = pattern.uvTransform;
		return{ m_data, m_interpolation, Float4{ m._11, m._31, m._32, 1.0f } };
	}
}
