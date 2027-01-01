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
# include "Common.hpp"
# include "ImageColor.hpp"
# include "ImageContours.hpp"
# include "ImageFilter.hpp"
# include "ImageMask.hpp"
# include "ImageQuantization.hpp"
# include "ImageTransform.hpp"
# include "ShapeMask.hpp"
# include "SpriteSheetLayout.hpp"

namespace s3d
{
	/// @brief CPU 上で画像全体または矩形領域を生成・加工します。
	/// @anchor image_processing
	/// @remark 左辺値の Image をそのまま渡せます。ビューは独立した画像として扱い、親画像の周囲の画素は参照しません。
	/// @remark 画像のアルファ表現を自動判定しません。既定は乗算済みです。未乗算の画像には IsAlphaPremultiplied::No を指定してください。
	/// @remark RGB は格納値の空間で処理します。sRGB テクスチャ用の符号化は乗算・合成を終えてから行ってください。
	/// @remark 同じ寸法の結果を繰り返し得るには出力先指定版で画像を再利用できます。入力と出力が重なると退避が必要な処理があります。
	/// @see @ref image_paint_alpha "図形を描き込んだ画像の変形・合成と保存"
	namespace ImageProcessing
	{
		/// @brief ミップマップのレベル数を計算します。
		/// @param width 画像の幅（ピクセル）
		/// @param height 画像の高さ（ピクセル）
		/// @return ミップマップのレベル数
		[[nodiscard]]
		constexpr uint8 CalculateMipmapLevel(size_t width, size_t height) noexcept;

		/// @brief 完全なミップマップ列の指定レベルのサイズを計算します。
		/// @param baseSize レベル 0 のサイズ（ピクセル）
		/// @param level ミップレベル（0 が元のサイズ）
		/// @return 各辺を切り捨て半分にし、最低 1 としたサイズ。非正サイズ、列の範囲外のレベルでは { 0, 0 }
		[[nodiscard]]
		constexpr Size CalculateMipmapSize(Size baseSize, uint32 level) noexcept;

		/// @brief Texture に渡せるミップマップ列を作ります。
		/// @param src 乗算済み画像。色空間は変換しません。
		/// @param maxLevels 作成する段数の上限。既定では 1×1 まで
		/// @return レベル 1 から順に縮小した画像。元画像は含みません。作る段がない場合や失敗時は空の配列
		/// @remark 通常のテクスチャは Texture{ image } で自動生成できます。段数を制限したい場合に使います。
		[[nodiscard]]
		Array<Image> GenerateMipmaps(ImageView src, uint32 maxLevels = 32);

		/// @brief スプライトシートの各コマを個別に拡大縮小し、コマ番号を保って配置し直します。
		/// @param src アルファ乗算済みのシート。コマの外の画素は読みません。
		/// @param srcLayout 元の配置
		/// @param dstLayout コマ数が同じ新しい配置。各コマを cellSize に合わせ、余白は透明な黒にします。
		/// @return 新しいシート。入力寸法やコマ数の不一致、無効な配置、処理失敗時は空の画像
		/// @remark 小さく描く素材は事前にコマを縮小するとテクスチャのメモリを減らせますが、大きく描くと細部がぼけます。
		/// 既存のコマの寸法を保ち、余白だけを追加することもできます。
		[[nodiscard]]
		Image ResizeSpriteSheet(ImageView src, const SpriteSheetLayout& srcLayout, const SpriteSheetLayout& dstLayout);

		/// @brief 透明な余白を持つ等寸シートの各コマを独立して縮小し、隣のコマの色が混ざるのを防ぎます。
		/// @param src 乗算済みのシート。各コマの外の画素は読みません。
		/// @param layout 元の配置。シートは layout.size() と同じサイズにします。
		/// @param maxLevels 作成する段数の上限
		/// @return レベル 1 からの列。寸法不一致、作れる段がない場合や失敗時は空の配列
		/// @remark コマの幅・高さと余白をすべて整数のまま半減でき、余白が 1 ピクセル以上残る段まで作ります。
		/// 例えば 64×64 で余白が 4 のときは 2 段です。各段の余白は透明な黒です。
		[[nodiscard]]
		Array<Image> GenerateMipmaps(ImageView src, SpriteSheetLayout layout, uint32 maxLevels = 32);

		/// @brief ビューの各画素に生成した色をそのまま書き込みます。空なら何もしません。
		/// @param dst 出力先
		/// @param generator 局所座標 (int32 x, int32 y) または Point を受け取るか、引数なしで Color を返す関数
		/// @see @ref image_generator "画素の生成順序と座標"
		template <class F>
		void Generate(MutableImageView dst, F&& generator);

		/// @brief ビュー内の正規化した画素中心から色を生成します。空なら何もしません。
		/// @param dst 出力先
		/// @param generator ((x + 0.5) / 幅, (y + 0.5) / 高さ) を 2 つの double または Vec2 で受け取り、Color を返す関数
		/// @remark 左上から行単位に生成し、アルファ乗算を行わずに格納します。
		template <class F>
		void Generate0_1(MutableImageView dst, F&& generator);

		/// @brief 正規化した画素中心から濃淡などを生成し、既存のグリッドに書き込みます。空なら何もしません。
		/// @param dst 出力先。寸法は変わりません。
		/// @param generator ビュー版と同じ座標を受け取り、数値を返す関数。戻り値を float に変換し、範囲は制限しません。
		/// @remark 同じ濃淡に複数の配色を適用するときは、ここで一度生成して Colorize() で使い回せます。
		template <class F>
		void Generate0_1(Grid<float>& dst, F&& generator);

		/// @brief 乗算済み画像を拡大縮小します。ビュー版 Resize() と同じく、空の入力または無効な寸法では空の画像を返します。
		[[nodiscard]]
		Image Resize(const Image& src, const Size& size);
	}
}

# include "detail/ImageProcessing.ipp"
