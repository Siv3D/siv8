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
# include "Colors.hpp"
# include "FunctionRef.hpp"
# include "PointsAndVectors.hpp"
# include "ShadowQuality.hpp"

namespace s3d
{
	/// @brief 図形、文字、テクスチャなどの不透明度をまとめて影や単色の光彩を描く 2D レイヤー
	/// @remark 本体は影や光彩のあとに別途描きます。描画を複数回行うときは、アニメーションの更新や乱数の生成を描画関数の外で行います。
	/// @code
	/// ShadowLayer2D shadow{ Scene::Size() };
	/// const auto star = Shape2D::Star(60, { 200, 160 });
	/// const auto paint = [&]{ star.draw(Palette::Orange); };
	/// shadow.render(24, paint);
	/// while (System::Update())
	/// {
	/// 	shadow.drawShadow({ 4, 8 }, ColorF{ 0.0, 0.35 });
	/// 	shadow.drawGlow(Palette::Orange, 0.6);
	/// 	paint();
	/// }
	/// @endcode
	/// @remark drawShadow() と drawGlow() は呼び出し時の座標変換、色、クリッピングを適用し、描画先のアルファを保ちます。
	/// 位置、色、強度を変えてもぼかし直しません。
	/// @remark 透明な余白を含めて必要な範囲だけのレイヤーにすると処理が軽くなります。
	/// 単独の Circle、Rect、RectF、RoundRect、Line は各図形の drawShadow() や drawGlow() でレイヤーを使わずに描けます。
	/// 元の図柄の色を光彩に残す場合は GlowLayer2D を使います。
	class ShadowLayer2D
	{
	public:

		/// @brief 影や光彩を作るレイヤーを用意します。
		/// @param size レイヤーの論理サイズ（各辺 1～16384）。端で影や光彩が切れないように、図柄の周囲にぼかし幅の半分程度と補間のための余白を含めます。
		/// @param quality マスクの品質。レイヤーの使用中は一定です。
		/// @throws Error サイズが範囲外、または品質が無効な場合
		[[nodiscard]]
		explicit ShadowLayer2D(Size size, ShadowQuality quality = ShadowQuality::Balanced);

		ShadowLayer2D(const ShadowLayer2D&) = delete;
		ShadowLayer2D& operator =(const ShadowLayer2D&) = delete;

		/// @brief 記録したマスクと作業領域を移動します。
		/// @param other 移動元。再代入までは size() と quality() だけを呼び出せます。
		[[nodiscard]]
		ShadowLayer2D(ShadowLayer2D&& other) noexcept;

		/// @brief 記録したマスクと作業領域を移動代入します。
		/// @param other 移動元。再代入までは size() と quality() だけを呼び出せます。
		/// @return *this
		ShadowLayer2D& operator =(ShadowLayer2D&& other) noexcept;

		~ShadowLayer2D();

		/// @brief レイヤーの論理サイズを返します。
		/// @return 論理サイズ。移動元なら (0, 0)
		[[nodiscard]]
		Size size() const noexcept;

		/// @brief マスクの品質を返します。
		/// @return 指定した品質。移動元なら ShadowQuality::Balanced
		[[nodiscard]]
		ShadowQuality quality() const noexcept;

		/// @brief 品質を保って論理サイズを変更し、記録したマスクを消去します。
		/// @param size 新しい論理サイズ。同じサイズならマスクを保持します。
		/// @throws Error サイズが作成時と同じ制約を満たさない場合。元のレイヤーを保持します。
		void resize(Size size);

		/// @brief 描画結果のアルファから、影と光彩に共通のマスクを作り直します。
		/// @param blur 論理座標でのぼかし幅（0～192 の有限値）。0 ではぼかしません。ガウスぼかしの標準偏差の目安は `blur / 6` です。
		/// @param paint レイヤーの論理座標で描画する関数。その場で 1 回だけ呼びます。
		/// @pre paint の中でこのレイヤーを移動・破棄しないでください。
		/// @return *this
		/// @remark 図柄やぼかし幅が変わったときだけ呼びます。動く図柄には `shadow.render(24, paint).drawShadow({ 4, 8 });` と書けます。
		/// 内部画像は必要に応じて確保し再利用します。関数内の Graphics2D::GetDrawingSize() は内部画像のサイズです。
		/// @remark 外側の座標変換、色、クリッピング、カスタムシェーダを一時解除し、半透明の重なりも記録するブレンドで始めます。
		/// 関数内でブレンドを変更するときはアルファの書き込みが必要です。
		/// @throws Error 幅が範囲外、内部画像を作成できない、または関数内で同じレイヤーを再描画、合成、サイズ変更しようとした場合
		/// @exception ... 描画状態を復元して paint の例外を呼び出し元に伝えます。次の render() が成功するまで合成は行いません。
		ShadowLayer2D& render(double blur, FunctionRef<void()> paint);

		/// @brief 記録した影だけを描きます。未記録なら何も描きません。
		/// @param offset レイヤーの原点からの影のずれ
		/// @param color 影の色と不透明度
		/// @return *this
		/// @throws Error 同じレイヤーの render() 中の場合
		const ShadowLayer2D& drawShadow(const Vec2& offset, const ColorF& color = ColorF{ 0.0, 0.5 }) const;

		/// @brief 記録したマスクを使い、原点から単色の光彩だけを加算描画します。未記録なら何も描きません。
		/// @param color 光の色と不透明度
		/// @param intensity 光の強度（0 以上）。0 なら何も描きません。
		/// @pre 強度には有限値を指定してください。
		/// @return *this
		/// @remark 光彩を移動するには Transformer2D を使います。
		/// @throws Error 強度が負、または同じレイヤーの render() 中の場合
		const ShadowLayer2D& drawGlow(const ColorF& color, double intensity = 1.0) const;

	private:

		class ShadowLayer2DDetail;
		std::unique_ptr<ShadowLayer2DDetail> pImpl;

		ShadowLayer2DDetail& layer() const;
	};
}
