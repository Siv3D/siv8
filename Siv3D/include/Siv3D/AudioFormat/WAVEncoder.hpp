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

namespace s3d
{
	/// @brief WAV 形式音声データのエンコーダ
	/// @remark 波形が空の場合や、ヘッダとパディングを含む RIFF チャンクのサイズが 32 ビットに収まらない場合は、書き込みを開始せずに失敗します。
	class WAVEncoder : public IAudioEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"WAV"` を返します。
		/// @return 文字列 `U"WAV"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief WAV 形式を示す AudioFormat を返します。
		/// @return `AudioFormat::WAV`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief WAV 形式のファイルに想定される拡張子一覧 `{ U"wav" }` を返します。
		/// @return 配列 `{ U"wav" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を 16 ビットのステレオ PCM で WAV ファイルに保存します。
		/// @param wave 入力波形
		/// @param path 保存先のファイルパス
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool save(const Wave& wave, FilePathView path) const override;

		/// @brief サンプル形式を指定して波形を WAV ファイルに保存します。
		/// @param wave 入力波形
		/// @param path 保存先のファイルパス
		/// @param format サンプル形式とチャンネル数
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool save(const Wave& wave, FilePathView path, WAVSaveFormat format) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief Wave を WAV 形式でエンコードして書き出します。
		/// @param wave エンコードする Wave
		/// @param writer 書き出し先
		/// @return  書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Wave& wave, IWriter& writer) const override;

		bool encode(const Wave& wave, IWriter& writer, WAVSaveFormat format) const;

		/// @brief Wave を WAV 形式でエンコードした結果を Blob で返します。
		/// @param wave エンコードする Wave
		/// @return エンコード結果
		[[nodiscard]]
		Blob encode(const Wave& wave) const override;

		[[nodiscard]]
		Blob encode(const Wave& wave, WAVSaveFormat format) const;
	};
}
