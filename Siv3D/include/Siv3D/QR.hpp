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
# include <span>
# include "Common.hpp"
# include "Byte.hpp"
# include "Grid.hpp"
# include "Image.hpp"
# include "SVG.hpp"
# include "StringView.hpp"

namespace s3d
{
	/// @brief QR コードの誤り訂正レベル
	enum class QRErrorCorrection : uint8
	{
		/// @brief L（約 7% のコード語を復元可能）
		Low,

		/// @brief M（約 15%）
		Medium,

		/// @brief Q（約 25%）
		Quartile,

		/// @brief H（約 30%）
		High,
	};

	/// @brief QR コード（モデル 2）の生成と画像化
	namespace QR
	{
		/// @brief 最小のバージョン（21 × 21 セル）
		inline constexpr int32 MinVersion = 1;

		/// @brief 最大のバージョン（177 × 177 セル）
		inline constexpr int32 MaxVersion = 40;

		/// @brief QR コードの生成設定
		/// @remark 指定範囲内でデータが収まる最小のバージョンを使います。一辺は (17 + 4 × バージョン) セルです。
		struct EncodeOptions
		{
			/// @brief 必要な誤り訂正レベル
			QRErrorCorrection errorCorrection = QRErrorCorrection::Low;

			/// @brief 使用するバージョンの下限（1 ～ 40）
			int32 minVersion = MinVersion;

			/// @brief 使用するバージョンの上限（minVersion ～ 40）。下限と同じ値でサイズを固定できます。
			int32 maxVersion = MaxVersion;

			/// @brief マスクパターン。-1 は自動選択、0 ～ 7 は指定したパターン
			/// @remark 固定すると 8 パターンの評価を省けますが、データによっては読み取りにくくなります。
			int32 mask = -1;

			/// @brief バージョンを変えずに誤り訂正レベルを上げられる場合、可能な限り上げるか
			bool boostErrorCorrection = true;
		};

		////////////////////////////////////////////////////////////////
		//
		//	EncodeText, EncodeBinary
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列から QR コードを生成します。
		/// @anchor qr_encode
		/// @param text 文字列。空文字列も有効です。途中に NUL がある場合は `U"A\0B"_sv` のように長さを含めて渡します。
		/// @param options 生成設定
		/// @return 余白を含まない正方形の配列。左上が原点で、`qr[y][x]` が true のセルは黒です。文字列や設定が不正な場合、または容量を超える場合は空の配列
		/// @remark 文字列全体に適用できるモードを数字、英数字（数字・英大文字・空白・`$%*+-./:`）、バイトの順で選びます。
		/// 非 ASCII 文字を含む場合は UTF-8 を明示する ECI 26 を付けます。
		[[nodiscard]]
		Grid<bool> EncodeText(StringView text, const EncodeOptions& options = {});

		/// @brief 文字列から QR コードを生成し、dst の領域を再利用します。
		/// @return 成功した場合 true。失敗した場合は dst を空にして false
		/// @see @ref qr_encode
		bool EncodeText(StringView text, Grid<bool>& dst, const EncodeOptions& options = {});

		/// @brief バイナリデータから QR コードを生成します。
		/// @param data 符号化するバイト列（Blob も渡せます）。空でも有効です。
		/// @param options 生成設定
		/// @return @ref qr_encode と同じ形式の配列。設定が不正な場合、または容量を超える場合は空の配列
		/// @remark 内容にかかわらずバイトモードを使い、文字コードは指定しません。
		[[nodiscard]]
		Grid<bool> EncodeBinary(std::span<const Byte> data, const EncodeOptions& options = {});

		/// @brief バイナリデータから QR コードを生成し、dst の領域を再利用します。
		/// @return 成功した場合 true。失敗した場合は dst を空にして false
		/// @see EncodeBinary()
		bool EncodeBinary(std::span<const Byte> data, Grid<bool>& dst, const EncodeOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	MakeImage
		//
		////////////////////////////////////////////////////////////////

		/// @brief QR コードを白地に黒の画像に変換します。
		/// @anchor qr_image
		/// @param qr 余白を含まない正方形のセル配列（一辺 1 ～ 177）。true が黒です。
		/// @param cellSize 1 セルの一辺のピクセル数（1 以上）
		/// @param borderCells 四辺に付ける白い余白のセル数（0 以上）。読み取りには各辺に 4 セル以上の余白を確保してください。
		/// @return 一辺が `(qr.width() + 2 * borderCells) * cellSize` ピクセルの画像。引数が不正、または Image の寸法の上限を超える場合は空の画像
		[[nodiscard]]
		Image MakeImage(const Grid<bool>& qr, int32 cellSize = 8, int32 borderCells = 4);

		/// @brief QR コードを画像に変換し、dst の領域を再利用します。
		/// @return 成功した場合 true。失敗した場合は dst を空にして false
		/// @see @ref qr_image
		bool MakeImage(const Grid<bool>& qr, Image& dst, int32 cellSize = 8, int32 borderCells = 4);

		/// @brief 文字列から QR コードの画像を直接作成します。
		/// @return `MakeImage(EncodeText(text, options), cellSize, borderCells)` と同じ画像。失敗した場合は空の画像
		/// @remark 同じ内容を異なるサイズや SVG にも出力する場合は EncodeText() の結果を再利用できます。
		/// @code
		/// const Texture texture{ QR::MakeImage(U"https://siv3d.jp/") };
		/// @endcode
		/// @see @ref qr_encode, @ref qr_image
		[[nodiscard]]
		Image MakeImage(StringView text, int32 cellSize = 8, int32 borderCells = 4, const EncodeOptions& options = {});

		/// @brief 文字列から QR コードの画像を直接作成し、dst の領域を再利用します。
		/// @return 成功した場合 true。失敗した場合は dst を空にして false
		/// @see @ref qr_encode, @ref qr_image
		bool MakeImage(StringView text, Image& dst, int32 cellSize = 8, int32 borderCells = 4, const EncodeOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	MakeSVG, SaveSVG
		//
		////////////////////////////////////////////////////////////////

		/// @brief QR コードを白地に黒の SVG に変換します。
		/// @return @ref qr_image で cellSize を 1 とした場合と同じ寸法の SVG。失敗した場合は空の SVG
		[[nodiscard]]
		SVG MakeSVG(const Grid<bool>& qr, int32 borderCells = 4);

		/// @brief MakeSVG() と同じ QR コードを SVG ファイルに保存します。
		/// @param path アプリが管理する保存先のファイルパス。リソースパスや、シンボリックリンク・ジャンクションを含むパスは指定できません。
		/// @param qr 余白を含まないセル配列
		/// @param borderCells 各辺の余白のセル数
		/// @return 保存に成功した場合 true、それ以外の場合は false
		/// @remark 既存のファイルは成功時に置き換えます。自動作成した親ディレクトリは保存に失敗しても残ります。
		/// @see @ref qr_image
		bool SaveSVG(FilePathView path, const Grid<bool>& qr, int32 borderCells = 4);
	}
}
