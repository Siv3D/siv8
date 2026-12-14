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
# include "../Utility.hpp"

namespace s3d
{
	namespace detail
	{
		// elapsed は 0 以上。長さ 0 のときも開始時点で 1 になる。
		[[nodiscard]]
		constexpr double ProgressAfterStart(const double elapsed, const double duration) noexcept
		{
			return (elapsed < duration) ? (elapsed / duration) : 1.0;
		}
	}

	namespace Timing
	{
		constexpr double Progress(const double elapsed, const double duration) noexcept
		{
			return (elapsed < 0.0) ? 0.0 : detail::ProgressAfterStart(elapsed, duration);
		}

		constexpr double Progress(const Duration elapsed, const Duration duration) noexcept
		{
			return Progress(elapsed.count(), duration.count());
		}

		constexpr double Progress(const Concept::FloatingPoint auto elapsedSec, const Duration duration) noexcept
		{
			return Progress(static_cast<double>(elapsedSec), duration.count());
		}

		constexpr double FadeInOut(const double elapsed, const double duration, const double fadeIn, const double fadeOut) noexcept
		{
			if ((elapsed < 0.0) || (duration <= elapsed))
			{
				return 0.0;
			}

			return Min(detail::ProgressAfterStart(elapsed, fadeIn), detail::ProgressAfterStart((duration - elapsed), fadeOut));
		}

		constexpr double FadeInOut(const Duration elapsed, const Duration duration, const Duration fadeIn, const Duration fadeOut) noexcept
		{
			return FadeInOut(elapsed.count(), duration.count(), fadeIn.count(), fadeOut.count());
		}

		constexpr double FadeInOut(const Concept::FloatingPoint auto elapsedSec, const Duration duration, const Duration fadeIn, const Duration fadeOut) noexcept
		{
			return FadeInOut(static_cast<double>(elapsedSec), duration.count(), fadeIn.count(), fadeOut.count());
		}
	}
}
