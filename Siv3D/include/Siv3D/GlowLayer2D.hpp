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
# include <memory>
# include "FunctionRef.hpp"
# include "GlowQuality.hpp"
# include "PointsAndVectors.hpp"

namespace s3d
{
	/// @brief 選んだ図形やテクスチャをまとめて発光させる 2D レイヤー
	/// @remark ループの外で `GlowLayer2D glow{ Scene::Size() };` を用意し、毎フレーム
	/// `glow.render([&]{ Circle{ Cursor::Pos(), 12 }.draw(Palette::Cyan); }).draw();` で光る円を描けます。
	/// @remark 光源を別に描く場合は drawGlow() で光だけを重ねます。どちらも描画先のアルファを保ちます。
	/// @remark 画面の一部だけを光らせるときは、光の広がりまで収まる小さなレイヤーを使うと、ぼかす面積を減らせます。
	/// 合成位置は draw() や drawGlow() を呼ぶときに Transformer2D で調整できます。
	class GlowLayer2D
	{
	public:

		/// @brief 光源を描くレイヤーを作成します。
		/// @anchor glow_layer_2d_create
		/// @param size レイヤーの論理サイズ（各辺 1 以上）。Scene のサイズ変更には resize() を使います。
		/// @param quality 光源と光彩の品質。レイヤーの使用中は一定です。
		/// @remark 既定の GlowQuality::Balanced と GlowQuality::High は、どちらも光源を等倍・4× MSAA で記録します。
		/// Balanced は光彩だけを縦横半分の解像度で保持します。
		/// @throws Error サイズや倍率が範囲外、内部画像の幅か高さが 16384 を超える、または指定した描画先を作成できない場合
		[[nodiscard]]
		explicit GlowLayer2D(Size size, GlowQuality quality = GlowQuality::Balanced);

		/// @brief 解像度倍率と MSAA を個別に指定してレイヤーを作成します。
		/// @param size レイヤーの論理サイズ
		/// @param resolutionScale 光源と光彩に共通の解像度倍率（0 より大きく 1 以下）
		/// @param samples 光源を描くときの MSAA サンプル数。このオーバーロードでは省略時に MSAA を使いません。
		/// @see @ref glow_layer_2d_create
		[[nodiscard]]
		explicit GlowLayer2D(Size size, double resolutionScale, MSAASampleCount samples = MSAASampleCount::NoMSAA);

		GlowLayer2D(const GlowLayer2D&) = delete;
		GlowLayer2D& operator =(const GlowLayer2D&) = delete;

		/// @brief 光源と作業領域を移動します。
		/// @param other 移動元。再代入までは size() と quality() だけを呼び出せます。
		[[nodiscard]]
		GlowLayer2D(GlowLayer2D&& other) noexcept;

		/// @brief 光源と作業領域を移動代入します。
		/// @param other 移動元。再代入までは size() と quality() だけを呼び出せます。
		/// @return *this
		GlowLayer2D& operator =(GlowLayer2D&& other) noexcept;

		~GlowLayer2D();

		/// @brief レイヤーの論理サイズを返します。
		/// @return 論理サイズ。移動元なら (0, 0)
		[[nodiscard]]
		Size size() const noexcept;

		/// @brief 光源と光彩の品質を返します。
		/// @return 個別に指定した場合も含め、レイヤー作成時の設定。移動元なら GlowQuality::Balanced
		[[nodiscard]]
		GlowQuality quality() const noexcept;

		/// @brief 品質設定を保って論理サイズを変更し、光源を消去します。
		/// @param size 新しい論理サイズ。同じサイズなら光源を保持します。
		/// @throws Error 作成時と同じサイズ・描画先の制約を満たさない場合。元のレイヤーを保持します。
		void resize(Size size);

		/// @brief 以前の光源を消去して描き直します。
		/// @param paint レイヤーの論理座標で光源を描く関数。その場で 1 回だけ呼びます。
		/// @pre paint の中でこのレイヤーを移動・破棄しないでください。
		/// @return *this
		/// @remark 光源が変わらない間は render() を省けます。そのまま同じ半径で光の強度だけを変えると、ぼかした画像も再利用されます。
		/// @remark 外側の座標変換、色、クリッピング、カスタムシェーダを一時解除して標準の描画状態から始めます。
		/// 光源を加算して重ねるには関数内で `ScopedRenderStates2D add{ BlendState::Additive };` を使います。
		/// @remark 関数内の `Graphics2D::GetDrawingSize()` は内部画像のサイズです。
		/// @throws Error 関数内で同じレイヤーを再描画、合成、サイズ変更しようとした場合
		/// @exception ... 描画状態を復元して paint の例外を呼び出し元に伝えます。次の render() が成功するまで合成は行いません。
		GlowLayer2D& render(FunctionRef<void()> paint);

		/// @brief 光源とその周囲の光を、原点からレイヤーの論理サイズで加算描画します。
		/// @anchor glow_layer_2d_draw
		/// @param radius 論理座標での公称ぼかし半径（0～256）。0 では光源をぼかさずに使います。
		/// @param intensity ぼかした光の強度（0 以上）。0 で光源だけを描きます。
		/// @pre 半径と強度には有限値を指定してください。
		/// @return *this
		/// @remark 座標変換、クリッピング、色倍率は合成時に適用します。光源が未設定なら何も描きません。
		/// @remark 光はレイヤーの端で切れます。図形の外側に光を広げるには描画範囲に余白を含めてください。
		/// @throws Error 半径が範囲外、強度が負、または同じレイヤーの render() 中の場合
		const GlowLayer2D& draw(double radius = 16.0, double intensity = 1.0) const;

		/// @brief 光源をぼかした光だけを加算描画します。
		/// @param radius 論理座標での公称ぼかし半径
		/// @param intensity 光の強度。0 なら何も描きません。
		/// @return *this
		/// @remark 例えば `glow.render(drawLights);` の後に盤面を描き、`glow.drawGlow(24, 0.6);` で光を重ねます。
		/// @see @ref glow_layer_2d_draw
		const GlowLayer2D& drawGlow(double radius = 16.0, double intensity = 1.0) const;

	private:

		class GlowLayer2DDetail;
		std::unique_ptr<GlowLayer2DDetail> pImpl;

		GlowLayer2DDetail& layer() const;
	};
}
