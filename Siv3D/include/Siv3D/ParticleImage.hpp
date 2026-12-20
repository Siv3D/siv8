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
# include "ParticleImageShapes.hpp"
# include "ParticleImageFields.hpp"
# include "ParticleImageLight.hpp"
# include "ColorGradient.hpp"
# include "Image.hpp"
# include "SpriteSheetLayout.hpp"

namespace s3d
{
	/// @brief 粒子や装飾に使う透明な画像を CPU で生成します。
	/// @anchor particle_image
	/// @remark 各素材の size は正方形の一辺（ピクセル）です。無効な寸法では空の Image を返します。
	/// 出力先指定版は長方形にも合わせて伸縮し、ビュー全体を上書きします。空のビューなら false、それ以外は true を返します。
	/// @remark 浮動小数点数は有限値、色の各成分は 0～1 を指定します。
	/// 色指定はアルファ非乗算、出力は乗算済みです。そのまま Texture や SpriteSheet に渡せます。
	/// seed は素材ごとの局所的な乱数に使い、ゲームの乱数列を進めません。
	/// @remark 連番や複数の絵柄は初期化時にシートの各領域へ直接生成すると、中間画像のコピーや毎フレームの再生成を省けます。
	namespace ParticleImage
	{
		////////////////////////////////////////////////////////////////
		//
		//	Brush
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左から右へ払う筆跡の設定
		struct BrushOptions
		{
			/// @brief 筆の太さ（0～1）。0 で透明
			double width = 0.55;

			/// @brief 反り（-1～1）。正で中央が上へふくらみます。
			double bend = 0.5;

			/// @brief 右端で筆を細くする強さ（0～1）
			double taper = 0.8;

			/// @brief 穂先の割れとかすれ（0～1）
			double dryness = 0.62;

			/// @brief 筆の筋と紙の凹凸を選ぶシード値
			uint64 seed = 0;
		};

		/// @brief 毛の流れに沿ってかすれる白い筆跡を作ります。
		/// @see @ref particle_image
		[[nodiscard]]
		Image Brush(int32 size, const BrushOptions& options = {});

		/// @brief ビューに白い筆跡を作ります。横長の領域を使うと長い払いになります。
		/// @see @ref particle_image
		bool Brush(MutableImageView dst, const BrushOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	Paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像のアルファを使って着色する設定。長さは画像の短辺に対する割合です。
		struct PaintOptions
		{
			/// @brief 塗りの配色。アルファは元の被覆率に掛けます。
			ColorGradient gradient{ { 0, ColorF{ 1 } } };

			/// @brief グラデーションの向き（下向きを 0 として時計回り、ラジアン）
			double angle = 0.0;

			/// @brief 輪郭に沿う光沢の強さ（0～1）
			double gloss = 0.0;

			/// @brief 明暗の粒状感（0～1）
			double grain = 0.0;

			/// @brief 粒状感のシード値
			uint64 seed = 0;

			/// @brief 外側に広げる縁の太さ（0～0.25）。0 で縁なし
			double outline = 0.0;

			/// @brief 縁の色
			ColorF outlineColor{ 1 };

			/// @brief 影の色。アルファ 0 で影なし
			ColorF shadowColor{ 0, 0 };

			/// @brief 影の移動量（各軸 -1～1）
			Vec2 shadowOffset{ 0, 0 };

			/// @brief 影のぼかし半径（0～0.5）
			double shadowBlur = 0.0;

			/// @brief 白い縁と影を付けた光沢のあるステッカーの設定を返します。
			[[nodiscard]]
			static PaintOptions Sticker();

			/// @brief 明暗の帯を重ねた金箔の設定を返します。
			[[nodiscard]]
			static PaintOptions Gold();
		};

		/// @brief 画像のアルファをマスクにして塗り、縁、影を描き、画像を置き換えます。
		/// @param image 着色する画像。元の RGB は使いません。
		/// @param options 塗りと装飾の設定
		/// @return 空のビューなら false、それ以外は true
		/// @remark 縁はアルファ 128 以上の領域から作り、影は縁を含むマスクの下に敷きます。はみ出した部分は切り取ります。
		/// @remark 光沢・縁・影を使うと作業用の領域が必要です。単色を描画時に乗せるだけなら白い素材を使い回せます。
		bool Paint(MutableImageView image, const PaintOptions& options);

		/// @brief Paint() を適用した画像を返します。一時画像はそのまま再利用します。
		/// @remark 例: `ParticleImage::Painted(ParticleImage::Star(128), ParticleImage::PaintOptions::Sticker())`
		/// @see Paint()
		[[nodiscard]]
		Image Painted(Image image, const PaintOptions& options);

		////////////////////////////////////////////////////////////////
		//
		//	SmokeSheet, FlameSheet, ShockwaveSheet, LightningSheet
		//
		////////////////////////////////////////////////////////////////

		/// @brief 煙のループ 1 周分を画像にまとめます。
		/// @anchor particle_image_sheet
		/// @param layout 全コマの配置。余白は透明な黒になります。
		/// @param options 先頭コマの設定。seed は固定し、phase を 1 周分の等間隔で進めます。
		/// @return 左上から行順に並べた乗算済み画像。配置が無効なら空の画像
		/// @remark 例えば 4 列 3 行なら 12 コマで、先頭と同じ位相の末尾コマを重ねません。
		/// 複数の素材を混ぜる場合は各コマを Smoke() などで直接生成できます。
		[[nodiscard]]
		Image SmokeSheet(const SpriteSheetLayout& layout, SmokeOptions options = {});

		/// @brief 炎のループ 1 周分を画像にまとめます。
		/// @remark 例: `SpriteSheet fire{ ParticleImage::FlameSheet(layout), layout };`
		/// @see @ref particle_image_sheet
		[[nodiscard]]
		Image FlameSheet(const SpriteSheetLayout& layout, FlameOptions options = {});

		/// @brief 衝撃波の輪が波打つループ 1 周分を画像にまとめます。
		/// @see @ref particle_image_sheet
		[[nodiscard]]
		Image ShockwaveSheet(const SpriteSheetLayout& layout, ShockwaveOptions options = {});

		/// @brief 稲妻のループ 1 周分を画像にまとめます。
		/// @see @ref particle_image_sheet
		[[nodiscard]]
		Image LightningSheet(const SpriteSheetLayout& layout, LightningOptions options = {});
	}
}
