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
	/// @brief ADTS または M4A に格納された AAC-LC 音声のデコーダ
	/// @remark OS のデコーダが扱えるモノラルとステレオに対応します。モノラルは左右に同じ値を格納します。
	/// @remark ADTS ではエンコード時に追加された先頭と末尾のサンプルが残るため、元の波形と長さが異なることがあります。
	class AACDecoder : public IAudioDecoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダ名を返します。
		/// @return `U"AAC"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する音声形式を返します。
		/// @return `AudioFormat::AAC`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief 先頭データから ADTS のヘッダを識別します。
		/// @param bytes データの先頭 48 バイト
		/// @return AAC-LC の ADTS ヘッダを確認できた場合は true
		/// @remark M4A の判定には音声トラックの検査が必要です。AudioDecoder::GetAudioFormat() を使用してください。
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"aac", U"m4a" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	getAudioInfo
		//
		////////////////////////////////////////////////////////////////

		/// @brief 読み込み位置を変えずに、現在位置から始まる音声の情報を取得します。
		/// @param reader 先読み可能な Reader
		/// @param pathHint ファイルパス（わかる場合）
		/// @return 音声情報。取得できない場合は none
		/// @remark ADTS や、有効なフレーム数を取得できない M4A では `frameCount` は none です。
		[[nodiscard]]
		Optional<AudioInfo> getAudioInfo(const IReader& reader, FilePathView pathHint = {}) const override;

		////////////////////////////////////////////////////////////////
		//
		//	decode
		//
		////////////////////////////////////////////////////////////////

		/// @brief AAC ファイルをデコードします。
		/// @param path 音声ファイルのパス
		/// @return デコードした波形。失敗した場合は空の Wave
		[[nodiscard]]
		Wave decode(FilePathView path) const override;

		/// @brief Reader の現在位置から AAC データをデコードします。
		/// @param reader 所有権を移す Reader
		/// @param pathHint ファイルパス（わかる場合）
		/// @return デコードした波形。失敗した場合は空の Wave
		[[nodiscard]]
		Wave decode(std::unique_ptr<IReader> reader, FilePathView pathHint = {}) const override;
	};
}
