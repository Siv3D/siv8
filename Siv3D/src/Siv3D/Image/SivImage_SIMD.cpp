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

# include <Siv3D/Image.hpp>
# include <Siv3D/CPUInfo.hpp>
# include <Siv3D/SIMD.hpp>
# include "ImageAlpha.hpp"

// Keep ISA selection local to this implementation file.
# if SIV3D_INTRINSIC(SSE) && (defined(__clang__) || defined(__GNUC__))
# define SIV3D_IMAGE_TARGET_AVX2 __attribute__((target("avx2")))
# else
# define SIV3D_IMAGE_TARGET_AVX2
# endif

namespace s3d
{
	namespace
	{
		// ビューの先頭や各行のアラインメントは保証されないので、整列を要求しない処理だけを使う。
		template <auto Convert>
		static void ConvertView(const MutableImageView view) noexcept
		{
			if (view.isEmpty())
			{
				return;
			}

			if (view.bytesPerRow() == (view.width() * sizeof(Color)))
			{
				Convert(view.data(), view.pixelCount());
				return;
			}

			for (int32 y = 0; y < view.height(); ++y)
			{
				const auto row = view.row(y);
				Convert(row.data(), row.size());
			}
		}

		////////////////////////////////////////////////////////////////
		//
		//	PremultiplyAlpha_*
		//
		////////////////////////////////////////////////////////////////

		static void PremultiplyAlpha_plain(Color* pixels, const size_t pixelCount)
		{
			Color* p = pixels;
			const Color* const pEnd = (pixels + pixelCount);

			while (p != pEnd)
			{
				const uint32 a = p->a;
				p->r = Color::Div255Round(static_cast<uint32>(p->r) * a);
				p->g = Color::Div255Round(static_cast<uint32>(p->g) * a);
				p->b = Color::Div255Round(static_cast<uint32>(p->b) * a);
				++p;
			}
		}

		////////////////////////////////////////////////////////////////
		//
		//	https://github.com/Wizermil/premultiply_alpha
		//
		//	Copyright (c) 2019 Mathieu Garaud
		//
		//	Permission is hereby granted, free of charge, to any person obtaining a copy
		//	of this software and associated documentation files (the "Software"), to deal
		//	in the Software without restriction, including without limitation the rights
		//	to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
		//	copies of the Software, and to permit persons to whom the Software is
		//	furnished to do so, subject to the following conditions:
		//
		//	The above copyright notice and this permission notice shall be included in all
		//	copies or substantial portions of the Software.
		//
		//	THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
		//	IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
		//	FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
		//	AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
		//	LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
		//	OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
		//	SOFTWARE.

	# if SIV3D_INTRINSIC(SSE)

		static void PremultiplyAlpha_SSE41(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = (pixelCount / 8);
			uint32* p = reinterpret_cast<uint32*>(pixels);

			const __m128i mask_ff00 = _mm_set1_epi16(static_cast<int16>(0xFF00));
			const __m128i div255_bias = _mm_set1_epi16(128);
			const __m128i div255_mul = _mm_set1_epi16(257);

			for (__m128i* ptr = reinterpret_cast<__m128i*>(p), *end = (ptr + loopCount * 2); ptr != end; ptr += 2)
			{
				// load data and split channels:
				__m128i abgr = _mm_load_si128(ptr);
				__m128i ABGR = _mm_load_si128(ptr + 1);

				__m128i __ab = _mm_srli_epi32(abgr, 16);
				__m128i GR__ = _mm_slli_epi32(ABGR, 16);

				__m128i ABab = _mm_blend_epi16(ABGR, __ab, 0x55);
				__m128i GRgr = _mm_blend_epi16(GR__, abgr, 0x55);

				__m128i A_a_ = _mm_and_si128(ABab, mask_ff00);
				__m128i G_g_ = _mm_and_si128(GRgr, mask_ff00);
				__m128i R_r_ = _mm_slli_epi16(GRgr, 8);
				__m128i B_b_ = _mm_slli_epi16(ABab, 8);

				G_g_ = _mm_mulhi_epu16(G_g_, A_a_);
				G_g_ = _mm_add_epi16(G_g_, div255_bias);
				G_g_ = _mm_mulhi_epu16(G_g_, div255_mul);
				G_g_ = _mm_slli_epi16(G_g_, 8);

				__m128i _R_r = _mm_mulhi_epu16(R_r_, A_a_);
				_R_r = _mm_add_epi16(_R_r, div255_bias);
				_R_r = _mm_mulhi_epu16(_R_r, div255_mul);

				__m128i _B_b = _mm_mulhi_epu16(B_b_, A_a_);
				_B_b = _mm_add_epi16(_B_b, div255_bias);
				_B_b = _mm_mulhi_epu16(_B_b, div255_mul);

				// re-assemble channels:
				GRgr = _mm_or_si128(_R_r, G_g_);
				ABab = _mm_or_si128(A_a_, _B_b);

				__m128i __GR = _mm_srli_epi32(GRgr, 16);
				__m128i ab__ = _mm_slli_epi32(ABab, 16);

				ABGR = _mm_blend_epi16(ABab, __GR, 0x55);
				abgr = _mm_blend_epi16(ab__, GRgr, 0x55);

				// store result
				_mm_store_si128(ptr, abgr);
				_mm_store_si128(ptr + 1, ABGR);
			}

			PremultiplyAlpha_plain((pixels + loopCount * 8), (pixelCount % 8));
		}

		SIV3D_IMAGE_TARGET_AVX2 static void PremultiplyAlpha_AVX2(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = (pixelCount / 8);
			uint32* p = reinterpret_cast<uint32*>(pixels);

			const __m256i mask_alpha_color_odd_255 = _mm256_set1_epi32(static_cast<int32>(0xff000000));

			const __m256i div255_bias = _mm256_set1_epi16(128);
			const __m256i div255_mul = _mm256_set1_epi16(257);

			const __m256i mask_shuffle_alpha = _mm256_set_epi32(
				0x0f800f80, 0x0b800b80, 0x07800780, 0x03800380,
				0x0f800f80, 0x0b800b80, 0x07800780, 0x03800380
			);

			const __m256i mask_shuffle_color_odd = _mm256_set_epi32(
				static_cast<int32>(0x80800d80),
				static_cast<int32>(0x80800980),
				static_cast<int32>(0x80800580),
				static_cast<int32>(0x80800180),
				static_cast<int32>(0x80800d80),
				static_cast<int32>(0x80800980),
				static_cast<int32>(0x80800580),
				static_cast<int32>(0x80800180)
			);

			__m256i color, alpha, color_even, color_odd;

			for (__m256i* ptr = reinterpret_cast<__m256i*>(p), *end = (ptr + loopCount); ptr != end; ++ptr)
			{
				color = _mm256_load_si256(ptr);

				alpha = _mm256_shuffle_epi8(color, mask_shuffle_alpha);

				color_even = _mm256_slli_epi16(color, 8);
				color_odd = _mm256_shuffle_epi8(color, mask_shuffle_color_odd);
				color_odd = _mm256_or_si256(color_odd, mask_alpha_color_odd_255);

				// color * alpha
				color_odd = _mm256_mulhi_epu16(color_odd, alpha);
				color_even = _mm256_mulhi_epu16(color_even, alpha);

				// Div255Round:
				//   ((x + 128) * 257) >> 16
				color_odd = _mm256_add_epi16(color_odd, div255_bias);
				color_even = _mm256_add_epi16(color_even, div255_bias);

				color_odd = _mm256_mulhi_epu16(color_odd, div255_mul);
				color_even = _mm256_mulhi_epu16(color_even, div255_mul);

				color = _mm256_or_si256(color_even, _mm256_slli_epi16(color_odd, 8));

				_mm256_store_si256(ptr, color);
			}

			PremultiplyAlpha_plain((pixels + loopCount * 8), (pixelCount % 8));
		}

	# endif

		//
		////////////////////////////////////////////////////////////////

		////////////////////////////////////////////////////////////////
		//
		//	UnpremultiplyAlpha_*
		//
		////////////////////////////////////////////////////////////////

		using detail::ImageAlpha::UnpremultiplyTable;

		static void UnpremultiplyAlpha_plain(Color* pixels, const size_t pixelCount)
		{
			Color* p = pixels;
			const Color* const pEnd = (pixels + pixelCount);

			while (p != pEnd)
			{
				const uint32 a = p->a;

				if (a == 0)
				{
					p->r = p->g = p->b = 0;
				}
				else if (a != 255)
				{
					*p = detail::ImageAlpha::Unpremultiply(*p);
				}

				++p;
			}
		}

	# if SIV3D_INTRINSIC(SSE)

		static void UnpremultiplyAlpha_SSE41(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = (pixelCount / 4);

			uint32* p = reinterpret_cast<uint32*>(pixels);

			const __m128i mask_00ff = _mm_set1_epi32(0x000000FF);
			const __m128i mask_alpha = _mm_set1_epi32(static_cast<int32>(0xFF000000));
			const __m128i bias = _mm_set1_epi32(0x00008000);
			const __m128i max_255 = _mm_set1_epi32(255);

			auto Unpremul4 = [bias, max_255](__m128i c, __m128i invQ16) -> __m128i
			{
				__m128i v = _mm_mullo_epi32(c, invQ16);
				v = _mm_add_epi32(v, bias);
				v = _mm_srli_epi32(v, 16);
				v = _mm_min_epu32(v, max_255);
				return v;
			};

			for (__m128i* ptr = reinterpret_cast<__m128i*>(p), *end = (ptr + loopCount); ptr != end; ++ptr)
			{
				const __m128i color = _mm_load_si128(ptr);

				const __m128i alpha = _mm_and_si128(color, mask_alpha);

				const uint32 a0 = static_cast<uint32>(_mm_extract_epi32(color, 0)) >> 24;
				const uint32 a1 = static_cast<uint32>(_mm_extract_epi32(color, 1)) >> 24;
				const uint32 a2 = static_cast<uint32>(_mm_extract_epi32(color, 2)) >> 24;
				const uint32 a3 = static_cast<uint32>(_mm_extract_epi32(color, 3)) >> 24;

				const __m128i invQ16 = _mm_setr_epi32(
					static_cast<int32>(UnpremultiplyTable[a0]),
					static_cast<int32>(UnpremultiplyTable[a1]),
					static_cast<int32>(UnpremultiplyTable[a2]),
					static_cast<int32>(UnpremultiplyTable[a3])
				);

				__m128i r = _mm_and_si128(color, mask_00ff);
				__m128i g = _mm_and_si128(_mm_srli_epi32(color, 8), mask_00ff);
				__m128i b = _mm_and_si128(_mm_srli_epi32(color, 16), mask_00ff);

				r = Unpremul4(r, invQ16);
				g = Unpremul4(g, invQ16);
				b = Unpremul4(b, invQ16);

				const __m128i result =
					_mm_or_si128(
						_mm_or_si128(
							_mm_or_si128(r, _mm_slli_epi32(g, 8)),
							_mm_slli_epi32(b, 16)
						),
						alpha
					);

				_mm_store_si128(ptr, result);
			}

			UnpremultiplyAlpha_plain((pixels + loopCount * 4), (pixelCount % 4));
		}

		SIV3D_IMAGE_TARGET_AVX2 static void UnpremultiplyAlpha_AVX2(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = (pixelCount / 8);

			uint32* p = reinterpret_cast<uint32*>(pixels);

			const __m256i mask_00ff = _mm256_set1_epi32(0x000000FF);
			const __m256i mask_alpha = _mm256_set1_epi32(static_cast<int32>(0xFF000000));
			const __m256i bias = _mm256_set1_epi32(0x00008000);
			const __m256i max_255 = _mm256_set1_epi32(255);

			auto Unpremul8 = [bias, max_255](__m256i c, __m256i invQ16)
			# if defined(__clang__) || defined(__GNUC__)
				// A lambda does not inherit the enclosing function's target attribute.
				__attribute__((target("avx2")))
			# endif
				-> __m256i
			{
				// c:      0..255
				// invQ16: ceil((255 << 16) / a), or 0 when a == 0
				//
				// Equivalent to plain:
				//   (c * invQ16 + 0x8000) >> 16
				//
				// The maximum product is:
				//   255 * 16711680 + 0x8000 = 4261511168
				// which still fits in uint32.
				__m256i v = _mm256_mullo_epi32(c, invQ16);
				v = _mm256_add_epi32(v, bias);
				v = _mm256_srli_epi32(v, 16);
				v = _mm256_min_epu32(v, max_255);
				return v;
			};

			for (__m256i* ptr = reinterpret_cast<__m256i*>(p), *end = (ptr + loopCount); ptr != end; ++ptr)
			{
				const __m256i color = _mm256_load_si256(ptr);

				const __m256i alpha = _mm256_and_si256(color, mask_alpha);

				// Extract alpha byte from each pixel.
				const uint32 a0 = static_cast<uint32>(_mm256_extract_epi32(color, 0)) >> 24;
				const uint32 a1 = static_cast<uint32>(_mm256_extract_epi32(color, 1)) >> 24;
				const uint32 a2 = static_cast<uint32>(_mm256_extract_epi32(color, 2)) >> 24;
				const uint32 a3 = static_cast<uint32>(_mm256_extract_epi32(color, 3)) >> 24;
				const uint32 a4 = static_cast<uint32>(_mm256_extract_epi32(color, 4)) >> 24;
				const uint32 a5 = static_cast<uint32>(_mm256_extract_epi32(color, 5)) >> 24;
				const uint32 a6 = static_cast<uint32>(_mm256_extract_epi32(color, 6)) >> 24;
				const uint32 a7 = static_cast<uint32>(_mm256_extract_epi32(color, 7)) >> 24;

				const __m256i invQ16 = _mm256_setr_epi32(
					static_cast<int32>(UnpremultiplyTable[a0]),
					static_cast<int32>(UnpremultiplyTable[a1]),
					static_cast<int32>(UnpremultiplyTable[a2]),
					static_cast<int32>(UnpremultiplyTable[a3]),
					static_cast<int32>(UnpremultiplyTable[a4]),
					static_cast<int32>(UnpremultiplyTable[a5]),
					static_cast<int32>(UnpremultiplyTable[a6]),
					static_cast<int32>(UnpremultiplyTable[a7])
				);

				__m256i r = _mm256_and_si256(color, mask_00ff);
				__m256i g = _mm256_and_si256(_mm256_srli_epi32(color, 8), mask_00ff);
				__m256i b = _mm256_and_si256(_mm256_srli_epi32(color, 16), mask_00ff);

				r = Unpremul8(r, invQ16);
				g = Unpremul8(g, invQ16);
				b = Unpremul8(b, invQ16);

				const __m256i result =
					_mm256_or_si256(
						_mm256_or_si256(
							_mm256_or_si256(r, _mm256_slli_epi32(g, 8)),
							_mm256_slli_epi32(b, 16)
						),
						alpha
					);

				_mm256_store_si256(ptr, result);
			}

			UnpremultiplyAlpha_plain((pixels + loopCount * 8), (pixelCount % 8));
		}

	# endif

		////////////////////////////////////////////////////////////////
		//
		//	BGRAtoRGBA_*
		//
		////////////////////////////////////////////////////////////////

		static void BGRAtoRGBA_plain(Color* pixels, const size_t pixelCount)
		{
			Color* p = pixels;
			const Color* const pEnd = (pixels + pixelCount);

			while (p != pEnd)
			{
				const uint8 r = p->r;
				p->r = p->b;
				p->b = r;
				++p;
			}
		}

	# if SIV3D_INTRINSIC(NEON)

		static void BGRAtoRGBA_NEON(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = (pixelCount / 8);
			uint8* ptr = reinterpret_cast<uint8*>(pixels);
			const uint8* const end = reinterpret_cast<const uint8*>(pixels + loopCount * 8);
			
			for (; ptr != end; ptr += (8 * 4))
			{
				uint8x8x4_t bgra = vld4_u8(reinterpret_cast<const uint8*>(ptr));

				uint8x8x4_t rgba;
				rgba.val[0] = bgra.val[2];
				rgba.val[1] = bgra.val[1];
				rgba.val[2] = bgra.val[0];
				rgba.val[3] = bgra.val[3];

				vst4_u8(reinterpret_cast<uint8*>(ptr), rgba);
			}

			BGRAtoRGBA_plain((pixels + loopCount * 8), (pixelCount % 8));
		}
			
	# endif

	# if SIV3D_INTRINSIC(SSE)

		static void BGRAtoRGBA_SSSE3(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = ((pixelCount / 8) * 2);
			const __m128i mask = ::_mm_set_epi8(15, 12, 13, 14, 11, 8, 9, 10, 7, 4, 5, 6, 3, 0, 1, 2);
			
			for (__m128i* ptr = reinterpret_cast<__m128i*>(pixels), *end = (ptr + loopCount); ptr != end; ptr += 2)
			{
				__m128i t1 = ::_mm_load_si128(ptr);
				__m128i t2 = ::_mm_load_si128(ptr + 1);

				t1 = ::_mm_shuffle_epi8(t1, mask);
				t2 = ::_mm_shuffle_epi8(t2, mask);
				
				::_mm_store_si128(ptr, t1);
				::_mm_store_si128(ptr + 1, t2);
			}

			BGRAtoRGBA_plain((pixels + loopCount * 4), (pixelCount % 8));
		}

		SIV3D_IMAGE_TARGET_AVX2 static void BGRAtoRGBA_AVX2(Color* pixels, const size_t pixelCount)
		{
			const size_t loopCount = (pixelCount / 8);
			const __m256i mask = ::_mm256_setr_epi8(
				2, 1, 0, 3, 6, 5, 4, 7, 
				10, 9, 8, 11, 14, 13, 12, 15,
				18, 17, 16, 19, 22, 21, 20, 23,
				26, 25, 24, 27, 30, 29, 28, 31
			);

			for (__m256i* ptr = reinterpret_cast<__m256i*>(pixels), *end = (ptr + loopCount); ptr != end; ++ptr)
			{
				__m256i t = ::_mm256_load_si256(ptr);
				t = ::_mm256_shuffle_epi8(t, mask);
				::_mm256_store_si256(ptr, t);
			}

			BGRAtoRGBA_plain((pixels + loopCount * 8), (pixelCount % 8));
		}

	# endif
	}

	////////////////////////////////////////////////////////////////
	//
	//	premultiplyAlpha
	//
	////////////////////////////////////////////////////////////////

	void Image::premultiplyAlpha([[maybe_unused]] const bool useSIMD)
	{
	# if SIV3D_CPU(X86_64)

		if (useSIMD)
		{
			if (SupportsAVX2())
			{
				return PremultiplyAlpha_AVX2(m_pixels.data(), m_pixels.size());
			}
			else
			{
				return PremultiplyAlpha_SSE41(m_pixels.data(), m_pixels.size());
			}
		}

	# endif

		return PremultiplyAlpha_plain(m_pixels.data(), m_pixels.size());
	}

	void MutableImageView::premultiplyAlpha() const noexcept
	{
		ConvertView<PremultiplyAlpha_plain>(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	unpremultiplyAlpha
	//
	////////////////////////////////////////////////////////////////

	void Image::unpremultiplyAlpha([[maybe_unused]] const bool useSIMD)
	{
	# if SIV3D_CPU(X86_64)

		if (useSIMD)
		{
			if (SupportsAVX2())
			{
				return UnpremultiplyAlpha_AVX2(m_pixels.data(), m_pixels.size());
			}
			else
			{
				return UnpremultiplyAlpha_SSE41(m_pixels.data(), m_pixels.size());
			}
		}

	# endif

		return UnpremultiplyAlpha_plain(m_pixels.data(), m_pixels.size());
	}

	void MutableImageView::unpremultiplyAlpha() const noexcept
	{
		ConvertView<UnpremultiplyAlpha_plain>(*this);
	}

	////////////////////////////////////////////////////////////////
	//
	//	bgraToRGBA
	//
	////////////////////////////////////////////////////////////////

	void Image::bgraToRGBA([[maybe_unused]] const bool useSIMD)
	{
	# if SIV3D_INTRINSIC(SSE)

		if (useSIMD)
		{
			if (SupportsAVX2())
			{
				return BGRAtoRGBA_AVX2(m_pixels.data(), m_pixels.size());
			}
			else
			{
				return BGRAtoRGBA_SSSE3(m_pixels.data(), m_pixels.size());
			}
		}

	# elif SIV3D_INTRINSIC(NEON)

		if (useSIMD)
		{
			return BGRAtoRGBA_NEON(m_pixels.data(), m_pixels.size());
		}
		
	# endif

		return BGRAtoRGBA_plain(m_pixels.data(), m_pixels.size());
	}

	void MutableImageView::bgraToRGBA() const noexcept
	{
		ConvertView<BGRAtoRGBA_plain>(*this);
	}
}

# undef SIV3D_IMAGE_TARGET_AVX2
