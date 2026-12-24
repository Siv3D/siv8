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
	/// @brief AIFF・AIFF-C 形式のデコーダ
	/// @remark モノラルとステレオの符号付き 8・16・24・32 ビット PCM に対応します。モノラルは左右に同じ値を格納します。
	/// @remark AIFF-C では整数 PCM（`NONE`, `twos`, `sowt`）と浮動小数点 PCM（`fl32`, `fl64`）に対応します。
	/// @remark サンプルレートは最も近い整数 Hz に丸めます。Wave の範囲外のサンプルレートには対応しません。
	class AIFFDecoder : public IAudioDecoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief デコーダ名を返します。
		/// @return `U"AIFF"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する音声形式を返します。
		/// @return `AudioFormat::AIFF`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	isHeader
		//
		////////////////////////////////////////////////////////////////

		/// @brief AIFF または AIFF-C の識別子を調べます。
		/// @param bytes データの先頭 48 バイト
		/// @return FORM タイプが `AIFF` または `AIFC` の場合は true、それ以外の場合は false
		[[nodiscard]]
		bool isHeader(const uint8(&bytes)[RequiredHeaderBytes]) const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"aif", U"aiff", U"aifc" }`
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
		[[nodiscard]]
		Optional<AudioInfo> getAudioInfo(const IReader& reader, FilePathView pathHint = {}) const override;

		////////////////////////////////////////////////////////////////
		//
		//	decode
		//
		////////////////////////////////////////////////////////////////

		/// @brief AIFF ファイルをデコードします。
		/// @param path 音声ファイルのパス
		/// @return デコードした波形。失敗した場合は空の Wave
		[[nodiscard]]
		Wave decode(FilePathView path) const override;

		/// @brief Reader の現在位置から AIFF データをデコードします。
		/// @param reader 所有権を移す Reader
		/// @param pathHint ファイルパス（わかる場合）
		/// @return デコードした波形。失敗した場合は空の Wave
		[[nodiscard]]
		Wave decode(std::unique_ptr<IReader> reader, FilePathView pathHint = {}) const override;
	};
}
