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
# include <random>
# include <Siv3D/ProceduralImage.hpp>
# include <Siv3D/Vector4D.hpp>

namespace s3d::ProceduralImage::inline v1::Field
{
	inline constexpr int32 Resolution = 256;
	inline constexpr int32 Steps = 96;

	// 循環の前後で同じ時刻を参照するよう、ステップ内の位置を float の精度にそろえる。
	struct Time
	{
		int32 index;
		float fraction;

		explicit Time(const double phase) noexcept
		{
			const double t = (std::round((phase - std::floor(phase)) * Steps * 0x1p24) * 0x1p-24);
			index = (static_cast<int32>(t) % Steps);
			fraction = static_cast<float>(t - std::floor(t));
		}

		[[nodiscard]]
		int32 at(const int32 offset) const noexcept
		{
			return ((index + offset + Steps) % Steps);
		}
	};

	[[nodiscard]]
	std::mt19937 MakeRNG(uint64 seed);

	template <class Options, class Draw = bool (*)(MutableImageView, const Options&)>
	[[nodiscard]]
	Image MakeSheet(const SpriteSheetLayout& layout, Options& options, Draw draw)
	{
		const double start = (options.phase - std::floor(options.phase));
		return GenerateSheet(layout, [&](const MutableImageView cell, const SheetFrame& frame)
		{
			options.phase = (start + frame.phase);
			draw(cell, options);
		});
	}

	// 格子の外は透明。幅が 1 画素に満たないときも覆う面積を保つ。
	class Resampler
	{
	public:

		void resize(Size dstSize);

		void flame(const Float4* src, MutableImageView dst, double width, double bend);

		void smoke(const uint16* src, float* dst) const;

	private:

		struct Span
		{
			int32 first;
			int32 last;
			float left;
			float right;
			float step;
		};

		[[nodiscard]]
		static Span GetSpan(double start, double length) noexcept;

		template <class Pixel, class Read>
		[[nodiscard]]
		static Pixel Filter(const Span& span, Read read) noexcept
		{
			Pixel result = (read(span.first) * span.left);
			if (span.first != span.last)
			{
				for (int32 i = (span.first + 1); i < span.last; ++i)
				{
					result += (read(i) * span.step);
				}
				result += (read(span.last) * span.right);
			}
			return result;
		}

		Array<Span> m_x, m_y;
		Array<Float4> m_row;
	};
}
