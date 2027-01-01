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
# include "Optional.hpp"
# include "VertexShader.hpp"
# include "PixelShader.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ScopedCustomShader2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D 描画のカスタムシェーダを一時的に設定するスコープオブジェクト
	/// @remark 指定したステージのシェーダを保存・設定し、破棄時に復元します。Flush() とフレーム境界を越えて有効です。
	/// @remark 例えば、外側で両方を設定し、内側で `const ScopedCustomShader2D scope{ PixelShader{} };` とすると、
	/// 外側の頂点シェーダを保ったまま、ピクセルシェーダだけを一時的に標準の選択に戻せます。
	/// @remark 読み込みに失敗したシェーダも空になるので、設定前に読み込みの成否を確認してください。
	/// @remark 定数バッファ設定は変更・復元しません。定数バッファの復元には ScopedVSConstantBuffer2D / ScopedPSConstantBuffer2D を使用します。
	/// @remark 補助テクスチャの設定は独立しています。ScopedVSTexture2D / ScopedPSTexture2D で指定します。
	/// @remark 標準 VS 定数は先頭 48 バイトが変換行列、続く 16 バイトが float4 の ColorMul です。
	/// @remark HLSL は VS b0 の row_major float3x4、Metal は vertex buffer 1 の float3x4 として行列を読みます。
	/// @remark HLSL の mul(float3(position, 1), transform)、Metal の transform * float3(position, 1) が同次座標を返します。Z は 0、W はその結果を保持します。
	class ScopedCustomShader2D
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画状態を変更しないスコープを作成します。
		[[nodiscard]]
		ScopedCustomShader2D() = default;

		/// @brief 頂点シェーダだけを変更します。
		/// @param vs 頂点シェーダ。空の場合は頂点シェーダのカスタム設定を解除します。
		[[nodiscard]]
		explicit ScopedCustomShader2D(const VertexShader& vs);

		/// @brief ピクセルシェーダだけを変更します。
		/// @param ps ピクセルシェーダ。空の場合はピクセルシェーダのカスタム設定を解除します。
		[[nodiscard]]
		explicit ScopedCustomShader2D(const PixelShader& ps);

		/// @brief 頂点シェーダとピクセルシェーダを変更します。
		/// @param vs 頂点シェーダ。空の場合は頂点シェーダのカスタム設定を解除します。
		/// @param ps ピクセルシェーダ。空の場合はピクセルシェーダのカスタム設定を解除します。
		[[nodiscard]]
		ScopedCustomShader2D(const VertexShader& vs, const PixelShader& ps);

		/// @brief ピクセルシェーダと頂点シェーダを変更します。
		/// @param ps ピクセルシェーダ。空の場合はピクセルシェーダのカスタム設定を解除します。
		/// @param vs 頂点シェーダ。空の場合は頂点シェーダのカスタム設定を解除します。
		[[nodiscard]]
		ScopedCustomShader2D(const PixelShader& ps, const VertexShader& vs);

		/// @brief カスタムシェーダの復元を引き継ぎます。
		/// @param other ムーブ元。以後は破棄しても描画状態を変更しません。
		[[nodiscard]]
		ScopedCustomShader2D(ScopedCustomShader2D&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief このスコープで変更したカスタムシェーダの設定を元に戻します。
		~ScopedCustomShader2D();

		////////////////////////////////////////////////////////////////
		//
		//	(deleted)
		//
		////////////////////////////////////////////////////////////////

		ScopedCustomShader2D(const ScopedCustomShader2D&) = delete;

		ScopedCustomShader2D& operator =(const ScopedCustomShader2D&) = delete;

	private:

		Optional<Optional<VertexShader>> m_oldVS;

		Optional<Optional<PixelShader>> m_oldPS;

		void clear() noexcept;
	};
}
