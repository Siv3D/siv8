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
# include "PointsAndVectors.hpp"
# include "2DShapes.hpp"
# include "BlendState.hpp"
# include "RasterizerState.hpp"
# include "SamplerState.hpp"
# include "ShaderStage.hpp"
# include "VertexShader.hpp"
# include "PixelShader.hpp"

namespace s3d
{
	class Texture;
	struct TextStyle;
	struct Mat3x2;
	struct Mat3x3;

	namespace Graphics2D
	{
		////////////////////////////////////////////////////////////////
		//
		//	Flush
		//
		////////////////////////////////////////////////////////////////

		/// @brief 未処理の 2D 描画コマンドを発行します。
		/// @remark カスタムシェーダ・独自定数バッファを含む描画設定を保持します。GPU の処理完了は待ちません。
		/// @remark 同じ描画設定の図形はまとめて描画できるため、図形ごとに Flush() を呼ぶと描画回数が増えることがあります。
		/// MSRenderTexture::resolve() の前など、描画コマンドの発行が必要な箇所で使います。
		void Flush();

		////////////////////////////////////////////////////////////////
		//
		//	DrawTriangles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点シェーダで頂点を生成し、三角形を描画します。
		/// @param triangleCount 三角形の個数。0 の場合は何もしません。
		/// @pre triangleCount は UINT32_MAX / 3 以下である必要があります。
		/// @pre 非ゼロの場合、頂点バッファを参照せずに頂点を生成する、有効なカスタム頂点シェーダが必要です。
		/// @remark 各呼び出しの頂点 ID は 0 から triangleCount * 3 - 1 です。3 頂点ごとに一つの三角形を構成します。
		/// @remark 現在の 2D 描画設定を使います。カスタムピクセルシェーダが未設定の場合は標準の図形用シェーダを使います。
		/// @remark 座標変換と乗算カラーは頂点シェーダで適用します。標準の図形用ピクセルシェーダには乗算済みアルファの色を渡します。
		void DrawTriangles(uint32 triangleCount);

		////////////////////////////////////////////////////////////////
		//
		//	GetColorMul
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されている乗算カラーの実効値を返します。
		/// @return スコープの合成を反映した、アルファ乗算前の RGBA 乗算係数
		[[nodiscard]]
		Float4 GetColorMul();

		////////////////////////////////////////////////////////////////
		//
		//	GetColorAdd
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されている加算カラーの実効値を返します。
		/// @return スコープの合成を反映した、アルファ乗算前の RGB 加算量
		[[nodiscard]]
		Float3 GetColorAdd();

		////////////////////////////////////////////////////////////////
		//
		//	GetBlendState
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されているブレンドステートを返します。
		/// @return 現在適用されているブレンドステート
		[[nodiscard]]
		BlendState GetBlendState();

		////////////////////////////////////////////////////////////////
		//
		//	GetRasterizerState
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されているラスタライザーステートを返します。
		/// @return 現在適用されているラスタライザーステート
		[[nodiscard]]
		RasterizerState GetRasterizerState();

		////////////////////////////////////////////////////////////////
		//
		//	GetVSSamplerState
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点シェーダに現在適用されているサンプラーステートを返します。
		/// @param slot サンプラーのスロット番号（0～7）
		/// @return 頂点シェーダに現在適用されているサンプラーステート
		/// @throws Error スロット番号が範囲外の場合
		[[nodiscard]]
		SamplerState GetVSSamplerState(uint32 slot = 0);

		////////////////////////////////////////////////////////////////
		//
		//	GetPSSamplerState
		//
		////////////////////////////////////////////////////////////////

		/// @brief ピクセルシェーダに現在適用されているサンプラーステートを返します。
		/// @param slot サンプラーのスロット番号（0～7）
		/// @return ピクセルシェーダに現在適用されているサンプラーステート
		/// @throws Error スロット番号が範囲外の場合
		[[nodiscard]]
		SamplerState GetPSSamplerState(uint32 slot = 0);

		////////////////////////////////////////////////////////////////
		//
		//	GetSamplerState
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されているサンプラーステートを返します。
		/// @param shaderStage シェーダステージ
		/// @param slot サンプラーのスロット番号（0～7）
		/// @return 現在適用されているサンプラーステート
		/// @throws Error スロット番号が範囲外の場合
		[[nodiscard]]
		SamplerState GetSamplerState(ShaderStage shaderStage = ShaderStage::Pixel, uint32 slot = 0);

		////////////////////////////////////////////////////////////////
		//
		//	GetScissorRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在設定されているシザー矩形を返します。
		/// @return 描画先のピクセル座標でのシザー矩形。シザーが無効の場合は `none`
		/// @see ScopedScissorRect2D
		[[nodiscard]]
		Optional<Rect> GetScissorRect();

		////////////////////////////////////////////////////////////////
		//
		//	GetCullingRect, IsCulled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在設定されている 2D カリング矩形を返します。
		/// @return ビューポート左上を原点とする描画座標での矩形。無効の場合は `none`
		/// @remark ローカル変換やカメラを変更しても設定値は変わりません。
		/// @see ScopedCullingRect2D
		[[nodiscard]]
		Optional<RectF> GetCullingRect();

		/// @brief 現在の 2D 描画設定で、指定した範囲の描画を省略できるかを調べます。
		/// @param bounds 描画変換前の座標で、線幅や線端も含めて描画全体を囲む矩形。幅と高さは 0 以上
		/// @return カリング矩形の外にあると判断できれば true。カリングが無効、境界に接する、または判断できない場合は false
		/// @remark false でも実際に見えるとは限りません。更新や当たり判定には使わないでください。
		/// 空のカリング矩形では常に true、それ以外で射影変換やカスタム頂点シェーダを使う場合は false を返します。
		/// @see ScopedCullingRect2D
		[[nodiscard]]
		bool IsCulled(const RectF& bounds);

		////////////////////////////////////////////////////////////////
		//
		//	GetViewport
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のビューポートの設定を返します。
		/// @return 明示的に設定した矩形。描画先全体を自動で使う場合は `none`
		/// @remark 描画先全体と同じ矩形を明示的に設定した場合も、その矩形を返します。
		/// @see ScopedViewport2D
		[[nodiscard]]
		Optional<Rect> GetViewport();

		////////////////////////////////////////////////////////////////
		//
		//	GetCustomVertexShader
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されているカスタム頂点シェーダを返します。
		/// @return 現在適用されているカスタム頂点シェーダ。デフォルトの場合は none
		[[nodiscard]]
		Optional<VertexShader> GetCustomVertexShader();

		////////////////////////////////////////////////////////////////
		//
		//	GetCustomPixelShader
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されているカスタムピクセルシェーダを返します。
		/// @return 現在適用されているカスタムピクセルシェーダ。デフォルトの場合は none
		[[nodiscard]]
		Optional<PixelShader> GetCustomPixelShader();

		////////////////////////////////////////////////////////////////
		//
		//	GetLocalTransform
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されているローカル座標変換を返します。
		/// @return 現在適用されているローカル座標変換
		[[nodiscard]]
		const Mat3x2& GetLocalTransform();

		////////////////////////////////////////////////////////////////
		//
		//	GetCameraTransform
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在適用されている 2D カメラ座標変換を返します。
		/// @return 現在適用されている 2D カメラ座標変換
		[[nodiscard]]
		const Mat3x2& GetCameraTransform();

		/// @brief 現在適用されている射影変換を返します。
		/// @return スコープで合成された射影変換。Local と Camera は含みません。
		[[nodiscard]]
		const Mat3x3& GetQuadWarpTransform();

		////////////////////////////////////////////////////////////////
		//
		//	GetRMSScaling
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のローカル座標変換と 2D カメラ座標変換を合成した行列の RMS 拡大率を返します。
		/// @return 合成行列の Mat3x2::rmsScaling() の値。線形部分がゼロの場合は 0
		/// @remark 戻り値が 0 より大きいとき、線幅をこの値で割ると画面上の太さを補正できます。非一様スケールやせん断では近似になります。
		/// @remark ScopedQuadWarp2D の射影変換とシーンの高精細描画の倍率は含みません。
		[[nodiscard]]
		float GetRMSScaling() noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	GetDrawingSize, GetRenderTargetSize
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画座標で表した、現在の描画先の幅と高さを返します。
		/// @return Scene では Scene::Size()、RenderTexture / MSRenderTexture ではそのピクセル寸法
		/// @remark Local / Camera / QuadWarp の変換やビューポート設定は含みません。
		[[nodiscard]]
		Size GetDrawingSize() noexcept;

		/// @brief 現在のレンダーターゲットのサイズ（ピクセル）を返します
		/// @return 現在のレンダーターゲットのサイズ（ピクセル）
		[[nodiscard]]
		Size GetRenderTargetSize() noexcept;




		////////////////////////////////////////////////////////////////
		//
		//	SetMSDFParameters
		//
		////////////////////////////////////////////////////////////////

		/// @brief MSDF 描画用のパラメータを設定します。
		/// @param textStyle テキストスタイル
		/// @param fontBaseSize フォントの基本サイズ
		void SetMSDFParameters(const TextStyle& textStyle, int32 fontBaseSize);

	}
}

# include "detail/Graphics2D.ipp"
