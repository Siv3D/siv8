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
# include <Siv3D/AACQuality.hpp>

namespace s3d
{
	/// @brief M4A 形式の AAC-LC 音声のエンコーダ
	/// @remark AudioFormat::AAC を指定した出力は ADTS です。M4A にはこのエンコーダまたは Wave::saveM4A() を使用します。
	/// @remark ステレオで入力のサンプルレートを保ちます。対応するレートは availableSampleRates() で確認できます。
	/// @remark 音声データを格納する mdat のバイト数と、余白を含む総フレーム数の上限はそれぞれ 2³²−1 です。
	/// @remark 先頭の遅延を取得できない場合や再生環境によっては、先頭と末尾に余分なフレームが残ります。
	/// @remark 空の波形や非対応のレートでは失敗します。品質を省略すると `AACQuality::High` になります。
	class M4AEncoder : public IAudioEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"M4A"` を返します。
		/// @return 文字列 `U"M4A"`
		[[nodiscard]]
		StringView name() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	audioFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief AAC 形式を示す AudioFormat を返します。
		/// @return `AudioFormat::AAC`
		[[nodiscard]]
		AudioFormat audioFormat() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief M4A 形式のファイルに想定される拡張子一覧 `{ U"m4a" }` を返します。
		/// @return 配列 `{ U"m4a" }`
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;

		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を M4A 形式の AAC-LC としてファイルに保存します。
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
		bool save(const Wave& wave, FilePathView path, AACQuality quality) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 波形を M4A 形式の AAC-LC としてシーク可能な Writer の現在位置から書き出します。
		/// @param wave 入力波形
		/// @param writer 書き出し先
		/// @return 書き出しに成功した場合は true、失敗した場合は false
		/// @remark 成功時の書き込み位置は M4A の末尾です。失敗時も書き込み済みのデータは残る場合があります。
		bool encode(const Wave& wave, IWriter& writer) const override;

		/// @brief 品質を指定して波形を Writer に書き出します。
		/// @param wave 入力波形
		/// @param writer 書き出し先
		/// @param quality エンコード品質
		/// @return 書き出しに成功した場合は true、失敗した場合は false
		/// @see encode(const Wave&, IWriter&)
		bool encode(const Wave& wave, IWriter& writer, AACQuality quality) const;

		/// @brief 波形を M4A 形式の AAC-LC にエンコードします。
		/// @param wave 入力波形
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave) const override;

		/// @brief 品質を指定して波形をエンコードします。
		/// @param wave 入力波形
		/// @param quality エンコード品質
		/// @return エンコード結果。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Wave& wave, AACQuality quality) const;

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
