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
# include "HLSL.hpp"
# include "MSL.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	PlatformShaderDesc
	//
	////////////////////////////////////////////////////////////////

	/// @brief プラットフォーム別のシェーダ作成情報
	/// @remark `hlsl | msl` と `msl | hlsl` のどちらの順でも設定をまとめられます。この時点ではシェーダを作成しません。
	/// @remark `VertexShader` または `PixelShader` に変換するたびに、Windows では HLSL、macOS では MSL の設定からシェーダを作成します。
	/// 毎フレーム使う場合は、描画ループの前に変換し、結果を再利用します。
	class PlatformShaderDesc
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief HLSL と MSL の両方を未設定で初期化します。
		[[nodiscard]]
		PlatformShaderDesc() = default;

		/// @brief プラットフォームごとの設定を保持します。
		/// @param hlsl Windows 用の設定。Windows で変換しない場合は `none` を指定できます。
		/// @param msl macOS 用の設定。macOS で変換しない場合は `none` を指定できます。
		[[nodiscard]]
		PlatformShaderDesc(const Optional<HLSL>& hlsl, const Optional<MSL>& msl);

		////////////////////////////////////////////////////////////////
		//
		//	operator VertexShader
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対象プラットフォームの設定から頂点シェーダを作成します。
		/// @pre 対象プラットフォームの設定があること
		/// @return 作成した頂点シェーダ。作成に失敗した場合は空の VertexShader
		[[nodiscard]]
		operator VertexShader() const;

		////////////////////////////////////////////////////////////////
		//
		//	operator PixelShader
		//
		////////////////////////////////////////////////////////////////

		/// @brief 対象プラットフォームの設定からピクセルシェーダを作成します。
		/// @pre 対象プラットフォームの設定があること
		/// @return 作成したピクセルシェーダ。作成に失敗した場合は空の PixelShader
		[[nodiscard]]
		operator PixelShader() const;

	private:

		Optional<HLSL> m_hlsl;

		Optional<MSL>  m_msl;
	};
}
