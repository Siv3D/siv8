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
# include <Siv3D/Colors.hpp>
# include <Siv3D/ImageDither.hpp>
# include <Siv3D/ImageView.hpp>
# include <Siv3D/MutableImageView.hpp>
# include <Siv3D/PredefinedYesNo.hpp>
# include <span>
# include <vector>

namespace s3d::detail::ImageProcessing
{
	[[nodiscard]]
	constexpr bool IsValidDither(const ImageDither dither) noexcept
	{
		return ((dither == ImageDither::None_) || (dither == ImageDither::Ordered) || (dither == ImageDither::FloydSteinberg));
	}

	struct GeneratedPalette
	{
		std::vector<Color> colors;
		bool exact;
	};

	// maxColors は 2～256。完全透明な画素を除いた未乗算 RGB。全画素が透明なら空でも exact になる。
	[[nodiscard]]
	GeneratedPalette GeneratePalette(std::span<const ImageView> images, size_t maxColors, IsAlphaPremultiplied premultiplied);

	// 透過色を含めて 2～256 色を上限とする。複数のビューから 1 つのパレットを作成できる。
	[[nodiscard]]
	std::vector<Color> BuildPalette(std::span<const ImageView> images, size_t maxColors, uint8 alphaThreshold,
		IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No);

	// 指定パレットの探索表と誤差バッファを次の画像にも使う。透過色は最大 1 色。
	class ColorMapper
	{
	public:

		enum class Alpha { TransparentIndex, Ignore };

		explicit ColorMapper(std::span<const Color> palette, Alpha alpha = Alpha::TransparentIndex);

		void map(ImageView src, MutableImageView dst, IsAlphaPremultiplied premultiplied, ImageDither dither);

		[[nodiscard]]
		bool map(ImageView image, std::span<uint8> indices, uint8 alphaThreshold, ImageDither dither,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No);

	private:

		struct Cell
		{
			uint32 offset;
			uint32 count;
		};

		struct ErrorRGB
		{
			int32 r, g, b;
		};

		std::vector<Color> m_palette;
		int32 m_transparent = -1;
		std::vector<Cell> m_cells;
		std::vector<uint8> m_candidates;
		std::vector<ErrorRGB> m_errors;

		template <class Output>
		bool mapImpl(ImageView src, const Output& output, ImageDither dither);

		void prepareCell(Cell& cell, Color color);
		[[nodiscard]] inline uint8 nearest(Color color);
		[[nodiscard]] uint8 ordered(Color color, int32 x, int32 y);
	};

	// 単一画像では、全色が収まれば最初の走査だけでインデックスまで確定する。
	// reserveTransparent は不透明なフレームにも透明色を予約し、背景復元に使う。
	[[nodiscard]]
	std::vector<Color> Quantize(ImageView image, std::span<uint8> indices, size_t maxColors,
		uint8 alphaThreshold, ImageDither dither, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::No,
		bool reserveTransparent = false);
}
