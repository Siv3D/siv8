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

# include <algorithm>
# include <cmath>
# include <cstring>
# include <Siv3D/ImageTransform.hpp>
# include <Siv3D/SIMD.hpp>
# include <Siv3D/Utility.hpp>
# include "ImageProcessingCommon.hpp"

namespace s3d::ImageProcessing
{
	namespace
	{
		using detail::ImageProcessing::BorderIndex;
		using detail::ImageProcessing::Overlaps;

		constexpr Color TransparentBlack{ 0, 0 };

		struct SampleAxis
		{
			int32 first;
			int32 second;
			double weight;
		};

		// Reduce coordinates before narrowing. Near a projective horizon even
		// ordinary transforms can map a pixel far outside the source.
		[[nodiscard]]
		SampleAxis ResolveAxis(double p, const int32 n, const ImageBorder border) noexcept
		{
			if ((0.0 <= p) && (p < (n - 1)))
			{
				const int32 i = static_cast<int32>(p);
				return { i, (i + 1), (p - i) };
			}

			if ((border == ImageBorder::Repeat) || (border == ImageBorder::Mirror))
			{
				p = std::fmod(p, (2.0 * n));
			}
			else
			{
				p = std::clamp(p, -1.0, static_cast<double>(n));
			}
			const int32 i = static_cast<int32>(std::floor(p));
			return { BorderIndex(i, n, border), BorderIndex((i + 1), n, border), (p - i) };
		}

		template <bool Premultiplied>
		[[nodiscard]]
		ColorF Sample(const ImageView src, const Vec2 pos, const ImageBorder border) noexcept
		{
			const SampleAxis x = ResolveAxis((pos.x - 0.5), src.width(), border);
			const SampleAxis y = ResolveAxis((pos.y - 0.5), src.height(), border);

			const auto rowColor = [&](const int32 row)
			{
				if (row < 0)
				{
					return ColorF{ 0.0, 0.0 };
				}
				const Color* pixels = src[row];
				const ColorF a = ((x.first < 0) ? TransparentBlack : pixels[x.first]);
				const ColorF b = ((x.second < 0) ? TransparentBlack : pixels[x.second]);
				if constexpr (Premultiplied)
				{
					return a.lerp(b, x.weight);
				}
				else
				{
					return a.premultiplied().lerp(b.premultiplied(), x.weight);
				}
			};

			const ColorF result = rowColor(y.first).lerp(rowColor(y.second), y.weight);
			if constexpr (Premultiplied)
			{
				return result;
			}
			else
			{
				return result.unpremultiplied();
			}
		}

		[[nodiscard]]
		Image MakeImage(const ImageView src, const Size size, auto write)
		{
			if (not src)
			{
				return {};
			}
			Image result{ size };
			if (not write(MutableImageView{ result }))
			{
				return {};
			}
			return result;
		}

		// Mirror, flip or both (180 degrees). For shifted overlaps first
		// move the rectangle into place using the directional row copy.
		template <bool Horizontal, bool Vertical>
		bool Reflect(const ImageView src, const MutableImageView dst) noexcept
		{
			if (not src || (src.size() != dst.size()))
			{
				return false;
			}

			const int32 w = src.width(), h = src.height();
			if (Overlaps(src, dst))
			{
				if (src.data() != dst.data())
				{
					src.overwrite(dst);
				}

				if constexpr (Vertical)
				{
					for (int32 y = 0; y < (h / 2); ++y)
					{
						Color* top = dst[y];
						Color* bottom = dst[h - 1 - y];
						if constexpr (Horizontal)
						{
							std::swap_ranges(top, (top + w), std::make_reverse_iterator(bottom + w));
						}
						else
						{
							std::swap_ranges(top, (top + w), bottom);
						}
					}
				}
				if constexpr (Horizontal)
				{
					const int32 begin = (Vertical ? (h / 2) : 0);
					const int32 end = (Vertical ? ((h + 1) / 2) : h);
					for (int32 y = begin; y < end; ++y)
					{
						std::reverse(dst[y], (dst[y] + w));
					}
				}
				return true;
			}

			for (int32 y = 0; y < h; ++y)
			{
				const Color* in = src[Vertical ? (h - 1 - y) : y];
				if constexpr (Horizontal)
				{
					std::reverse_copy(in, (in + w), dst[y]);
				}
				else
				{
					std::copy_n(in, w, dst[y]);
				}
			}
			return true;
		}

	# if SIV3D_INTRINSIC(SSE) || SIV3D_INTRINSIC(NEON)

		// Each lane holds one RGBA8 pixel. Neither the origin nor the stride
		// of a subview has to be aligned to a vector boundary.
	# if SIV3D_INTRINSIC(SSE)
		using Row4 = __m128;
	# else
		using Row4 = uint32x4_t;
	# endif
		static_assert(sizeof(Row4) == (4 * sizeof(Color)));

		struct Block4
		{
			Row4 row0, row1, row2, row3;
		};

		void StoreBlock(Color* const dst, const size_t stride, const Block4& block) noexcept
		{
			const auto store = [&](const size_t i, const Row4 row)
			{
				std::memcpy((dst + i * stride), &row, sizeof(row));
			};
			store(0, block.row0);
			store(1, block.row1);
			store(2, block.row2);
			store(3, block.row3);
		}

	# endif

		void StoreBlock(Color* const dst, size_t, const Color pixel) noexcept
		{
			*dst = pixel;
		}

		template <bool Clockwise, int32 Side>
		[[nodiscard]]
		auto LoadTurned(const Color* const src, [[maybe_unused]] const size_t stride) noexcept
		{
			if constexpr (Side == 1)
			{
				return *src;
			}
		# if SIV3D_INTRINSIC(SSE) || SIV3D_INTRINSIC(NEON)
			else
			{
				// Reverse the rows before transposing for CW, afterwards for CCW.
				const auto load = [&](const size_t i)
				{
					const Color* row = (src + (Clockwise ? (3 - i) : i) * stride);
					Row4 pixels;
					std::memcpy(&pixels, row, sizeof(pixels));
					return pixels;
				};
			# if SIV3D_INTRINSIC(SSE)
				Block4 b{ load(0), load(1), load(2), load(3) };
				_MM_TRANSPOSE4_PS(b.row0, b.row1, b.row2, b.row3);
			# else
				const auto even = vzipq_u32(load(0), load(2));
				const auto odd = vzipq_u32(load(1), load(3));
				const auto left = vzipq_u32(even.val[0], odd.val[0]);
				const auto right = vzipq_u32(even.val[1], odd.val[1]);
				const Block4 b{ left.val[0], left.val[1], right.val[0], right.val[1] };
			# endif
				return Clockwise ? b : Block4{ b.row3, b.row2, b.row1, b.row0 };
			}
		# endif
		}

		// Work in strips so adjacent writes reuse the same set of source rows.
		template <int32 Strip>
		void VisitTurnBlocks(const Size size, auto turn) noexcept
		{
			for (int32 left = 0; left < size.x; left += Strip)
			{
				const int32 right = Min((left + Strip), size.x);
				int32 y = 0;
			# if SIV3D_INTRINSIC(SSE) || SIV3D_INTRINSIC(NEON)
				for (; (y + 4) <= size.y; y += 4)
				{
					int32 x = left;
					for (; (x + 4) <= right; x += 4)
					{
						turn.template operator()<4>(x, y);
					}
					for (; x < right; ++x)
					{
						for (int32 i = 0; i < 4; ++i)
						{
							turn.template operator()<1>(x, (y + i));
						}
					}
				}
			# endif
				for (; y < size.y; ++y)
				{
					for (int32 x = left; x < right; ++x)
					{
						turn.template operator()<1>(x, y);
					}
				}
			}
		}

		template <bool Clockwise>
		void QuarterTurnInPlace(const MutableImageView image) noexcept
		{
			// For odd sizes include the middle column in the first quadrant.
			// Its three rotations cover the other arms, leaving the center fixed.
			const int32 n = image.width();
			const size_t stride = (image.bytesPerRow() / sizeof(Color));
			// Four quadrants compete for cache lines, especially at power-of-two strides.
			constexpr int32 Strip = ((SIV3D_INTRINSIC(SSE) || SIV3D_INTRINSIC(NEON)) ? 16 : 8);
			VisitTurnBlocks<Strip>({ ((n + 1) / 2), (n / 2) }, [=]<int32 Side>(const int32 x, const int32 y)
			{
				const int32 u = (n - Side - x), v = (n - Side - y);
				Color* const a = (image[y] + x);
				Color* b = (image[u] + y);
				Color* const c = (image[v] + u);
				Color* d = (image[x] + v);
				if constexpr (not Clockwise)
				{
					std::swap(b, d);
				}
				const auto read = [stride](const Color* p) { return LoadTurned<Clockwise, Side>(p, stride); };
				const auto saved = read(a);
				StoreBlock(a, stride, read(b));
				StoreBlock(b, stride, read(c));
				StoreBlock(c, stride, read(d));
				StoreBlock(d, stride, saved);
			});
		}

		template <bool Clockwise>
		void QuarterTurn(ImageView src, const MutableImageView dst)
		{
			if ((src.data() == dst.data()) && (src.size() == dst.size()))
			{
				QuarterTurnInPlace<Clockwise>(dst);
				return;
			}

			Image snapshot;
			if (Overlaps(src, dst))
			{
				src.copyTo(snapshot);
				src = snapshot;
			}

			const size_t srcStride = (src.bytesPerRow() / sizeof(Color));
			const size_t dstStride = (dst.bytesPerRow() / sizeof(Color));
			VisitTurnBlocks<32>(dst.size(), [=]<int32 Side>(const int32 x, const int32 y)
			{
				const int32 sx = (Clockwise ? y : (src.width() - Side - y));
				const int32 sy = (Clockwise ? (src.height() - Side - x) : x);
				StoreBlock((dst[y] + x), dstStride, LoadTurned<Clockwise, Side>((src[sy] + sx), srcStride));
			});
		}

		template <bool Premultiplied, class Matrix>
		void Resample(const ImageView src, const MutableImageView dst, const Matrix& inverse, const ImageBorder border) noexcept
		{
			for (int32 y = 0; y < dst.height(); ++y)
			{
				Color* out = dst[y];
				for (int32 x = 0; x < dst.width(); ++x)
				{
					const Vec2 pos{ (x + 0.5), (y + 0.5) };
					if constexpr (std::is_same_v<Matrix, Mat3x3>)
					{
						if ((inverse._13 * pos.x + inverse._23 * pos.y + inverse._33) == 0.0)
						{
							out[x] = TransparentBlack;
							continue;
						}
					}
					out[x] = Sample<Premultiplied>(src, inverse.transformPoint(pos), border).toColor();
				}
			}
		}

		template <class Matrix>
		bool Warp(ImageView src, const MutableImageView dst, const Matrix& transform,
			const ImageBorder border, const IsAlphaPremultiplied premultiplied)
		{
			if (not src || not dst || (transform.determinant() == 0.0f))
			{
				return false;
			}

			Image snapshot;
			if (Overlaps(src, dst))
			{
				src.copyTo(snapshot);
				src = snapshot;
			}

			const Matrix inverse = transform.inverse();
			if (premultiplied)
			{
				Resample<true>(src, dst, inverse, border);
			}
			else
			{
				Resample<false>(src, dst, inverse, border);
			}
			return true;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	GetPixel, SamplePixel
	//
	////////////////////////////////////////////////////////////////

	Color GetPixel(const ImageView src, const Point pos, const ImageBorder border) noexcept
	{
		if (not src)
		{
			return TransparentBlack;
		}

		const int32 x = BorderIndex(pos.x, src.width(), border);
		const int32 y = BorderIndex(pos.y, src.height(), border);
		return ((x < 0) || (y < 0)) ? TransparentBlack : src[y, x];
	}

	ColorF SamplePixel(const ImageView src, const Vec2 pos, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied) noexcept
	{
		if (not src)
		{
			return TransparentBlack;
		}
		return premultiplied ? Sample<true>(src, pos, border) : Sample<false>(src, pos, border);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Clipped, Padded
	//
	////////////////////////////////////////////////////////////////

	Image Clipped(const ImageView src, const Rect rect, const Color fill)
	{
		return MakeImage(src, rect.size, [&](const MutableImageView dst)
			{
				return Clipped(src, dst, rect.pos, fill);
			});
	}

	bool Clipped(const ImageView src, const MutableImageView dst, const Point origin, const Color fill) noexcept
	{
		if (not src || not dst)
		{
			return false;
		}

		const ImageView part = src.subview(Rect{ origin, dst.size() });
		if (not part)
		{
			dst.fill(fill);
			return true;
		}

		// A nonempty intersection ensures that negating each offset is safe.
		const int32 x = Max(0, -origin.x), y = Max(0, -origin.y);
		part.overwrite(dst, { x, y });
		if (part.size() != dst.size())
		{
			// Only fill the margins, after the copy in case they alias the source.
			const int32 right = (x + part.width()), bottom = (y + part.height());
			dst.subview({ 0, 0, dst.width(), y }).fill(fill);
			dst.subview({ 0, bottom, dst.width(), (dst.height() - bottom) }).fill(fill);
			dst.subview({ 0, y, x, part.height() }).fill(fill);
			dst.subview({ right, y, (dst.width() - right), part.height() }).fill(fill);
		}
		return true;
	}

	Image Padded(const ImageView src, const int32 padding, const Color fill)
	{
		if ((padding < 0) || (((Image::MaxWidth - src.width()) / 2) < padding)
			|| (((Image::MaxHeight - src.height()) / 2) < padding))
		{
			return {};
		}
		return Clipped(src, Rect{ -padding, -padding, (src.width() + 2 * padding), (src.height() + 2 * padding) }, fill);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Mirror, Flip, Rotate90
	//
	////////////////////////////////////////////////////////////////

	Image Mirror(const ImageView src)
	{
		return MakeImage(src, src.size(), [&](const MutableImageView dst) { return Mirror(src, dst); });
	}

	bool Mirror(const ImageView src, const MutableImageView dst) noexcept
	{
		return Reflect<true, false>(src, dst);
	}

	Image Flip(const ImageView src)
	{
		return MakeImage(src, src.size(), [&](const MutableImageView dst) { return Flip(src, dst); });
	}

	bool Flip(const ImageView src, const MutableImageView dst) noexcept
	{
		return Reflect<false, true>(src, dst);
	}

	Image Rotate90(const ImageView src, const int32 turns)
	{
		const Size size = ((turns % 2) ? Size{ src.height(), src.width() } : src.size());
		return MakeImage(src, size, [&](const MutableImageView dst) { return Rotate90(src, dst, turns); });
	}

	bool Rotate90(const ImageView src, const MutableImageView dst, const int32 turns)
	{
		const int32 count = ((turns % 4 + 4) % 4);
		if (not src || ((count % 2) ? Size{ src.height(), src.width() } : src.size()) != dst.size())
		{
			return false;
		}
		if (count == 0)
		{
			src.overwrite(dst);
			return true;
		}
		if (count == 2)
		{
			return Reflect<true, true>(src, dst);
		}

		if (count == 1)
		{
			QuarterTurn<true>(src, dst);
		}
		else
		{
			QuarterTurn<false>(src, dst);
		}
		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	Fit
	//
	////////////////////////////////////////////////////////////////

	Size FitSize(const Size original, const Size bounds) noexcept
	{
		if ((original.x <= 0) || (original.y <= 0) || (bounds.x <= 0) || (bounds.y <= 0))
		{
			return { 0, 0 };
		}

		const int64 scaledHeight = (static_cast<int64>(bounds.x) * original.y);
		const int64 scaledWidth = (static_cast<int64>(bounds.y) * original.x);
		if (scaledHeight <= scaledWidth)
		{
			return { bounds.x, Max(1, static_cast<int32>((scaledHeight + original.x / 2) / original.x)) };
		}
		return { Max(1, static_cast<int32>((scaledWidth + original.y / 2) / original.y)), bounds.y };
	}

	Image Fit(const ImageView src, const Size bounds, const IsAlphaPremultiplied premultiplied)
	{
		return Resize(src, FitSize(src.size(), bounds), premultiplied);
	}

	////////////////////////////////////////////////////////////////
	//
	//	WarpAffine, WarpPerspective, Rotate
	//
	////////////////////////////////////////////////////////////////

	Image WarpAffine(const ImageView src, const Size size, const Mat3x2& transform, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied)
	{
		return MakeImage(src, size, [&](const MutableImageView dst)
			{
				return WarpAffine(src, dst, transform, border, premultiplied);
			});
	}

	bool WarpAffine(const ImageView src, const MutableImageView dst, const Mat3x2& transform, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied)
	{
		return Warp(src, dst, transform, border, premultiplied);
	}

	Image WarpPerspective(const ImageView src, const Size size, const Mat3x3& transform, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied)
	{
		return MakeImage(src, size, [&](const MutableImageView dst)
			{
				return WarpPerspective(src, dst, transform, border, premultiplied);
			});
	}

	bool WarpPerspective(const ImageView src, const MutableImageView dst, const Mat3x3& transform, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied)
	{
		return Warp(src, dst, transform, border, premultiplied);
	}

	Image Rotate(const ImageView src, const double angle, const ImageBorder border, const IsAlphaPremultiplied premultiplied)
	{
		return MakeImage(src, src.size(), [&](const MutableImageView dst)
			{
				return Rotate(src, dst, angle, border, premultiplied);
			});
	}

	bool Rotate(const ImageView src, const MutableImageView dst, const double angle, const ImageBorder border,
		const IsAlphaPremultiplied premultiplied)
	{
		if (src.size() != dst.size())
		{
			return false;
		}
		const Mat3x2 rotation = Mat3x2::Rotate(angle, (Float2{ src.size() } * 0.5f));
		return WarpAffine(src, dst, rotation, border, premultiplied);
	}
}
