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
# include "ImagePixel.hpp"
# include "MutableImageView.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	class Image;

	////////////////////////////////////////////////////////////////
	//
	//	ImagePaintTarget
	//
	////////////////////////////////////////////////////////////////

	/// @brief 図形の paint 系メソッドで使う描き込み先の画像とアルファ表現
	/// @anchor image_paint_alpha
	/// @remark paint()、paintFrame()、paintArc() などに Image や MutableImageView を直接渡すと、描き込み先をアルファ乗算済みとして扱います。
	/// 描画色は常に未乗算で指定します。Source Over 合成でアルファも更新し、描き込み先と同じ表現で格納します。
	/// 透明な画像に不透明な色で描いても、アンチエイリアスによって輪郭に半透明の画素が生じることがあります。
	/// @remark 画像全体を指定した場合も MutableImageView を保持します。元画像のサイズ変更・代入・swap・ムーブ後は描き込み先を作り直してください。
	/// 使用中は元画像が必要です。画素の変換や Image への設定の記録は行いません。
	/// 描き込み先の左上が原点です。範囲外には描画しません。空の描き込み先では何もしません。
	/// @par 乗算済みの画像に描く場合
	/// 透明な黒から作った画像や既定の設定で読み込んだ PNG に描き、標準の 2D 描画用のテクスチャや
	/// ImageProcessing::WarpAffine()、ImageProcessing::SourceOver() にそのまま渡せます。再度のアルファ乗算は不要です。
	/// @code
	/// Image sheet{ 192, 96, Color{ 0, 0 } };
	/// Circle{ 48, 48, 36 }.paint(sheet(96, 0, 96, 96), Color{ 255, 128 }); // 右のコマに描く
	/// const Texture texture{ sheet };
	/// @endcode
	/// @par 未乗算の画像に描く場合
	/// 描き込み先に IsAlphaPremultiplied::No を指定します。未乗算のまま変形・合成・保存する場合も同じ指定を使い、合成先も未乗算にそろえます。
	/// 標準の 2D 描画用のテクスチャにする場合は、すべて描き終えてから Image::premultiplyAlpha() を 1 回だけ呼びます。
	/// @code
	/// Image png{ 96, 96, Color{ 0, 0 } };
	/// Circle{ 48, 48, 36 }.paint({ png, IsAlphaPremultiplied::No }, Color{ 255, 128 });
	/// const ImagePaintTarget dst{ png, IsAlphaPremultiplied::No };
	/// Line{ 24, 48, 72, 48 }.paint(dst, 6, Palette::Orange);
	/// Circle{ 48, 48, 36 }.paintFrame(dst, 3, Palette::White);
	/// png.save(U"badge.png", IsAlphaPremultiplied::No);
	/// @endcode
	/// @see @ref image_overwrite_alpha "overwrite() などの上書きで指定する色"
	class ImagePaintTarget
	{
	public:

		/// @brief 左辺値の画像全体を参照するビューを描き込み先にします。
		/// @param image 描き込み先の画像
		/// @param premultiplied 画像の現在のアルファ表現。乗算済みなら Yes、未乗算なら No
		[[nodiscard]]
		ImagePaintTarget(Image& image SIV3D_LIFETIMEBOUND, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) noexcept;

		/// @brief ビューの領域を描き込み先にします。
		/// @param view 描き込み先のビュー
		/// @param premultiplied 画像の現在のアルファ表現。乗算済みなら Yes、未乗算なら No
		[[nodiscard]]
		constexpr ImagePaintTarget(MutableImageView view, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) noexcept;

		/// @brief 描き込み先のビューを返します。
		[[nodiscard]]
		constexpr MutableImageView view() const noexcept;

		/// @brief 描き込み先をアルファ乗算済みとして扱うかを返します。
		[[nodiscard]]
		constexpr IsAlphaPremultiplied isAlphaPremultiplied() const noexcept;

		/// @brief ImageDraw や ImagePixel で同じ合成を行うための合成方式を返します。
		[[nodiscard]]
		constexpr ImagePixel::BlendMode blendMode() const noexcept;

	private:

		MutableImageView m_view;

		IsAlphaPremultiplied m_premultiplied;
	};
}

# include "detail/ImagePaintTarget.ipp"
