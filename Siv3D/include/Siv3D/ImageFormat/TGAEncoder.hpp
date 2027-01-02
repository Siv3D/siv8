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
	//	TGAEncoder
	//
	////////////////////////////////////////////////////////////////

	/// @brief TGA 形式画像のエンコーダ
	/// @see @ref image_save_alpha
	class TGAEncoder : public IImageEncoder
	{
	public:
	
		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの対応形式 `U"TGA"` を返します。
		/// @return 文字列 `U"TGA"`
		[[nodiscard]]
		StringView name() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief TGA 形式を示す ImageFormat を返します。
		/// @return `ImageFormat::TGA`
		[[nodiscard]]
		ImageFormat imageFormat() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief TGA 形式のファイルに想定される拡張子一覧 `{ U"tga" }` を返します。
		/// @return 配列 `{ U"tga" }` 
		[[nodiscard]]
		std::span<const StringView> possibleExtensions() const noexcept override;
	
		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief Image を TGA 形式でエンコードしてファイルに保存します。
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

		/// @brief Image を TGA 形式でエンコードして書き出します。
		/// @param image エンコードする Image
		/// @param writer 書き出し先の IWriter インタフェース
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 書き出しに成功した場合 true, それ以外の場合は false
		bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;

		/// @brief Image を TGA 形式でエンコードした結果を Blob で返します。
		/// @param image エンコードする Image
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコード結果
		[[nodiscard]]
		Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const override;
	};
}
