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
# include "TextureDescBuilder.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	TextureDesc
	//
	////////////////////////////////////////////////////////////////

	/// @brief テクスチャ作成時のミップマップ、sRGB、SDF の設定です。
	/// @remark `Texture{ image }` の既定値は `TextureDesc::Default2D` です。`TextureDesc{}` を明示すると sRGB が有効になります。
	/// @remark データの形式やミップマップが入力によって決まる場合があります。作成後の画素形式は Texture::format()、ミップレベル数は Texture::mipLevels() で確認できます。
	struct TextureDesc
	{
		/// @brief ミップマップを使用するか
		bool hasMipmap = true;

		/// @brief sRGB 形式を使用するか
		bool sRGB = true;

		/// @brief 符号付き距離場（SDF）のデータか。この指定で画素は変換されません。
		bool isSDF = false;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief `MipmapSRGB` と同じ設定を作成します。
		[[nodiscard]]
		TextureDesc() = default;

		/// @brief テクスチャの設定を個別に指定します。
		/// @param _hasMipmap ミップマップを使用するか
		/// @param _sRGB sRGB 形式を使用するか
		/// @param _isSDF 符号付き距離場のデータか
		[[nodiscard]]
		constexpr TextureDesc(bool _hasMipmap, bool _sRGB, bool _isSDF) noexcept;

		/// @brief ビルダーの 3 つの設定を引き継いでテクスチャの設定を作成します。
		/// @param builder `TextureDesc::NoMipmap` などのプリセット、または任意の TextureDescBuilder
		/// @remark `Texture{ image, TextureDesc::NoMipmap }` のように、プリセットをそのまま渡せます。
		[[nodiscard]]
		constexpr TextureDesc(const TextureDescBuilder& builder) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(constant)
		//
		////////////////////////////////////////////////////////////////

		/// @brief ミップマップなし、sRGB 無効
		/// @remark 等倍でのみ描画する画像では、ミップマップの生成と保持を省けます。縮小して描画するとちらつきが目立つことがあります。
		static constexpr TextureDescBuilder NoMipmap{ false, false, false };

		/// @brief ミップマップなし、sRGB 有効
		static constexpr TextureDescBuilder NoMipmapSRGB{ false, true, false };

		/// @brief ミップマップあり、sRGB 無効
		static constexpr TextureDescBuilder Mipmap{ true, false, false };

		/// @brief ミップマップあり、sRGB 有効
		static constexpr TextureDescBuilder MipmapSRGB{ true, true, false };

		/// @brief 符号付き距離場用。ミップマップなし、sRGB 無効
		static constexpr TextureDescBuilder SDF{ false, false, true };

		/// @brief 2D 用の既定値（`Mipmap`）
		static constexpr TextureDescBuilder Default2D = Mipmap;

		/// @brief 3D 用の既定値（`MipmapSRGB`）
		static constexpr TextureDescBuilder Default3D = MipmapSRGB;
	};
}

# include "detail/TextureDesc.ipp"
