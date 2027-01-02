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
	/// @remark BC3・BC7 のミップ生成では乗算済み画像の RGB をアルファ以下に制限します。
	/// 各成分を独立に縮小する場合は `IsAlphaPremultiplied::No` を指定します。BC1・BC4・BC5 は常に各成分を独立に縮小します。
	/// @remark 既定では 1×1 までのミップマップを生成します。等倍でのみ描く場合は `GenerateMipmaps::No` で生成時間と容量を節約できます。
	/// @remark 画像サイズやプリセットが不正な場合は保存先を開きません。書き込みに失敗した時点で処理を中止します。
	/// 失敗時はファイル保存と IWriter への出力では false、Blob への出力では空の Blob を返します。
	/// @see @ref image_save_alpha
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
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;
	
		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を速度優先の BC7 形式でミップマップ付きの DDS に圧縮して書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief 画像を速度優先の BC7 形式でミップマップ付きの DDS に圧縮します。
		/// @param image エンコードする Image
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return DDS データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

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
		bool saveBC1(ImageView image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC1(ImageView image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC1(ImageView image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC3, encodeBC3
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を BC3（DXT5） 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC3(ImageView image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		bool encodeBC3(ImageView image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		[[nodiscard]]
		Blob encodeBC3(ImageView image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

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
		bool saveBC4(ImageView image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC4(ImageView image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC4(ImageView image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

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
		bool saveBC5(ImageView image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		bool encodeBC5(ImageView image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		[[nodiscard]]
		Blob encodeBC5(ImageView image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	saveBC7, encodeBC7
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像を速度優先で BC7 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合は true, それ以外の場合は false
		bool saveBC7(ImageView image, FilePathView path, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 指定したプリセットで画像を BC7 形式の DDS に保存します。
		/// @param image 保存する画像
		/// @param path 保存先のパス
		/// @param preset 圧縮のプリセット
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合は true, それ以外の場合は false
		/// @remark `PreferQuality` は圧縮に時間をかけて輝度の誤差を抑えます。出力サイズは `PreferSpeed` と同じです。
		bool saveBC7(ImageView image, FilePathView path, BC7Preset preset, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 速度優先 (`BC7Preset::PreferSpeed`) で画像を BC7 形式の DDS に圧縮して書き出します。
		/// @param image エンコードする画像
		/// @param writer 書き出し先
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合は true, それ以外の場合は false
		bool encodeBC7(ImageView image, IWriter& writer, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 指定したプリセットで画像を BC7 形式の DDS に圧縮して書き出します。
		/// @param image エンコードする画像
		/// @param writer 書き出し先
		/// @param preset BC7 圧縮のプリセット
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合は true, それ以外の場合は false
		bool encodeBC7(ImageView image, IWriter& writer, BC7Preset preset, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 速度優先 (`BC7Preset::PreferSpeed`) で画像を BC7 形式の DDS に圧縮します。
		/// @param image エンコードする画像
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return DDS データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeBC7(ImageView image, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;

		/// @brief 指定したプリセットで画像を BC7 形式の DDS に圧縮します。
		/// @param image エンコードする画像
		/// @param preset BC7 圧縮のプリセット
		/// @param generateMipmaps ミップマップを生成するか
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return DDS データ。失敗した場合は空の Blob
		[[nodiscard]]
		Blob encodeBC7(ImageView image, BC7Preset preset, GenerateMipmaps generateMipmaps = GenerateMipmaps::Yes, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const;
	};
}
