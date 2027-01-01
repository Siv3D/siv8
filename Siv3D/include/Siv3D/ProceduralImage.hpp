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
# include "ProceduralImageShapes.hpp"
# include "ProceduralImageFields.hpp"
# include "ProceduralImageLight.hpp"
# include "ProceduralImageGem.hpp"
# include "ColorGradient.hpp"
# include "FunctionRef.hpp"
# include "Image.hpp"
# include "Optional.hpp"
# include "SpriteSheetLayout.hpp"

namespace s3d
{
	/// @brief 粒子、アイテム、UI などに使う透明な画像や連番を CPU で生成します。
	/// @anchor procedural_image
	/// @remark `ProceduralImage::Gem(64)` と `ProceduralImage::v1::Gem(64)` は同じ関数を呼びます。生成方法の版を指定するときは v1 を明記します。
	/// @remark 各素材の size は正方形の一辺（ピクセル）です。無効な寸法では空の Image を返します。
	/// 単体の素材の出力先指定版は長方形にも合わせて伸縮し、ビュー全体を上書きします。空のビューなら false、それ以外は true を返します。
	/// @pre 浮動小数点数には有限値を指定してください。色の各成分は、範囲外の扱いが明記されている場合を除き、0～1 で指定してください。
	/// @remark 色指定はアルファ非乗算、出力は乗算済みです。そのまま Texture や SpriteSheet に渡せます。
	/// seed は素材ごとの局所的な乱数に使い、ゲームの乱数列を進めません。
	/// @remark 連番や複数の絵柄は初期化時にシートの各領域へ直接生成すると、中間画像のコピーや毎フレームの再生成を省けます。
	namespace ProceduralImage::inline v1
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

			/// @brief 穂先の割れとかすれ（0～1）。大きいほど払いの途中から毛筋が目立ちます。
			double dryness = 0.62;

			/// @brief 筆の筋と紙の凹凸を選ぶシード値
			uint64 seed = 0;
		};

		/// @brief 入りに墨が乗り、払いに沿ってかすれる白い筆跡を作ります。
		/// @see @ref procedural_image
		[[nodiscard]]
		Image Brush(int32 size, const BrushOptions& options = {});

		/// @brief ビューに白い筆跡を作ります。横長の領域を使うと長い払いになります。
		/// @see @ref procedural_image
		bool Brush(MutableImageView dst, const BrushOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	Paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 着色した面の質感
		enum class PaintSurface : uint8
		{
			/// @brief 輪郭に沿って光を反射する滑らかな面
			Smooth,

			/// @brief 丸い縁と面の映り込みがある樹脂
			Resin,

			/// @brief 面取りに沿って明暗の帯が曲がる金属
			Metal,
		};

		/// @brief 画像のアルファを使って着色する設定。長さは画像の短辺に対する割合です。
		struct PaintOptions
		{
			/// @brief 塗りの配色。アルファは元の被覆率に掛けます。
			ColorGradient gradient{ { 0, ColorF{ 1 } } };

			/// @brief グラデーションの向き（下向きを 0 として時計回り、ラジアン）
			double gradientAngle = 0.0;

			/// @brief 表面の質感。Metal では短辺が 128 px 未満のとき粒状感を弱めます。
			PaintSurface surface = PaintSurface::Smooth;

			/// @brief 光沢の強さ（0～1）。省略時は Smooth で 0、Resin と Metal で 1。0 を指定すると光沢を消します。
			Optional<double> gloss = unspecified;

			/// @brief 樹脂や金属の面取りの強さ（0～1）。0 では同じ光沢の強さの Smooth と同じ反射になります。
			double bevel = 1.0;

			/// @brief 光沢の光源の方向（上向きを 0 として時計回り、ラジアン）
			double lightAngle = -0.588;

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

			/// @brief 白い縁と影を付けた樹脂のステッカーの設定を返します。
			[[nodiscard]]
			static PaintOptions Sticker();

			/// @brief 金属の縁に明暗の帯が映る金箔の設定を返します。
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
		/// @remark 例: `ProceduralImage::Painted(ProceduralImage::Star(128), ProceduralImage::PaintOptions::Sticker())`
		/// @see Paint()
		[[nodiscard]]
		Image Painted(Image image, const PaintOptions& options);

		////////////////////////////////////////////////////////////////
		//
		//	GenerateSheet
		//
		////////////////////////////////////////////////////////////////

		/// @brief シートに生成するコマの範囲と絵柄の数
		struct SheetRange
		{
			/// @brief 書き込みを始めるコマ番号（左上が 0）
			int32 first = 0;

			/// @brief 全絵柄を合わせたコマ数。省略時は first からシートの末尾まで
			Optional<int32> count = none;

			/// @brief 同じコマ数の連番を作る本数。ParticleFrame2D の variants に対応します。
			int32 variants = 1;
		};

		/// @brief 生成中のコマの位置。1 本の連番が N コマの場合、絵柄ごとに位相と進行度が 0 から始まります。
		struct SheetFrame
		{
			/// @brief 先頭の絵柄を 0 とする連番の番号
			int32 variant;

			/// @brief その連番の先頭を 0 とするコマ番号
			int32 index;

			/// @brief ループ用の位相（index / N）。末尾で先頭と同じ絵を繰り返しません。
			double phase;

			/// @brief 寿命に沿う 1 回の再生用の進行度（index / (N - 1)）。1 コマだけなら 0
			double progress;
		};

		/// @brief 透明な黒で初期化したシートに、指定した関数で絵柄や連番を生成します。
		/// @param layout 全コマの配置
		/// @param generate 各コマにアルファ乗算済みの画像を描く関数
		/// @param range 生成範囲。省略時は全コマを 1 本の連番として扱います。
		/// @return 余白と範囲外が透明なシート。配置や範囲が無効なら空の画像
		/// @see @ref procedural_image_generate_sheet
		[[nodiscard]]
		Image GenerateSheet(const SpriteSheetLayout& layout, FunctionRef<void(MutableImageView, const SheetFrame&)> generate,
			const SheetRange& range = {});

		/// @brief 用意したシートの指定範囲に絵柄や連番を生成します。余白やほかのコマは変更しません。
		/// @anchor procedural_image_generate_sheet
		/// @param dst layout.size() と同じ寸法の出力先
		/// @param layout 全コマの配置
		/// @param generate コマのビューと位置を受け取る関数。絵柄ごとに全コマを続けて、左上から行順に 1 回ずつ呼びます。
		/// @param range シート内に収まる正のコマ数と、それを割り切る正の連番の本数
		/// @return 配置、寸法、範囲が無効なら関数を呼ばず false、それ以外は true
		/// @remark 出力先を消去しません。別の素材と混ぜるときは各コマに直接描くと中間画像のコピーを省けます。
		/// @remark 配置と範囲には呼び出し時の値を使います。SheetFrame への参照は各コマの生成中だけ有効です。
		/// @pre 生成中は出力先の画像を再確保・破棄しないでください。
		bool GenerateSheet(MutableImageView dst, const SpriteSheetLayout& layout, FunctionRef<void(MutableImageView, const SheetFrame&)> generate,
			const SheetRange& range = {});

		////////////////////////////////////////////////////////////////
		//
		//	SmokeSheet, WispSheet, FlameSheet, ShockwaveSheet, LightningSheet, ShardSheet
		//
		////////////////////////////////////////////////////////////////

		/// @brief 煙のループ 1 周分を画像にまとめます。
		/// @anchor procedural_image_sheet
		/// @param layout 全コマの配置。余白は透明な黒になります。
		/// @param options 先頭コマの設定。seed は固定し、phase を 1 周分の等間隔で進めます。
		/// @return 左上から行順に並べた乗算済み画像。配置が無効なら空の画像
		/// @remark 例えば 4 列 3 行なら 12 コマで、先頭と同じ位相の末尾コマを重ねません。
		/// 煙と炎では各コマの初期計算を共有し、同じ位相と寸法で 1 枚ずつ生成したときと同じ画像が得られます。
		/// 複数の素材を混ぜる場合は GenerateSheet() で各コマに直接描けます。
		[[nodiscard]]
		Image SmokeSheet(const SpriteSheetLayout& layout, SmokeOptions options = {});

		/// @brief たなびく筋のループ 1 周分を画像にまとめます。
		/// @see @ref procedural_image_sheet
		[[nodiscard]]
		Image WispSheet(const SpriteSheetLayout& layout, WispOptions options = {});

		/// @brief 炎のループ 1 周分を画像にまとめます。
		/// @remark 例: `SpriteSheet fire{ ProceduralImage::FlameSheet(layout), layout };`
		/// @see @ref procedural_image_sheet
		[[nodiscard]]
		Image FlameSheet(const SpriteSheetLayout& layout, FlameOptions options = {});

		/// @brief 衝撃波の輪が波打つループ 1 周分を画像にまとめます。
		/// @see @ref procedural_image_sheet
		[[nodiscard]]
		Image ShockwaveSheet(const SpriteSheetLayout& layout, ShockwaveOptions options = {});

		/// @brief 稲妻のループ 1 周分を画像にまとめます。
		/// @see @ref procedural_image_sheet
		[[nodiscard]]
		Image LightningSheet(const SpriteSheetLayout& layout, LightningOptions options = {});

		/// @brief 結晶の破片が縦軸まわりに 1 回転する連番を画像にまとめます。
		/// @see @ref procedural_image_sheet
		[[nodiscard]]
		Image ShardSheet(const SpriteSheetLayout& layout, ShardOptions options = {});
	}
}
