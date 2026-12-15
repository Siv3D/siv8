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
# include "Texture.hpp"
# include "FloatRect.hpp"
# include "2DShapes.hpp"

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	TexturedQuad
	//
	////////////////////////////////////////////////////////////////

	/// @brief テクスチャの一部または全体を貼り付けた四角形です。
	/// @remark `draw(pos)` は四角形を `pos` だけ移動します。`drawAt(pos)` は基準点 `center` が `pos` に来るように移動します。
	/// どちらも元の四角形を変更せず、描画変換を適用する前の座標で四角形を返します。
	/// @remark `Texture::rotated()` では画像の中心、`Texture::rotatedAt()` では指定した回転中心が基準点です。
	/// `Quad` にテクスチャを貼った場合は 4 頂点の座標の平均が基準点になります。
	/// @remark UV 矩形の左上・右上・右下・左下は順に `quad.p0` ～ `quad.p3` に対応します。
	/// 頂点色の上下左右もこの順序で指定するので、回転するとグラデーションも一緒に回転します。
	/// @remark 空のテクスチャでは代替画像が表示されることがあります。表示を避けるには描画前に `texture` を確認してください。
	/// @remark 現在の描画先と同じ RenderTexture を入力に使うと、描画時に `Error` を送出します。
	/// @par 左辺の中央を画面上の定点に合わせて回す例
	/// @code
	/// # include <Siv3D.hpp>
	///
	/// void Main()
	/// {
	/// 	const Texture hand{ Image{ 200, 36, Palette::White } };
	///
	/// 	while (System::Update())
	/// 	{
	/// 		const auto arm = hand.rotatedAt(0, 18, Scene::Time());
	/// 		arm.drawAt(400, 300, Arg::left = Palette::Skyblue, Arg::right = Palette::Orange);
	/// 		Circle{ 400, 300, 8 }.draw();
	/// 	}
	/// }
	/// @endcode
	struct TexturedQuad
	{
		/// @brief 描画する四角形
		Quad quad;

		/// @brief 貼り付けるテクスチャ
		Texture texture;

		/// @brief テクスチャの使用範囲を表す UV 矩形
		FloatRect uvRect;

		/// @brief `drawAt()` で指定位置に合わせる基準点。`quad` と同じ座標系で指定します。
		Float2 center;

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空のテクスチャで構築します。描画前に各メンバを設定してください。
		[[nodiscard]]
		TexturedQuad() = default;

		/// @brief UV 矩形の各辺を指定して、テクスチャ付きの四角形を作成します。
		/// @param _texture テクスチャ
		/// @param l 左の U 座標
		/// @param t 上の V 座標
		/// @param r 右の U 座標
		/// @param b 下の V 座標
		/// @param _quad 描画する四角形
		/// @param _center `drawAt()` の基準点
		[[nodiscard]]
		TexturedQuad(const Texture& _texture, float l, float t, float r, float b, const Quad& _quad, const Float2& _center);

		/// @brief UV 矩形を指定して、テクスチャ付きの四角形を作成します。
		/// @param _texture テクスチャ
		/// @param _uvRect テクスチャの使用範囲
		/// @param _quad 描画する四角形
		/// @param _center `drawAt()` の基準点
		[[nodiscard]]
		TexturedQuad(const Texture& _texture, const FloatRect& _uvRect, const Quad& _quad, const Float2& _center);

		////////////////////////////////////////////////////////////////
		//
		//	(draw)
		//
		////////////////////////////////////////////////////////////////

		/// @brief そのままの位置に描画します。
		/// @anchor textured_quad_draw
		/// @param diffuse テクスチャに乗算する色
		/// @return メンバ `quad` への参照
		/// @remark 一時オブジェクトを描画した結果を残す場合は、`const Quad q = texture.rotated(angle).draw();` のように値で受け取ります。
		const Quad& draw(const ColorF& diffuse = Palette::White) const;

		/// @brief 4 頂点に色を指定し、そのままの位置に描画します。
		/// @see @ref textured_quad_draw "位置を指定しない描画と戻り値"
		const Quad& draw(const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 上辺と下辺に色を指定し、そのままの位置に描画します。
		/// @see @ref textured_quad_draw "位置を指定しない描画と戻り値"
		const Quad& draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 左辺と右辺に色を指定し、そのままの位置に描画します。
		/// @see @ref textured_quad_draw "位置を指定しない描画と戻り値"
		const Quad& draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した量だけ平行移動して描画します。
		/// @anchor textured_quad_offset
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @param diffuse テクスチャに乗算する色
		/// @return 平行移動後の四角形
		Quad draw(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 4 頂点に色を指定し、指定した量だけ平行移動して描画します。
		/// @see @ref textured_quad_offset "移動量の指定と戻り値"
		Quad draw(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 上辺と下辺に色を指定し、指定した量だけ平行移動して描画します。
		/// @see @ref textured_quad_offset "移動量の指定と戻り値"
		Quad draw(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 左辺と右辺に色を指定し、指定した量だけ平行移動して描画します。
		/// @see @ref textured_quad_offset "移動量の指定と戻り値"
		Quad draw(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した量だけ平行移動して描画します。
		/// @param pos 四角形の移動量
		/// @param diffuse テクスチャに乗算する色
		/// @return 平行移動後の四角形
		Quad draw(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 4 頂点に色を指定し、指定した量だけ平行移動して描画します。
		/// @see @ref textured_quad_offset "移動量の指定と戻り値"
		Quad draw(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 上辺と下辺に色を指定し、指定した量だけ平行移動して描画します。
		/// @see @ref textured_quad_offset "移動量の指定と戻り値"
		Quad draw(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 左辺と右辺に色を指定し、指定した量だけ平行移動して描画します。
		/// @see @ref textured_quad_offset "移動量の指定と戻り値"
		Quad draw(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 基準点を指定位置に合わせて描画します。
		/// @anchor textured_quad_draw_at
		/// @param x 基準点の移動先の X 座標
		/// @param y 基準点の移動先の Y 座標
		/// @param diffuse テクスチャに乗算する色
		/// @return `quad` を `Vec2{ x, y } - center` だけ平行移動した四角形
		Quad drawAt(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 4 頂点に色を指定し、基準点を指定位置に合わせて描画します。
		/// @see @ref textured_quad_draw_at "基準点の配置と戻り値"
		Quad drawAt(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 上辺と下辺に色を指定し、基準点を指定位置に合わせて描画します。
		/// @see @ref textured_quad_draw_at "基準点の配置と戻り値"
		Quad drawAt(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 左辺と右辺に色を指定し、基準点を指定位置に合わせて描画します。
		/// @see @ref textured_quad_draw_at "基準点の配置と戻り値"
		Quad drawAt(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 基準点を指定位置に合わせて描画します。
		/// @param pos 基準点の移動先
		/// @param diffuse テクスチャに乗算する色
		/// @return `quad` を `pos - center` だけ平行移動した四角形
		Quad drawAt(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 4 頂点に色を指定し、基準点を指定位置に合わせて描画します。
		/// @see @ref textured_quad_draw_at "基準点の配置と戻り値"
		Quad drawAt(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 上辺と下辺に色を指定し、基準点を指定位置に合わせて描画します。
		/// @see @ref textured_quad_draw_at "基準点の配置と戻り値"
		Quad drawAt(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 左辺と右辺に色を指定し、基準点を指定位置に合わせて描画します。
		/// @see @ref textured_quad_draw_at "基準点の配置と戻り値"
		Quad drawAt(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;
	};
}
