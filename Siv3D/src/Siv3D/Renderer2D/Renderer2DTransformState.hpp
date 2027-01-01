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
# include <cmath>
# include <Siv3D/Mat3x2.hpp>
# include <Siv3D/Mat3x3.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d
{
	struct Renderer2DTransformState
	{
		Mat3x2 localTransform = Mat3x2::Identity();

		Mat3x2 cameraTransform = Mat3x2::Identity();

		Mat3x2 affineTransform = Mat3x2::Identity();

		Mat3x3 quadWarpTransform = Mat3x3::Identity();

		Mat3x3 combinedTransform = Mat3x3::Identity();

		float rmsScaling = 1.0f;

		Float2 sceneScale{ 1.0f, 1.0f };

		float rasterScaling = 1.0f;

		// Fold these calculations into the command manager without extra calls.
		SIV3D_ALWAYS_INLINE
		void updateAffineTransform() noexcept
		{
			affineTransform = (localTransform * cameraTransform);
			rmsScaling = affineTransform.rmsScaling();
		}

		SIV3D_ALWAYS_INLINE
		void updateRasterScaling() noexcept
		{
			rasterScaling = ((sceneScale == Float2{ 1.0f, 1.0f })
				? rmsScaling
				: (affineTransform * Mat3x2::Scale(sceneScale)).rmsScaling());
			m_shadowMinScaling = -1;
		}

		SIV3D_ALWAYS_INLINE
		void updateCombinedTransform() noexcept
		{
			setCombinedTransform(Mat3x3{ affineTransform } * quadWarpTransform);
		}

		void setCombinedTransform(const Mat3x3& transform) noexcept
		{
			combinedTransform = transform;
			m_shadowMinScaling = -1;
		}

		// The narrowest projected blur controls the MSAA transition. Keep this
		// separate from the RMS scale used to match the solid contour's facets.
		[[nodiscard]]
		float shadowMinScaling(const Float2& center, const Float2& halfSize) noexcept
		{
			if (0.0f <= m_shadowMinScaling)
			{
				return m_shadowMinScaling;
			}

			const auto& m = combinedTransform;
			const float a = (m._11 * sceneScale.x), b = (m._12 * sceneScale.y);
			const float c = (m._21 * sceneScale.x), d = (m._22 * sceneScale.y);
			if ((m._13 == 0) && (m._23 == 0))
			{
				// Affine transforms have a constant minimum singular value.
				if ((a == d) && (b == -c) && (quadWarpTransform == Mat3x3::Identity()))
				{
					m_shadowMinScaling = rasterScaling;
				}
				else
				{
					const float divisor = (m._33 * MaxScaling(a, b, c, d));
					m_shadowMinScaling = (0 < divisor) ? (std::abs(a * d - b * c) / divisor) : 0.0f;
				}
				return m_shadowMinScaling;
			}

			// For a homography J = F / w^2 and det J = det M / w^3. Bound
			// w and ||F|| independently at the corners of the unblurred box.
			// This keeps the support fixed while blur animates through zero.
			const float tx = (m._31 * sceneScale.x), ty = (m._32 * sceneScale.y);
			const float u = m._13, v = m._23;
			const float p = (a * v - c * u), q = (b * v - d * u);
			const float ax = (a * m._33 - tx * u), ay = (b * m._33 - ty * u);
			const float bx = (c * m._33 - tx * v), by = (d * m._33 - ty * v);
			const float w = (m._33 + u * center.x + v * center.y + std::abs(u) * halfSize.x + std::abs(v) * halfSize.y);
			float largest = 0;
			for (const float x : { (center.x - halfSize.x), (center.x + halfSize.x) })
			{
				for (const float y : { (center.y - halfSize.y), (center.y + halfSize.y) })
				{
					largest = Max(largest, MaxScaling(ax + p * y, ay + q * y, bx - p * x, by - q * x));
				}
			}
			const float divisor = (w * largest);
			return (0 < divisor) ? (std::abs(m.determinant() * sceneScale.x * sceneScale.y) / divisor) : 0.0f;
		}

	private:

		[[nodiscard]]
		static float MaxScaling(const float a, const float b, const float c, const float d) noexcept
		{
			return (0.5f * (std::hypot(a + d, b - c) + std::hypot(a - d, b + c)));
		}

		float m_shadowMinScaling = 1.0f;
	};
}
