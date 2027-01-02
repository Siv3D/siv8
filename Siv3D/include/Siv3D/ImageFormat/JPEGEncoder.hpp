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

namespace s3d
{	
	////////////////////////////////////////////////////////////////
	//
	//	JPEGEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief JPEG 形式画像のエンコーダ
	/// @see @ref image_save_alpha
	class JPEGEncoder : public IImageEncoder
	{
	public:

		/// @brief デフォルトのエンコード品質 (80)
		static constexpr int32 DefaultQuality = 80;

		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"JPEG"` を返します。
		/// @return 文字列 `U"JPEG"`
		[[nodiscard]]
		StringView name() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief JPEG 形式を示す ImageFormat を返します。
		/// @return `ImageFormat::JPEG`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief JPEG 形式のファイルに想定される拡張子一覧 `{ U"jpg", U"jpeg" }` を返します。
		/// @return 配列 `{ U"jpg", U"jpeg" }` 
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を JPEG 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を JPEG 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @param quality エンコード品質 [0, 100], 低いと低画質高圧縮
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, int32 quality) const;

		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を JPEG 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を JPEG 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param quality エンコード品質 [0, 100], 低いと低画質高圧縮
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, int32 quality) const;

		/// @brief Image を JPEG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return エンコード結果
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を JPEG 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param quality エンコード品質 [0, 100], 低いと低画質高圧縮
		/// @return エンコード結果
		[[nodiscard]]
		Blob encode(ImageView image, int32 quality) const;
	};
}
