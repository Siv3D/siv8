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
# include "Image.hpp"
# include "ColorGradient.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	/// @brief マスクや配色に使う 8 ビット値。格納値をそのまま読み、アルファの除算は行いません。
	enum class ImageChannel : uint8
	{
		Alpha,
		Red,
		Green,
		Blue,

		/// @brief Color::grayscale8() による濃淡
		Grayscale,
	};

	namespace ImageProcessing
	{
		////////////////////////////////////////////////////////////////
		//
		//	WhiteMask, ExtractChannel
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定成分を被覆率とする白いマスクを作ります。
		/// @anchor image_mask
		/// @param src 入力画像またはビュー
		/// @param dst 同じサイズの出力先。入出力が重なっていても元の画素から処理します。
		/// @param channel 参照する成分。濃淡画像から作るには ImageChannel::Grayscale を指定します。
		/// @return 成功した場合 true。空またはサイズ不一致なら書き込まず false
		/// @remark 被覆率を RGBA の全成分に格納するので、すでにアルファ乗算済みです。
		bool WhiteMask(ImageView src, MutableImageView dst, ImageChannel channel = ImageChannel::Alpha);

		/// @brief 白い乗算済みマスクを作ります。入力が空なら空の画像を返します。
		/// @see @ref image_mask
		[[nodiscard]]
		Image WhiteMask(ImageView src, ImageChannel channel = ImageChannel::Alpha);

		/// @brief 指定成分を 0～1 の値にして取り出します。出力先は入力と同じサイズに変更されます。
		void ExtractChannel(ImageView src, Grid<float>& dst, ImageChannel channel = ImageChannel::Alpha);

		/// @brief 指定成分を 0～1 の値にして取り出します。入力が空なら空のグリッドを返します。
		[[nodiscard]]
		Grid<float> ExtractChannel(ImageView src, ImageChannel channel = ImageChannel::Alpha);

		////////////////////////////////////////////////////////////////
		//
		//	MultiplyAlpha, ReplaceAlpha, Tint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力のアルファに、マスクの指定成分を 255 で割った値を掛けます。
		/// @anchor image_apply_mask
		/// @param src 入力画像
		/// @param dst 出力先。元の画像を変更するには src と同じ画像を指定します。
		/// @param mask 入力と同じサイズのマスク
		/// @param channel マスクから読み取る成分
		/// @param premultiplied 入出力がアルファ乗算済みか。乗算済みなら RGB も同じ比率で変更します。
		/// @return 成功した場合 true。空またはサイズ不一致なら書き込まず false。部分的な重複も可能です。
		bool MultiplyAlpha(ImageView src, MutableImageView dst, ImageView mask, ImageChannel channel = ImageChannel::Alpha,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief アルファにマスクを掛けた画像を作ります。空またはサイズ不一致なら空の画像を返します。
		/// @see @ref image_apply_mask
		[[nodiscard]]
		Image MultiplyAlpha(ImageView src, ImageView mask, ImageChannel channel = ImageChannel::Alpha,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief アルファをマスクの指定成分に置き換えます。乗算済みで元のアルファが 0 の画素の RGB は黒になります。
		/// @see @ref image_apply_mask
		bool ReplaceAlpha(ImageView src, MutableImageView dst, ImageView mask, ImageChannel channel = ImageChannel::Alpha,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief アルファを置き換えた画像を作ります。空またはサイズ不一致なら空の画像を返します。
		/// @see @ref image_apply_mask
		[[nodiscard]]
		Image ReplaceAlpha(ImageView src, ImageView mask, ImageChannel channel = ImageChannel::Alpha,
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 各成分に指定色の対応する成分を 255 で割った値を掛けます。
		/// @param tint アルファ未乗算の色。白いマスクを色付けしたり、白のアルファだけで不透明度を変えたりできます。
		/// @param premultiplied 入出力がアルファ乗算済みか。乗算済みなら RGB にも指定色のアルファが掛かります。
		/// @return 成功した場合 true。空またはサイズ不一致なら書き込まず false
		bool Tint(ImageView src, MutableImageView dst, Color tint, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 指定色で色付けした画像を作ります。入力が空なら空の画像を返します。
		[[nodiscard]]
		Image Tint(ImageView src, Color tint, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		////////////////////////////////////////////////////////////////
		//
		//	Colorize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定成分をグラデーション上の位置に変換し、色とアルファを設定します。
		/// @anchor image_colorize
		/// @param gradient 位置 0～1 に対する配色。元のアルファを掛けず、配色が指定するアルファを使います。
		/// @param channel 位置に使う成分。ExtractChannel() と同じ 0～1 の値を使います。
		/// @param output 出力色にアルファを乗算するか
		/// @return 成功した場合 true。空またはサイズ不一致なら書き込まず false
		bool Colorize(ImageView src, MutableImageView dst, const ColorGradient& gradient,
			ImageChannel channel = ImageChannel::Grayscale, PremultiplyAlpha output = PremultiplyAlpha::Yes);

		/// @brief 指定成分に応じて配色した画像を作ります。入力が空なら空の画像を返します。
		/// @see @ref image_colorize
		[[nodiscard]]
		Image Colorize(ImageView src, const ColorGradient& gradient,
			ImageChannel channel = ImageChannel::Grayscale, PremultiplyAlpha output = PremultiplyAlpha::Yes);

		/// @brief 浮動小数点の濃淡をグラデーション上の位置として配色します。範囲外は端の色を使用します。
		/// @see @ref image_colorize
		bool Colorize(const Grid<float>& src, MutableImageView dst, const ColorGradient& gradient,
			PremultiplyAlpha output = PremultiplyAlpha::Yes);

		/// @brief 浮動小数点の濃淡から画像を作ります。空または画像にできないサイズなら空の画像を返します。
		/// @see @ref image_colorize
		[[nodiscard]]
		Image Colorize(const Grid<float>& src, const ColorGradient& gradient, PremultiplyAlpha output = PremultiplyAlpha::Yes);

		////////////////////////////////////////////////////////////////
		//
		//	SourceOver, AlphaBounds, Trimmed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 入力を出力先の手前に合成し、アルファも更新します。
		/// @param src 前景。完全な透明は背景を変更しません。
		/// @param dst 背景。重なる領域でも合成前の前景を使います。
		/// @param pos 出力先での前景左上の位置。出力先の外は無視します。
		/// @param premultiplied 前景・背景に共通のアルファ表現。乗算済みなら Yes、未乗算なら No（ImagePixel::SourceOverStraightDst() と同じ）です。
		/// @see @ref image_paint_alpha "図形を paint() した画像を合成するとき"
		void SourceOver(ImageView src, MutableImageView dst, Point pos = { 0, 0 },
			IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) noexcept;

		/// @brief アルファが threshold 以上の画素をすべて含む最小の矩形を局所座標で返します。
		/// @return 該当画素がなければ none。切り詰めた素材の原点は元の原点から矩形の pos を引いた位置です。
		[[nodiscard]]
		Optional<Rect> AlphaBounds(ImageView src, uint8 threshold = 1) noexcept;

		/// @brief AlphaBounds() の範囲をコピーします。該当画素がなければ空の画像を返します。
		[[nodiscard]]
		Image Trimmed(ImageView src, uint8 threshold = 1);
	}
}
