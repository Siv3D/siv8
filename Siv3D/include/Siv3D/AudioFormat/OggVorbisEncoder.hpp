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
# include <Siv3D/OggVorbisQuality.hpp>

namespace s3d
{
	/// @brief Ogg Vorbis 形式のエンコーダ
	/// @remark ステレオの可変ビットレートで非可逆圧縮します。品質を省略すると `OggVorbisQuality::High` になります。
	/// @remark 入力の振幅を [-1, 1] に収め、NaN は無音として扱います。
	/// @remark 空の波形と、サンプリング周波数が 200,000 Hz を超える波形は、書き込みを開始せずに失敗します。
	class OggVorbisEncoder : public IAudioEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダ名を返します。
		/// @return `U"OggVorbis"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する音声形式を返します。
		/// @return `AudioFormat::OggVorbis`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対応する拡張子の一覧を返します。
		/// @return `{ U"ogg" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を Ogg Vorbis ファイルに保存します。
		/// @param wave 保存する波形
		/// @param path 保存先のファイルパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Wave& wave, FilePathView path) const override;

		/// @brief 品質を指定して波形を Ogg Vorbis ファイルに保存します。
		/// @param wave 保存する波形
		/// @param path 保存先のファイルパス
		/// @param quality エンコード品質
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Wave& wave, FilePathView path, OggVorbisQuality quality) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を Ogg Vorbis 形式で Writer の現在位置に書き出します。
		/// @param wave エンコードする波形
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Wave& wave, IWriter& writer) const override;

		/// @brief 品質を指定して波形を Ogg Vorbis 形式で Writer の現在位置に書き出します。
		/// @param wave エンコードする波形
		/// @param writer 書き出し先
		/// @param quality エンコード品質
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		/// @remark 失敗した場合でも書き込み済みのデータは残ります。
		bool encode(const Wave& wave, IWriter& writer, OggVorbisQuality quality) const;

		/// @brief 波形を Ogg Vorbis 形式にエンコードします。
		/// @param wave エンコードする波形
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave) const override;

		/// @brief 品質を指定して波形を Ogg Vorbis 形式にエンコードします。
		/// @param wave エンコードする波形
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave, OggVorbisQuality quality) const;
	};
}
