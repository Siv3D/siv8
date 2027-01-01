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
# include <memory>
# include <span>
# include "Image.hpp"
# include "ImageDither.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PaletteMapper
	//
	////////////////////////////////////////////////////////////////

	/// @brief 同じパレットを繰り返し適用するための変換器
	/// @remark パレットをコピーし、色の探索表とディザリング用の作業領域を再利用します。
	/// apply() ごとに誤差をリセットします。同一の変換器を複数のスレッドから同時に使用できません。
	/// @see ImageProcessing::ApplyPalette()
	class PaletteMapper
	{
	public:

		/// @brief 空の変換器を作成します。
		[[nodiscard]]
		PaletteMapper() noexcept;

		/// @brief 指定したパレットで変換器を作成します。色数が範囲外なら空の変換器になります。
		/// @param palette 1～256 色の未乗算 RGB。各色のアルファ値は無視します。
		[[nodiscard]]
		explicit PaletteMapper(std::span<const Color> palette);

		PaletteMapper(const PaletteMapper&) = delete;

		PaletteMapper(PaletteMapper&&) noexcept;

		~PaletteMapper();

		PaletteMapper& operator =(const PaletteMapper&) = delete;

		PaletteMapper& operator =(PaletteMapper&&) noexcept;

		/// @brief パレットが設定されていないかを返します。
		[[nodiscard]]
		bool isEmpty() const noexcept;

		/// @brief パレットを適用し、元のアルファ値を保った画像を返します。
		/// @return 変換後の画像。変換器や入力が空、または引数が無効なら空の画像
		/// @see @ref image_quantization
		[[nodiscard]]
		Image apply(ImageView src, ImageDither dither = ImageDither::None_,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief パレットを適用した画像を dst に書き込みます。
		/// @return 書き込めた場合は true。空の変換器や無効な入力では書き込まず false
		/// @see @ref image_quantization
		bool apply(ImageView src, MutableImageView dst, ImageDither dither = ImageDither::None_,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

	private:

		class Impl;

		std::unique_ptr<Impl> pImpl;
	};
}
