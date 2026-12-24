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
# include "AnimatedImageOutput.hpp"
# include "../Image/ImageAlpha.hpp"

namespace s3d::detail::Animation
{
	// 未乗算 RGBA を矩形ごとに上書きし、前のフレームを背景に残す形式で共有する。
	class FrameCanvas
	{
	public:

		enum class Layout : uint8
		{
			Full,
			Difference,
			EvenOrigin,
		};

		struct Region
		{
			Rect rect;
			const Color* pixels;
			size_t strideBytes;
		};

		void init(const Size size, const IsAlphaPremultiplied premultiplied, const Layout layout, const bool streaming)
		{
			m_premultiplied = premultiplied;
			m_layout = layout;
			// 未乗算の一括保存では入力画像を直接比較できる。全面出力では前の画像を参照しない。
			if (premultiplied || (streaming && (layout != Layout::Full)))
			{
				m_pixels = std::make_unique_for_overwrite<Color[]>(static_cast<size_t>(size.x) * size.y);
			}
		}

		[[nodiscard]]
		Region prepare(const ImageView image)
		{
			const Size size = image.size();
			Rect rect{ size };
			if (m_previous)
			{
				const bool contiguous = (image.bytesPerRow() == (size.x * sizeof(Color)));
				rect = FrameBounds(size, [&](const int32 i)
				{
					const Color input = (contiguous ? image.data()[i] : image[i / size.x, i % size.x]);
					return (straight(input) != m_previous[i]);
				});

				if (m_layout == Layout::EvenOrigin)
				{
					// WebP は左上座標を 2 ピクセル単位で記録する。右端・下端は動かさない。
					rect.w += (rect.x & 1);
					rect.h += (rect.y & 1);
					rect.x &= ~1;
					rect.y &= ~1;
				}
			}

			const Color* pixels = image.data();
			size_t stride = image.bytesPerRow();
			if (m_pixels)
			{
				for (int32 y = rect.y; y < (rect.y + rect.h); ++y)
				{
					const Color* src = (image[y] + rect.x);
					Color* dst = (m_pixels.get() + y * size.x + rect.x);
					if (m_premultiplied)
					{
						std::transform(src, (src + rect.w), dst, [&](const Color c) { return straight(c); });
					}
					else
					{
						std::copy_n(src, rect.w, dst);
					}
				}
				pixels = m_pixels.get();
				stride = (size.x * sizeof(Color));
			}

			if (m_layout != Layout::Full)
			{
				// 差分時の参照先は連続した一括入力または自前のキャンバス。
				m_previous = pixels;
				pixels += (rect.y * size.x + rect.x);
			}
			return { rect, pixels, stride };
		}

		void release() noexcept
		{
			m_pixels.reset();
			m_previous = nullptr;
		}

	private:

		std::unique_ptr<Color[]> m_pixels;
		const Color* m_previous = nullptr;
		Layout m_layout = Layout::Full;
		IsAlphaPremultiplied m_premultiplied = IsAlphaPremultiplied::Yes;

		[[nodiscard]]
		Color straight(const Color c) const noexcept
		{
			return ((m_premultiplied && (c.a != 255)) ? ImageAlpha::Unpremultiply(c) : c);
		}
	};
}
