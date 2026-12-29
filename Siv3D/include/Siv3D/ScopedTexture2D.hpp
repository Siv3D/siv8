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
# include "Optional.hpp"
# include "ShaderStage.hpp"
# include "Texture.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ScopedTexture2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D 描画のシェーダに補助テクスチャを一時的に設定するスコープオブジェクト
	/// @tparam Stage 頂点またはピクセルシェーダのステージ
	/// @remark 頂点シェーダは 0～7、ピクセルシェーダは 1～7 を指定できます。HLSL の register(tN)、MSL の texture(N) に対応します。
	/// ピクセルシェーダの 0 は Texture::draw() などが描画する画像用です。シェーダが参照する補助テクスチャは描画前に設定してください。
	/// @remark 画像をコピーせずにハンドルを保持します。Graphics2D::Flush() やフレーム境界を越えて有効です。
	/// シェーダやサンプラーの設定は変更しません。サンプラーの変更には ScopedRenderStates2D を使います。
	/// @remark 同じスロットの設定や描画先の変更は入れ子にし、構築と逆の順序で破棄してください。
	/// @par マスク画像をピクセルシェーダのスロット 1 に設定する
	/// @code
	/// {
	/// 	const ScopedCustomShader2D shader{ maskPS };
	/// 	const ScopedPSTexture2D mask{ 1, maskTexture };
	/// 	photo.draw();
	/// }
	/// @endcode
	template <ShaderStage Stage>
	class ScopedTexture2D
	{
	public:

		static_assert((Stage == ShaderStage::Vertex) || (Stage == ShaderStage::Pixel));

		/// @brief 設定を変更しないスコープを作成します。
		[[nodiscard]]
		ScopedTexture2D() = default;

		/// @brief 指定スロットにテクスチャを設定します。
		/// @param slot テクスチャスロット番号
		/// @param texture シェーダで参照するテクスチャ。MSRenderTexture は直近の resolve 結果を参照します。
		/// @throw Error スロットが範囲外、テクスチャが空、または現在の描画先の RenderTexture を指定した場合
		[[nodiscard]]
		ScopedTexture2D(uint32 slot, const Texture& texture);

		/// @brief 指定スロットの設定を一時的に解除します。
		/// @param slot テクスチャスロット番号
		/// @throw Error スロットが範囲外の場合
		[[nodiscard]]
		ScopedTexture2D(uint32 slot, None_t);

		/// @brief 設定の復元を引き継ぎます。移動元は復元を行いません。
		/// @param other 移動元
		[[nodiscard]]
		ScopedTexture2D(ScopedTexture2D&& other) noexcept;

		/// @brief 以前の設定を復元します。以前の設定がなければ解除します。
		~ScopedTexture2D();

		ScopedTexture2D(const ScopedTexture2D&) = delete;

		ScopedTexture2D& operator =(const ScopedTexture2D&) = delete;

	private:

		Optional<Texture> m_previous;

		uint32 m_slot = 0;

		bool m_active = false;
	};

	/// @brief 2D 描画の頂点シェーダに補助テクスチャを設定するスコープ
	using ScopedVSTexture2D = ScopedTexture2D<ShaderStage::Vertex>;

	/// @brief 2D 描画のピクセルシェーダに補助テクスチャを設定するスコープ
	using ScopedPSTexture2D = ScopedTexture2D<ShaderStage::Pixel>;
}
