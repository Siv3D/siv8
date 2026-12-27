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
# include <Siv3D/Mat3x2.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Utility.hpp>
# include <cmath>
# include <limits>

namespace s3d::detail
{
	// Snapshot once per draw. The test takes local LTRB directly so an outward-rounded
	// right or bottom edge need not make a round trip through a width or height.
	class Culling2D
	{
	public:

		Culling2D() = default;

		explicit Culling2D(const RectF& rect, const Mat3x2& transform = Mat3x2::Identity(),
			const SizeF viewportSize = { 0, 0 }) noexcept
		{
			if ((rect.w <= 0.0) || (rect.h <= 0.0))
			{
				m_mode = Mode::Empty;
				return;
			}

			// Fold translation into the comparison limits. Allow for float rounding
			// in the scene/screen matrices and shader dot products. For one term
			// ax + t at an edge e, |ax| <= |e| + |t|. With rotation or shear the
			// two products can cancel, so test their magnitudes separately below.
			const double x = transform._31, y = transform._32;
			const double right = (rect.x + rect.w), bottom = (rect.y + rect.h);
			const double dx = Tolerance * (2 * std::abs(x) + Max(std::abs(rect.x), std::abs(right)) + viewportSize.x);
			const double dy = Tolerance * (2 * std::abs(y) + Max(std::abs(rect.y), std::abs(bottom)) + viewportSize.y);
			m_left = (rect.x - x - dx);
			m_top = (rect.y - y - dy);
			m_right = (right - x + dx);
			m_bottom = (bottom - y + dy);
			m_xx = transform._11;
			m_xy = transform._12;
			m_yx = transform._21;
			m_yy = transform._22;
			if ((m_xy == 0) && (m_yx == 0))
			{
				m_mode = (((m_xx == 1) && (m_yy == 1)) ? Mode::Translate : Mode::Scale);
			}
			else
			{
				m_mode = Mode::Affine;
			}
		}

		[[nodiscard]]
		static Culling2D Current();

		[[nodiscard]]
		static SizeF LogicalViewportSize();

		[[nodiscard]]
		bool isEnabled() const noexcept
		{
			return (m_mode != Mode::Disabled);
		}

		[[nodiscard]]
		bool isEmpty() const noexcept
		{
			return (m_mode == Mode::Empty);
		}

		[[nodiscard]]
		bool isCulled(const double left, const double top, const double right, const double bottom) const noexcept
		{
			switch (m_mode)
			{
			case Mode::Translate:
				return ((right < m_left) || (m_right < left) || (bottom < m_top) || (m_bottom < top));
			case Mode::Scale:
				{
					const double x0 = (left * m_xx), x1 = (right * m_xx);
					const double y0 = (top * m_yy), y1 = (bottom * m_yy);
					return ((Max(x0, x1) < m_left) || (m_right < Min(x0, x1))
						|| (Max(y0, y1) < m_top) || (m_bottom < Min(y0, y1)));
				}
			case Mode::Affine:
				return (Outside((left * m_xx), (right * m_xx), (top * m_yx), (bottom * m_yx), m_left, m_right)
					|| Outside((left * m_xy), (right * m_xy), (top * m_yy), (bottom * m_yy), m_top, m_bottom));
			case Mode::Empty:
				return true;
			default:
				return false;
			}
		}

	private:

		enum class Mode : uint8 { Disabled, Empty, Translate, Scale, Affine };

		static constexpr double Tolerance = (8.0 * std::numeric_limits<float>::epsilon());

		double m_left = 0, m_top = 0, m_right = 0, m_bottom = 0;
		float m_xx = 0, m_xy = 0, m_yx = 0, m_yy = 0;
		Mode m_mode = Mode::Disabled;

		[[nodiscard]]
		static bool Outside(const double a0, const double a1, const double b0, const double b1,
			const double lo, const double hi) noexcept
		{
			// Project the two intervals separately. Reflection swaps endpoints, and
			// taking extrema before the sum keeps nested rectangles monotonic.
			const double aMin = Min(a0, a1), aMax = Max(a0, a1);
			const double bMin = Min(b0, b1), bMax = Max(b0, b1);
			const double delta = Tolerance * (Max(-aMin, aMax) + Max(-bMin, bMax));
			return (((aMax + bMax + delta) < lo) || (hi < (aMin + bMin - delta)));
		}
	};
}
