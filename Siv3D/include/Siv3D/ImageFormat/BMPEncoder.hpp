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
	//	BMPEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief BMP 形式画像のエンコーダ
	/// @see @ref image_save_alpha
	class BMPEncoder : public IImageEncoder
	{
	public:
	
		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"BMP"` を返します。
		/// @return 文字列 `U"BMP"`
		[[nodiscard]]
		StringView name() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief BMP 形式を示す ImageFormat を返します。
		/// @return `ImageFormat::BMP`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief BMP 形式のファイルに想定される拡張子一覧 `{ U"bmp" }` を返します。
		/// @return 配列 `{ U"bmp" }` 
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を BMP 形式でエンコードしてファイルに保存します。
		/// @param image エンコードする Image
		/// @param path 保存するファイルのパス
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;
	
		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を BMP 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を BMP 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param premultiplied この形式では指定にかかわらず格納された RGB を使います。
		/// @return エンコード結果
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;
	};
}
