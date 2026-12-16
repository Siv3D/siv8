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
# include "Array.hpp"
# include "BlendState.hpp"
# include "RasterizerState.hpp"
# include "SamplerState.hpp"
# include "ShaderStage.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	ScopedRenderStates2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 2D 描画のレンダーステートを一時的に変更します。
	/// @remark ブレンド、ラスタライザー、サンプラーを任意の順で組み合わせられます。
	/// 指定した状態だけを変更し、破棄時にそれぞれの直前の設定に戻します。入れ子では内側から順に破棄してください。
	/// @anchor ScopedRenderStates2D_Slots
	/// @par サンプラーの適用先
	/// `SamplerState` はピクセルシェーダのスロット 0 に適用します。ほかのスロットや頂点シェーダには `SamplerStateInfo` を使います。
	/// 配列では同じステージとスロットの組を重複させないでください。
	/// スロット番号が 1 つでも 0～7 の範囲外にある場合は、どのレンダーステートも変更せずに `Error` を送出します。
	/// @par 同じ画像を左は最近傍補間、右は既定の線形補間で拡大する例
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	Image image{ 2, 2, Palette::Skyblue };
	/// 	image[0][0] = image[1][1] = Palette::Orange;
	/// 	const Texture texture{ image };
	///
	/// 	while (System::Update())
	/// 	{
	/// 		{
	/// 			const ScopedRenderStates2D sampler{ SamplerState::ClampNearest };
	/// 			texture.scaled(150).draw(60, 150);
	/// 		}
	/// 		texture.scaled(150).draw(440, 150);
	/// 	}
	/// }
	/// @endcode
	class ScopedRenderStates2D
	{
	public:

		/// @brief 1 つのサンプラーステートとその適用先です。
		struct SamplerStateInfo
		{
			/// @brief 適用先のシェーダステージ（`ShaderStage::Vertex` または `ShaderStage::Pixel`）
			ShaderStage shaderStage;

			/// @brief ステージ内のスロット番号（0～7）
			uint32 slot;

			/// @brief 適用するサンプラーステート
			SamplerState state;
		};

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画状態を変更しないスコープを作成します。
		[[nodiscard]]
		ScopedRenderStates2D() = default;

		/// @brief ブレンドステートだけを変更します。
		/// @param blendState 描画する色と描画先の色の合成方法。加算合成には `BlendState::Additive` を使います。
		[[nodiscard]]
		explicit ScopedRenderStates2D(const BlendState& blendState);

		/// @brief ラスタライザーステートだけを変更します。
		/// @param rasterizerState 塗りつぶしやカリングなどの設定
		[[nodiscard]]
		explicit ScopedRenderStates2D(const RasterizerState& rasterizerState);

		/// @brief ピクセルシェーダのスロット 0 のサンプラーだけを変更します。
		/// @param samplerState テクスチャの補間方法や範囲外の座標の扱い
		[[nodiscard]]
		explicit ScopedRenderStates2D(const SamplerState& samplerState);

		/// @brief 指定したステージとスロットのサンプラーだけを変更します。
		/// @param samplerStateInfo 適用先とサンプラーステート
		/// @throws Error スロット番号が範囲外の場合
		[[nodiscard]]
		explicit ScopedRenderStates2D(const SamplerStateInfo& samplerStateInfo);

		/// @brief 複数のサンプラーをまとめて変更します。
		/// @param samplerStateInfos 適用先とサンプラーステートの配列。空なら何も変更しません。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		explicit ScopedRenderStates2D(const Array<SamplerStateInfo>& samplerStateInfos);


		/// @brief ブレンドステートとラスタライザーステートを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const RasterizerState& rasterizerState);

		/// @brief ブレンドステートとピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const SamplerState& samplerState);

		/// @brief ブレンドステートと指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const SamplerStateInfo& samplerStateInfo);

		/// @brief ブレンドステートと複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const Array<SamplerStateInfo>& samplerStateInfos);


		/// @brief ブレンドステートとラスタライザーステートを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const BlendState& blendState);

		/// @brief ラスタライザーステートとピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const SamplerState& samplerState);

		/// @brief ラスタライザーステートと指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const SamplerStateInfo& samplerStateInfo);

		/// @brief ラスタライザーステートと複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const Array<SamplerStateInfo>& samplerStateInfos);


		/// @brief ブレンドステートとピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerState& samplerState, const BlendState& blendState);

		/// @brief ラスタライザーステートとピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerState& samplerState, const RasterizerState& rasterizerState);


		/// @brief ブレンドステートと指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerStateInfo& samplerStateInfo, const BlendState& blendState);

		/// @brief ラスタライザーステートと指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerStateInfo& samplerStateInfo, const RasterizerState& rasterizerState);


		/// @brief ブレンドステートと複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const Array<SamplerStateInfo>& samplerStateInfos, const BlendState& blendState);

		/// @brief ラスタライザーステートと複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const Array<SamplerStateInfo>& samplerStateInfos, const RasterizerState& rasterizerState);


		/// @brief ブレンドステート、ラスタライザーステート、ピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const RasterizerState& rasterizerState, const SamplerState& samplerState);

		/// @brief ブレンドステート、ラスタライザーステート、指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const RasterizerState& rasterizerState, const SamplerStateInfo& samplerStateInfo);

		/// @brief ブレンドステート、ラスタライザーステート、複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const RasterizerState& rasterizerState, const Array<SamplerStateInfo>& samplerStateInfos);

		/// @brief ブレンドステート、ラスタライザーステート、ピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const SamplerState& samplerState, const RasterizerState& rasterizerState);

		/// @brief ブレンドステート、ラスタライザーステート、指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const SamplerStateInfo& samplerStateInfo, const RasterizerState& rasterizerState);

		/// @brief ブレンドステート、ラスタライザーステート、複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const BlendState& blendState, const Array<SamplerStateInfo>& samplerStateInfos, const RasterizerState& rasterizerState);


		/// @brief ブレンドステート、ラスタライザーステート、ピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const BlendState& blendState, const SamplerState& samplerState);

		/// @brief ブレンドステート、ラスタライザーステート、指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const BlendState& blendState, const SamplerStateInfo& samplerStateInfo);

		/// @brief ブレンドステート、ラスタライザーステート、複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const BlendState& blendState, const Array<SamplerStateInfo>& samplerStateInfos);

		/// @brief ブレンドステート、ラスタライザーステート、ピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const SamplerState& samplerState, const BlendState& blendState);

		/// @brief ブレンドステート、ラスタライザーステート、指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const SamplerStateInfo& samplerStateInfo, const BlendState& blendState);

		/// @brief ブレンドステート、ラスタライザーステート、複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const RasterizerState& rasterizerState, const Array<SamplerStateInfo>& samplerStateInfos, const BlendState& blendState);


		/// @brief ブレンドステート、ラスタライザーステート、ピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerState& samplerState, const BlendState& blendState, const RasterizerState& rasterizerState);

		/// @brief ブレンドステート、ラスタライザーステート、ピクセルシェーダのスロット 0 のサンプラーを変更します。
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerState& samplerState, const RasterizerState& rasterizerState, const BlendState& blendState);


		/// @brief ブレンドステート、ラスタライザーステート、指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerStateInfo& samplerStateInfo, const BlendState& blendState, const RasterizerState& rasterizerState);

		/// @brief ブレンドステート、ラスタライザーステート、指定スロットのサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const SamplerStateInfo& samplerStateInfo, const RasterizerState& rasterizerState, const BlendState& blendState);


		/// @brief ブレンドステート、ラスタライザーステート、複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const Array<SamplerStateInfo>& samplerStateInfos, const BlendState& blendState, const RasterizerState& rasterizerState);

		/// @brief ブレンドステート、ラスタライザーステート、複数のサンプラーを変更します。
		/// @see @ref ScopedRenderStates2D_Slots "サンプラーの適用先"
		[[nodiscard]]
		ScopedRenderStates2D(const Array<SamplerStateInfo>& samplerStateInfos, const RasterizerState& rasterizerState, const BlendState& blendState);


		/// @brief レンダーステートの復元を引き継ぎます。
		/// @param other ムーブ元。以後は破棄しても描画状態を変更しません。
		[[nodiscard]]
		ScopedRenderStates2D(ScopedRenderStates2D&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief このスコープで変更したレンダーステートを元に戻します。
		~ScopedRenderStates2D();

		////////////////////////////////////////////////////////////////
		//
		//	(deleted)
		//
		////////////////////////////////////////////////////////////////

		ScopedRenderStates2D(const ScopedRenderStates2D&) = delete;

		ScopedRenderStates2D& operator =(const ScopedRenderStates2D&) = delete;

	private:

		Optional<BlendState> m_oldBlendState;
		
		Optional<RasterizerState> m_oldRasterizerState;
		
		Array<SamplerStateInfo> m_oldSamplerStateInfos;

		void clear() noexcept;
	};
}
