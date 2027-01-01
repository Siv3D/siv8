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
# include <Siv3D/FLACSaveFormat.hpp>

namespace s3d
{
	/// @brief ネイティブ FLAC 形式のエンコーダ
	/// @remark 波形を整数 PCM に量子化してから可逆圧縮します。形式を省略すると 24 ビットステレオになります。
	/// @remark モノラルでは左右の平均を使います。振幅を [-1, 1] に収め、NaN は無音として扱います。
	/// @remark 空の波形と、フレーム数が 36 ビットに収まらない波形は、書き込みを開始せずに失敗します。
	class FLACEncoder : public IAudioEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダ名を返します。
		/// @return `U"FLAC"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する音声形式を返します。
		/// @return `AudioFormat::FLAC`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"flac" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を FLAC ファイルに保存します。
		/// @param wave 保存する波形
		/// @param path 保存先のファイルパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Wave& wave, FilePathView path) const override;

		/// @brief サンプル形式を指定して波形を FLAC ファイルに保存します。
		/// @param wave 保存する波形
		/// @param path 保存先のファイルパス
		/// @param format ビット深度とチャンネル構成
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Wave& wave, FilePathView path, FLACSaveFormat format) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を FLAC 形式で Writer の現在位置に書き出します。
		/// @param wave エンコードする波形
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Wave& wave, IWriter& writer) const override;

		/// @brief サンプル形式を指定して波形を FLAC 形式で Writer の現在位置に書き出します。
		/// @param wave エンコードする波形
		/// @param writer 書き出し先
		/// @param format ビット深度とチャンネル構成
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		/// @remark シークできない場合は MD5 を記録しません。失敗した場合でも書き込み済みのデータは残ります。
		bool encode(const Wave& wave, IWriter& writer, FLACSaveFormat format) const;

		/// @brief 波形を FLAC 形式にエンコードします。
		/// @param wave エンコードする波形
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave) const override;

		/// @brief サンプル形式を指定して波形を FLAC 形式にエンコードします。
		/// @param wave エンコードする波形
		/// @param format ビット深度とチャンネル構成
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave, FLACSaveFormat format) const;
	};
}
