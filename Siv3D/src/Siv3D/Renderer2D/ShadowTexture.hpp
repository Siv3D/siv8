//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# pragma once
# include <algorithm>
# include <Siv3D/Image.hpp>
# include <Siv3D/Utility.hpp>

namespace s3d::ShadowTexture
{
	inline constexpr int32 Width = 320;
	inline constexpr int32 Height = 256;

	// Mirror one quadrant per corner. Distances are in units of sigma (blur / 6).
	inline constexpr int32 Side = 32;
	inline constexpr int32 Guard = 8;
	inline constexpr int32 Last = 33;

	struct Region
	{
		int32 x, y;
		int32 guard, side;
	};

	// Six 48x48 tiles followed by four rows of seven 44x44 tiles.
	// Tighter corner profiles need wider guards for extrapolated samples.
	[[nodiscard]]
	constexpr Region Layout(const int32 tile) noexcept
	{
		constexpr int32 FirstPitch = (Side + 2 * Guard);
		if (tile < 6)
		{
			return { (tile * FirstPitch), 0, Guard, Side };
		}

		constexpr int32 Pitch = 44;
		const int32 guard = ((tile < 15) ? 8 : (tile < 25) ? 6 : 5);
		const int32 x = (((tile - 6) % 7) * Pitch);
		const int32 y = (FirstPitch + ((tile - 6) / 7) * Pitch);
		return { x, y, guard, (Pitch - 2 * guard) };
	}

	[[nodiscard]]
	constexpr float Radius(const int32 tile) noexcept
	{
		return ((tile <= 24) ? (tile * 0.25f) : (6.0f + (tile - 24) / 3.0f));
	}

	[[nodiscard]]
	constexpr int32 Tile(const float radius) noexcept
	{
		return ((radius <= 6.0f) ? static_cast<int32>(radius * 4 + 0.5f)
			: (24 + static_cast<int32>((radius - 6.0f) * 3 + 0.5f)));
	}

	// Start 3 sigma outside and end at least 1.5 sigma past the tangent.
	template <Concept::FloatingPoint Float>
	[[nodiscard]]
	constexpr Float Span(const Float radius) noexcept
	{
		return Max(Float{ 6 }, (radius + Float{ 4.5 }));
	}

	// The bottom strip stores disk profiles, the hard/soft edge blend,
	// a small disk, and two orientations of the reference arc.
	inline constexpr int32 CircleY = 224;
	inline constexpr int32 CircleWidth = 64;
	inline constexpr int32 CircleHeight = (Height - CircleY);
	inline constexpr int32 EdgeX = 92;
	inline constexpr int32 EdgeRow = 21;
	inline constexpr float EdgeStep = 0.3f;

	namespace Arc
	{
		inline constexpr int32 DotX = 96;
		inline constexpr int32 DotRow = 7;
		inline constexpr float DotScale = (13.5f / 3.6f);
		inline constexpr int32 InsideRow = 7;
		inline constexpr int32 Start = 128;
		inline constexpr int32 Guard = 12;
		inline constexpr int32 Width = 56;
		inline constexpr int32 Height = CircleHeight;
		inline constexpr float MinU = -5.0f;
		inline constexpr float MaxU = 3.25f;
		inline constexpr float MaxV = 2.75f;
		inline constexpr int32 Row = 28;
		inline constexpr float Radius = (45.0f / (CircleHeight - 1 - Row));
	}

	static_assert((Width * Height * sizeof(Color)) == (320 * 1024));
	static_assert((Layout(Last).y + Layout(Last).side + 2 * Layout(Last).guard) == CircleY);
	static_assert((CircleWidth <= EdgeX) && ((EdgeX + 3) <= Arc::DotX));
	static_assert((Arc::DotX + CircleHeight) <= Arc::Start);
	static_assert((Arc::Start + Arc::Width + 2 * Arc::Guard) <= (Width - CircleHeight));

	// Sample the standard normal CDF from -8 to +8 sigma at 1/64 sigma.
	// The same table also supplies opposite-edge weights for thin shapes.
	class Gaussian
	{
	public:

		Gaussian() noexcept;

		[[nodiscard]]
		double operator ()(const double z) const noexcept
		{
			const double t = std::clamp((z * 64 + 512), 0.0, 1024.0);
			const int32 i = static_cast<int32>(t);
			return (m_table[i] + (t - i) * (m_table[i + 1] - m_table[i]));
		}

	private:

		double m_table[1026];
	};

	[[nodiscard]]
	const Gaussian& GetGaussian() noexcept;

	[[nodiscard]]
	Image Generate();
}
