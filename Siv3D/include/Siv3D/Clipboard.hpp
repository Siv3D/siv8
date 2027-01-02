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
# include "String.hpp"
# include "Array.hpp"
# include "Image.hpp"
# include "Optional.hpp"
# include "Blob.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	namespace Clipboard
	{
		////////////////////////////////////////////////////////////////
		//
		//	HasChanged
		//
		////////////////////////////////////////////////////////////////

		/// @brief クリップボードの内容が前回の呼び出し以降に変更されたかを返します。
		/// @remark 内部的に OS のシーケンス番号を参照し、この関数を呼ぶたびに比較基準が更新されます。
		/// @return 変更されていれば true, そうでなければ false
		[[nodiscard]]
		bool HasChanged();

		////////////////////////////////////////////////////////////////
		//
		//	GetSequenceNumber
		//
		////////////////////////////////////////////////////////////////

		/// @brief クリップボードのシーケンス番号を返します。
		/// @remark シーケンス番号は、クリップボードの内容が変化するたびに増加します（OS 依存）。
		/// @return クリップボードのシーケンス番号
		[[nodiscard]]
		uint64 GetSequenceNumber();

		////////////////////////////////////////////////////////////////
		//
		//	Clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief クリップボードの内容を消去します。
		void Clear();

		////////////////////////////////////////////////////////////////
		//
		//	SetText, GetText, HasText
		//
		////////////////////////////////////////////////////////////////

		/// @brief テキストをクリップボードにセットします。
		/// @param text テキスト
		void SetText(StringView text);

		/// @brief クリップボードからテキストを取得します。
		/// @return テキストを取得できた場合はその値、取得できない場合は none
		[[nodiscard]]
		Optional<String> GetText();

		/// @brief クリップボードからテキストを取得します。
		/// @param text 取得したテキストの格納先
		/// @return 取得に成功した場合 true, 失敗した場合 false
		bool GetText(String& text);

		/// @brief クリップボードにテキストが含まれているかを返します。
		/// @return テキストが含まれていれば true, そうでなければ false
		[[nodiscard]]
		bool HasText();

		////////////////////////////////////////////////////////////////
		//
		//	SetImage, GetImage, HasImage
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像またはその一部をクリップボードにコピーします。
		/// @param image コピーする領域。空の場合は何もしません。
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @remark Windows では PNG に加え、白い背景に合成したビットマップも用意します。
		void SetImage(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 画像全体をクリップボードにコピーします。
		/// @param image コピーする画像。空の場合は何もしません。
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @see SetImage(ImageView, IsAlphaPremultiplied)
		void SetImage(const Image& image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief クリップボードから画像を取得します。
		/// @param premultiplyAlpha 取得した画像にアルファ乗算処理を適用するか
		/// @return 画像を取得できた場合はその値、取得できない場合は none
		[[nodiscard]]
		Optional<Image> GetImage(PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes);

		/// @brief クリップボードから画像を取得します。
		/// @param image 取得した画像の格納先
		/// @param premultiplyAlpha 取得した画像にアルファ乗算処理を適用するか
		/// @return 取得に成功した場合 true, 失敗した場合 false
		bool GetImage(Image& image, PremultiplyAlpha premultiplyAlpha = PremultiplyAlpha::Yes);

		/// @brief クリップボードに画像が含まれているかを返します。
		/// @return 画像が含まれていれば true, そうでなければ false
		[[nodiscard]]
		bool HasImage();

		////////////////////////////////////////////////////////////////
		//
		//	SetFilePaths, GetFilePaths, HasFilePaths
		//
		////////////////////////////////////////////////////////////////

		/// @brief ファイルパスの一覧をクリップボードにセットします。
		/// @param paths ファイルパスの一覧
		void SetFilePaths(const Array<FilePath>& paths);

		/// @brief クリップボードからファイルパスの一覧を取得します。
		/// @return 取得できた場合はその値、取得できない場合は none
		[[nodiscard]]
		Optional<Array<FilePath>> GetFilePaths();

		/// @brief クリップボードからファイルパスの一覧を取得します。
		/// @param paths 取得したファイルパスの一覧の格納先
		/// @return 取得に成功した場合 true, 失敗した場合 false
		bool GetFilePaths(Array<FilePath>& paths);

		/// @brief クリップボードにファイルパスの一覧が含まれているかを返します。
		/// @return ファイルパスの一覧が含まれていれば true, そうでなければ false
		[[nodiscard]]
		bool HasFilePaths();

		////////////////////////////////////////////////////////////////
		//
		//	SetRichText
		//
		////////////////////////////////////////////////////////////////

		/// @brief リッチテキスト（RTF）をクリップボードにセットします。
		/// @param richText リッチテキスト（RTF）
		void SetRichText(StringView richText);

		/// @brief リッチテキスト（RTF）をクリップボードにセットします。
		/// @param richText リッチテキスト（RTF）
		/// @param plainTextFallback 取得先アプリが RTF を扱えない場合に使われるプレーンテキスト
		void SetRichText(StringView richText, StringView plainTextFallback);

		////////////////////////////////////////////////////////////////
		//
		//	SetHTML
		//
		////////////////////////////////////////////////////////////////

		/// @brief HTML をクリップボードにセットします。
		/// @param html HTML
		void SetHTML(StringView html);

		/// @brief HTML をクリップボードにセットします。
		/// @param html HTML
		/// @param plainTextFallback 取得先アプリが HTML を扱えない場合に使われるプレーンテキスト
		void SetHTML(StringView html, StringView plainTextFallback);

		////////////////////////////////////////////////////////////////
		//
		//	SetData, GetData
		//
		////////////////////////////////////////////////////////////////

		/// @brief 任意のバイナリデータを MIME タイプ付きでクリップボードにセットします。
		/// @param mimeType MIME タイプ（例: `application/octet-stream`）
		/// @param data データ先頭へのポインタ
		/// @param size データサイズ（バイト）
		void SetData(StringView mimeType, const void* data, size_t size);

		/// @brief 任意のバイナリデータを MIME タイプ付きでクリップボードにセットします。
		/// @param mimeType MIME タイプ（例: `application/octet-stream`）
		/// @param data データ
		void SetData(StringView mimeType, std::span<const Byte> data);

		/// @brief 任意のバイナリデータを MIME タイプ付きでクリップボードにセットします。
		/// @param mimeType MIME タイプ（例: `application/octet-stream`）
		/// @param data データ先頭へのポインタ
		/// @param size データサイズ（バイト）
		/// @param plainTextFallback 取得先アプリが RTF を扱えない場合に使われるプレーンテキスト
		void SetData(StringView mimeType, const void* data, size_t size, StringView plainTextFallback);

		/// @brief 任意のバイナリデータを MIME タイプ付きでクリップボードにセットします。
		/// @param mimeType MIME タイプ（例: `application/octet-stream`）
		/// @param data データ
		/// @param plainTextFallback 取得先アプリが RTF を扱えない場合に使われるプレーンテキスト
		void SetData(StringView mimeType, std::span<const Byte> data, StringView plainTextFallback);

		/// @brief 指定した MIME タイプのデータをクリップボードから取得します。
		/// @param mimeType MIME タイプ
		/// @return データが取得できた場合はその値、取得できない場合は none
		[[nodiscard]]
		Optional<Blob> GetData(StringView mimeType);

		/// @brief 指定した MIME タイプのデータをクリップボードから取得します。
		/// @param mimeType MIME タイプ
		/// @param data 取得したデータの格納先
		/// @return 取得に成功した場合 true, 失敗した場合 false
		bool GetData(StringView mimeType, Blob& data);

		////////////////////////////////////////////////////////////////
		//
		//	GetAvailableMimeTypes
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief 現在のクリップボードから取得可能な MIME タイプの一覧を返します。
		/// @return MIME タイプの一覧
		[[nodiscard]]
		Array<String> GetAvailableMimeTypes();
	}
}
