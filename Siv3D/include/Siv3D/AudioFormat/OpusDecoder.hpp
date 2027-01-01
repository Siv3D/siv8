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
# include <Siv3D/IAudioDecoder.hpp>

namespace s3d
{
	/// @brief Ogg Opus 形式のデコーダ
	/// @remark チャンネルマッピングファミリー 0 のモノラルとステレオを 48,000 Hz でデコードします。モノラルは左右に同じ値を格納します。
	/// @remark 単一の論理ストリームに対応し、識別ヘッダの出力ゲインを適用します。連結・多重化されたストリームには対応しません。
	class OpusDecoder : public IAudioDecoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダ名を返します。
		/// @return `U"Opus"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する音声形式を返します。
		/// @return `AudioFormat::Opus`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ogg の先頭ページに Opus の識別ヘッダがあるかを調べます。
		/// @param bytes データの先頭 48 バイト
		/// @return Ogg Opus 形式と推測される場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"opus" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	getAudioInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在位置から先頭 47 バイトを先読みし、Opus の識別ヘッダから音声情報を取得します。
		/// @param reader 先読み可能な Reader
		/// @param pathHint ファイルパス（わかる場合）
		/// @return 音声情報。取得できない場合は none
		/// @remark `sampleRate` はデコード後の 48,000 Hz、`frameCount` は none です。
		[[nodiscard]]
		Optional<AudioInfo> getAudioInfo(const IReader& reader, FilePathView pathHint = {}) const override;

		////////////////////////////////////////////////////////////////
		//
		//	getLoopInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief OpusTags から先頭の読み飛ばし後を基準とする 48 kHz のループ区間を取得します。
		/// @see IAudioDecoder::getLoopInfo(), @ref audio_decoder_loop "ループ区間の取得"
		[[nodiscard]]
		Optional<AudioLoopInfo> getLoopInfo(const IReader& reader, FilePathView pathHint = {}) const override;

		////////////////////////////////////////////////////////////////
		//
		//	decode
		//
		////////////////////////////////////////////////////////////////

		/// @brief Ogg Opus ファイルをデコードします。
		/// @param path 音声ファイルのパス
		/// @return デコードした波形。失敗した場合は空の Wave
		[[nodiscard]]
		Wave decode(FilePathView path) const override;

		/// @brief Reader の現在位置から Ogg Opus データをデコードします。
		/// @param reader 所有権を移す Reader
		/// @param pathHint ファイルパス（わかる場合）
		/// @return デコードした波形。失敗した場合は空の Wave
		[[nodiscard]]
		Wave decode(std::unique_ptr<IReader> reader, FilePathView pathHint = {}) const override;
	};
}
