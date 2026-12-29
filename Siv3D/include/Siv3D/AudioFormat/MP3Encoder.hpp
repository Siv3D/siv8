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
# include <Siv3D/IAudioEncoder.hpp>
# include <Siv3D/MP3Quality.hpp>

namespace s3d
{
	/// @brief MP3 音声のエンコーダ
	/// @remark Windows でのみ書き出せます。
	/// @remark ステレオで入力のサンプルレートを保ちます。対応するレートは availableSampleRates() で確認できます。
	/// @remark 空の波形や非対応のレートでは失敗します。品質を省略すると `MP3Quality::High` になります。
	class MP3Encoder : public IAudioEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"MP3"` を返します。
		/// @return 文字列 `U"MP3"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief MP3 形式を示す AudioFormat を返します。
		/// @return `AudioFormat::MP3`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief MP3 形式のファイルに想定される拡張子一覧 `{ U"mp3" }` を返します。
		/// @return 配列 `{ U"mp3" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を MP3 としてファイルに保存します。
		/// @param wave 入力波形
		/// @param path 保存先のファイルパス（@ref staged_file_path "保存先の条件"）
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @remark 成功時にファイルを置き換えます。失敗時は既存のファイルを保持します。
		bool save(const Wave& wave, FilePathView path) const override;

		/// @brief 品質を指定して波形をファイルに保存します。
		/// @param wave 入力波形
		/// @param path 保存先のファイルパス（@ref staged_file_path "保存先の条件"）
		/// @param quality エンコード品質
		/// @return 保存に成功した場合は true、失敗した場合は false
		/// @see save(const Wave&, FilePathView)
		bool save(const Wave& wave, FilePathView path, MP3Quality quality) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を MP3 として Writer の現在位置から書き出します。
		/// @param wave 入力波形
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合は true、失敗した場合は false
		/// @remark 失敗時も書き込み済みのデータは残る場合があります。
		bool encode(const Wave& wave, IWriter& writer) const override;

		/// @brief 品質を指定して波形を Writer に書き出します。
		/// @param wave 入力波形
		/// @param writer 書き出し先
		/// @param quality エンコード品質
		/// @return 書き出しに成功した場合は true、失敗した場合は false
		/// @see encode(const Wave&, IWriter&)
		bool encode(const Wave& wave, IWriter& writer, MP3Quality quality) const;

		/// @brief 波形を MP3 にエンコードします。
		/// @param wave 入力波形
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave) const override;

		/// @brief 品質を指定して波形をエンコードします。
		/// @param wave 入力波形
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave, MP3Quality quality) const;

		////////////////////////////////////////////////////////////////
		//
		//	availableSampleRates
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコード可能なサンプルレートを取得します。
		/// @return 対応するサンプルレート（Hz）の一覧。利用できない場合は空の配列
		[[nodiscard]]
		Array<uint32> availableSampleRates() const;
	};
}
