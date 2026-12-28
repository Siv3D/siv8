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
# include <Siv3D/Common.hpp>
# include <Siv3D/Math.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include "CursorTransform.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	CursorState
	//
	////////////////////////////////////////////////////////////////

	struct CursorState
	{
		template <class VectorType>
		struct Internal
		{
			VectorType previous{ 0,0 };
			VectorType current{ 0,0 };
			VectorType delta{ 0,0 };

			constexpr void update(const VectorType& newPos) noexcept
			{
				previous	= current;
				current		= newPos;
				delta		= (current - previous);
			}
		};

		/// @brief スクリーン座標
		Internal<Point> screen;

		/// @brief 補正前のクライアント座標
		Internal<Point> raw;
		
		/// @brief 補正済みのクライアント座標
		Internal<Vec2>	vec2;
		
		/// @brief vec2 の整数座標
		Internal<Point> point;

		constexpr void advanceRaw(const Point screenPos, const Point rawPos) noexcept
		{
			m_replay.reset();
			screen.update(screenPos);
			raw.update(rawPos);
		}

		[[nodiscard]]
		constexpr bool isReplaying() const noexcept
		{
			return m_replay.has_value();
		}

		// Keep the original scene samples. A round trip through integer backing
		// pixels can move the pointer across a hit-test boundary.
		void advanceScene(const Vec2 pos, const bool firstFrame, const CursorTransform& transform,
			const Point clientOrigin, const double backingScale) noexcept
		{
			const Vec2 pixels = transform.baseWindow.transformPoint(pos);
			const Point rawPos = Math::Round(pixels).asPoint();
			const Point screenPos = (clientOrigin + Math::Round(pixels / backingScale).asPoint());
			if (firstFrame || (not m_replay))
			{
				m_replay = SceneSamples{ pos, pos };
				screen.current = screenPos;
				raw.current = rawPos;
			}
			else
			{
				m_replay->previous = m_replay->current;
				m_replay->current = pos;
			}

			screen.update(screenPos);
			raw.update(rawPos);
		}

		constexpr void refreshTransformed(const CursorTransform& transform) noexcept
		{
			if (transform.allInv)
			{
				if (not m_replay)
				{
					project(*transform.allInv, Vec2{ raw.previous }, Vec2{ raw.current });
					return;
				}

				const Mat3x2 sceneTransform = (transform.local * transform.camera);
				if (sceneTransform.determinant() != 0.0f)
				{
					project(sceneTransform.inverse(), m_replay->previous, m_replay->current);
					return;
				}
			}

			vec2.previous = vec2.current;
			vec2.delta = Vec2::Zero();
			point.previous = point.current;
			point.delta = Point::Zero();
		}

	private:

		struct SceneSamples
		{
			Vec2 previous;
			Vec2 current;
		};

		Optional<SceneSamples> m_replay;

		constexpr void project(const Mat3x2& inverse, const Vec2 previous, const Vec2 current) noexcept
		{
			vec2.previous = inverse.transformPoint(previous);
			vec2.current = inverse.transformPoint(current);
			vec2.delta = (vec2.current - vec2.previous);

			point.previous = vec2.previous.asPoint();
			point.current = vec2.current.asPoint();
			point.delta = (point.current - point.previous);
		}
	};
}
