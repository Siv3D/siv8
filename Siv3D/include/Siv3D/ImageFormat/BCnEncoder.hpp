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

	/// @brief 画像を BCn 形式で非可逆圧縮し、DDS として出力します。
	/// @remark 幅と高さはそれぞれ 4 の正の倍数にしてください。格納済みの画素をアルファ乗算せずに圧縮します。
	/// @remark 既定では 1×1 までのミップマップを生成します。等倍でのみ描く場合は `GenerateMipmaps::No` で生成時間と容量を節約できます。
	/// @remark ファイル保存では画像サイズやプリセットが不正な場合、保存先を開きません。書き込み中の失敗では途中までのデータが残ることがあります。
	/// @remark ヘッダや圧縮データを書き切れない場合はそこで停止します。失敗時は保存・IWriter 版が false、Blob 版が空の Blob を返します。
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

		/// @brief 画像を速度優先の BC7 形式でミップマップ付きの DDS に保存します。
		/// @remark `saveBC7(image, path)` と同じです。BC3 が必要な場合は `saveBC3(image, path)` を使います。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(const Image& image, FilePathView path) const override;
	
		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を速度優先の BC7 形式でミップマップ付きの DDS に圧縮して書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(const Image& image, IWriter& writer) const override;

		/// @brief 画像を速度優先の BC7 形式でミップマップ付きの DDS に圧縮します。
		/// @param image エンコードする Image
		/// @return DDS データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(const Image& image) const override;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC1, encodeBC1
		//
		////////////////////////////////////////////////////////////////

		/// @brief 不透明な画像を BC1（DXT1） 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC1(const Image& image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC1(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC1(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC3, encodeBC3
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を BC3（DXT5） 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC3(const Image& image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC3(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC3(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC4, encodeBC4
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の R 成分を BC4 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC4(const Image& image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC4(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC4(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC5, encodeBC5
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像の R・G 成分を BC5 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC5(const Image& image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC5(const Image& image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC5(const Image& image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC7, encodeBC7
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を速度優先で BC7 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC7(const Image& image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		/// @brief 指定したプリセットで画像を BC7 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param preset 圧縮のプリセット
		/// @param generateMipmaps ミップマップを生成するか
		/// @return 保存に成功した場合は true, それ以外の場合は false
		/// @remark `PreferQuality` は圧縮に時間をかけて輝度の誤差を抑えます。出力サイズは `PreferSpeed` と同じです。
		bool saveBC7(const Image& image, FilePathView path, BC7Preset preset, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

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
