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
# include <Siv3D/AIFFSaveFormat.hpp>

namespace s3d
{
	/// @brief 符号付き整数 PCM を格納する AIFF 形式のエンコーダ
	/// @remark 形式を省略すると 16 ビットステレオになります。
	/// @remark 空の波形と、FORM チャンクのサイズが 32 ビットに収まらない波形は、書き込みを開始せずに失敗します。
	/// @remark ファイルへの保存に失敗した場合は既存のファイルを保持します。Writer への書き込みに失敗した場合は、書き込み済みのデータが残ります。
	/// @see AIFFSaveFormat
	class AIFFEncoder : public IAudioEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダ名を返します。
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
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"aif", U"aiff" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を AIFF ファイルに保存します。
		/// @param wave 保存する波形
		/// @param path 保存先のファイルパス（@ref staged_file_path "保存先の条件"）
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool save(const Wave& wave, FilePathView path) const override;

		/// @brief サンプル形式を指定して波形を AIFF ファイルに保存します。
		/// @param wave 保存する波形
		/// @param path 保存先のファイルパス（@ref staged_file_path "保存先の条件"）
		/// @param format ビット深度とチャンネル数
		/// @return 保存に成功した場合は true、失敗した場合は false
		bool save(const Wave& wave, FilePathView path, AIFFSaveFormat format) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を AIFF 形式で Writer の現在位置に書き出します。
		/// @param wave エンコードする波形
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合は true、失敗した場合は false
		bool encode(const Wave& wave, IWriter& writer) const override;

		/// @brief サンプル形式を指定して波形を AIFF 形式で Writer の現在位置に書き出します。
		/// @param wave エンコードする波形
		/// @param writer 書き出し先
		/// @param format ビット深度とチャンネル数
		/// @return 書き出しに成功した場合は true、失敗した場合は false
		bool encode(const Wave& wave, IWriter& writer, AIFFSaveFormat format) const;

		/// @brief 波形を AIFF 形式にエンコードします。
		/// @param wave エンコードする波形
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave) const override;

		/// @brief サンプル形式を指定して波形を AIFF 形式にエンコードします。
		/// @param wave エンコードする波形
		/// @param format ビット深度とチャンネル数
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave, AIFFSaveFormat format) const;
	};
}
