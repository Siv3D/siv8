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
# include "IImageEncoder.hpp"

namespace s3d
{
	namespace ImageEncoder
	{	
		////////////////////////////////////////////////////////////////
		//
		//	Save
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像をエンコードしてファイルに保存します。
		/// @see @ref image_save_alpha
		/// @param image 画像
		/// @param format 画像フォーマット
		/// @param path 保存先のファイルパス
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool Save(ImageView image, ImageFormat format, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 画像をエンコードしてファイルに保存します。
		/// @see @ref image_save_alpha
		/// @param image 画像
		/// @param encoderName 使用するエンコーダ名 
		/// @param path 保存先のファイルパス
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return 保存に成功した場合 true, それ以外の場合は false
		bool Save(ImageView image, StringView encoderName, FilePathView path, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);
	
		////////////////////////////////////////////////////////////////
		//
		//	Encode
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像をエンコードします。
		/// @see @ref image_save_alpha
		/// @param image 画像
		/// @param format 画像フォーマット
		/// @param writer 画像ファイルを書き込む IWriter
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードに成功した場合 true, それ以外の場合は false
		bool Encode(ImageView image, ImageFormat format, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 画像をエンコードします。
		/// @see @ref image_save_alpha
		/// @param image 画像
		/// @param encoderName 使用するエンコーダ名
		/// @param writer 画像ファイルを書き込む IWriter
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードに成功した場合 true, それ以外の場合は false
		bool Encode(ImageView image, StringView encoderName, IWriter& writer, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 画像をエンコードします。
		/// @see @ref image_save_alpha
		/// @param image 画像
		/// @param format 画像フォーマット
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードされた画像データ
		[[nodiscard]]
		Blob Encode(ImageView image, ImageFormat format, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);

		/// @brief 画像をエンコードします。
		/// @see @ref image_save_alpha
		/// @param image 画像
		/// @param encoderName 使用するエンコーダ名
		/// @param premultiplied 入力がアルファ乗算済みか。未乗算なら `IsAlphaPremultiplied::No`
		/// @return エンコードされた画像データ
		[[nodiscard]]
		Blob Encode(ImageView image, StringView encoderName, IsAlphaPremultiplied premultiplied = IsAlphaPremultiplied::Yes);
	
		////////////////////////////////////////////////////////////////
		//
		//	Add
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像エンコーダを登録します。
		/// @tparam ImageEncoder 画像エンコーダの型
		/// @return 登録に成功した場合 true, それ以外の場合は false
		template <class ImageEncoder>
			requires std::derived_from<ImageEncoder, IImageEncoder>
		bool Add();

		/// @brief 画像エンコーダを登録します。
		/// @param encoder 画像エンコーダ
		/// @return 登録に成功した場合 true, それ以外の場合は false
		bool Add(std::unique_ptr<IImageEncoder> encoder);
	
		////////////////////////////////////////////////////////////////
		//
		//	Remove
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像エンコーダを登録解除します。
		/// @param encoderName 画像エンコーダの名前
		void Remove(StringView encoderName);
	
		////////////////////////////////////////////////////////////////
		//
		//	IsRegistered
		//
		////////////////////////////////////////////////////////////////

		/// @brief 画像エンコーダが登録されているかを返します。
		/// @param encoderName 画像エンコーダの名前
		/// @return 登録されている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool IsRegistered(StringView encoderName) noexcept;
	
		////////////////////////////////////////////////////////////////
		//
		//	Enum
		//
		////////////////////////////////////////////////////////////////

		/// @brief 登録されている画像エンコーダの一覧を返します。
		/// @return 登録されている画像エンコーダの一覧
		[[nodiscard]]
		const Array<std::unique_ptr<IImageEncoder>>& Enum() noexcept;
	}
}

# include "detail/ImageEncoder.ipp"
