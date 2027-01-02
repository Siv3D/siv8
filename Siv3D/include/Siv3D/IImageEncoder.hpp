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
# include "Common.hpp"
# include "String.hpp"
# include "ImageFormat.hpp"
# include "Image.hpp"
# include "Blob.hpp"

namespace s3d
{
	class IWriter;

	////////////////////////////////////////////////////////////////
	//
	//	IImageEncoder
	//
	////////////////////////////////////////////////////////////////

	struct IImageEncoder
	{	
		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		virtual ~IImageEncoder() = default;
	
		////////////////////////////////////////////////////////////////
		//
		//	name
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダの名前を返します。
		/// @return エンコーダの名前
		[[nodiscard]]
		virtual StringView name() const noexcept = 0;
	
		////////////////////////////////////////////////////////////////
		//
		//	imageFormat
		//
		////////////////////////////////////////////////////////////////

		/// @brief エンコーダがサポートする画像フォーマットを返します。
		/// @return エンコーダがサポートする画像フォーマット
		[[nodiscard]]
		virtual ImageFormat imageFormat() const noexcept = 0;
	
		////////////////////////////////////////////////////////////////
		//
		//	possibleExtensions
		//
		////////////////////////////////////////////////////////////////

		/// @brief このエンコーダがサポートするファイルの拡張子一覧を返します。
		/// @return このエンコーダがサポートするファイルの拡張子一覧
		[[nodiscard]]
		virtual std::span<const StringView> possibleExtensions() const noexcept = 0;
	
		////////////////////////////////////////////////////////////////
		//
		//	save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像をエンコードしてファイルに保存します。
		/// @see @ref image_save_alpha
		/// @param image 保存する画像
		/// @param path 保存先のファイルパス
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		virtual bool save(ImageView image, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const = 0;
	
		////////////////////////////////////////////////////////////////
		//
		//	encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像をエンコードします。
		/// @see @ref image_save_alpha
		/// @param image エンコードする画像
		/// @param writer 書き込み先の IWriter
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードに成功した場合 true, それ以外の場合は false
		/// @remark writer は閉じません。途中で失敗すると出力の一部が残ることがあります。
		virtual bool encode(ImageView image, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const = 0;

		/// @brief 画像をエンコードします。
		/// @see @ref image_save_alpha
		/// @param image エンコードする画像
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードされたデータ
		[[nodiscard]]
		virtual Blob encode(ImageView image, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes) const = 0;
	};
}
