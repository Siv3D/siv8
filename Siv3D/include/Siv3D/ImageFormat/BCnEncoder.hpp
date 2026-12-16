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
# include <Siv3D/IImageEncoder.hpp>
# include <Siv3D/BC7Preset.hpp>

namespace s3d
{	
	////////////////////////////////////////////////////////////////
	//
	//	BCnEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief BCn 形式画像のエンコーダ
	/// @remark 入力画像の幅と高さは、ともに 4 の正の倍数である必要があります。
	/// @remark ヘッダまたは圧縮ブロックを書き切れない場合は、その時点で書き出しを終了します。失敗時は IWriter 版が false、Blob 版が空の Blob を返します。
	class BCnEncoder : public IImageEncoder
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		BCnEncoder();
	
		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"BCn"` を返します。
		/// @return 文字列 `U"BCn"`
		[[nodiscard]]
		StringView name() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief BCn 形式を示す ImageFormat を返します。
		/// @return `ImageFormat::BCn`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief BCn 形式のファイルに想定される拡張子一覧 `{ U"dds" }` を返します。
		/// @return 配列 `{ U"dds" }` 
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を BC3 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path) const override;
	
		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を BC3 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer) const override;

		/// @brief Image を BC3 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @return エンコード結果
		[[nodiscard]]
		Blob encode(const Image& image) const override;

		////////////////////////////////////////////////////////////////
		//
		//	encodeBC1
		//
		////////////////////////////////////////////////////////////////

		bool encodeBC1(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC1(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeBC3
		//
		////////////////////////////////////////////////////////////////

		bool encodeBC3(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC3(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeBC4
		//
		////////////////////////////////////////////////////////////////

		bool encodeBC4(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC4(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeBC5
		//
		////////////////////////////////////////////////////////////////

		bool encodeBC5(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC5(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	encodeBC7
		//
		////////////////////////////////////////////////////////////////

		/// @brief 速度優先 (`BC7Preset::PreferSpeed`) で画像を BC7 形式の DDS に圧縮して書き出します。
		/// @param image エンコードする画像
		/// @param writer 書き出し先
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 書き出しに成功した場合は true, それ以外の場合は false
		bool encodeBC7(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		/// @brief 指定したプリセットで画像を BC7 形式の DDS に圧縮して書き出します。
		/// @param image エンコードする画像
		/// @param writer 書き出し先
		/// @param preset BC7 圧縮のプリセット
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 書き出しに成功した場合は true, それ以外の場合は false
		bool encodeBC7(const Image& image, IWriter& writer, BC7Preset preset, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		/// @brief 速度優先 (`BC7Preset::PreferSpeed`) で画像を BC7 形式の DDS に圧縮します。
		/// @param image エンコードする画像
		/// @param generateMipmaps ミップマップを生成するか
		/// @return DDS データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeBC7(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		/// @brief 指定したプリセットで画像を BC7 形式の DDS に圧縮します。
		/// @param image エンコードする画像
		/// @param preset BC7 圧縮のプリセット
		/// @param generateMipmaps ミップマップを生成するか
		/// @return DDS データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeBC7(const Image& image, BC7Preset preset, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;
	};
}
