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
# include "Anchor.hpp"
# include "Texture.hpp"
# include "FloatRect.hpp"

namespace s3d
{
	/// @brief テクスチャの参照範囲と描画サイズを組み合わせた部分テクスチャです。
	/// @remark 透明な余白が広い画像は、Texture::operator() で必要な部分だけを指定すると描画面積を減らせます。
	/// 元のテクスチャを共有するため、切り出した画像の作成や転送は不要です。
	/// @remark `scaled()` や `resized()` は描画サイズを、`mirrored()` や `flipped()` は UV の向きを変えた新しい部分テクスチャを返します。
	/// `draw()` と `drawAt()` は描画時の座標変換を適用する前の矩形を返します。描画せずに同じ矩形を得るには `region()` と `regionAt()` を使います。
	///
	/// @par 拡大後にもう一度切り出す
	/// `texture` の一部を 2 倍に拡大し、その中央を切り出します。
	/// @code
	/// const auto part = texture(40, 20, 80, 40).scaled(2); // 描画サイズは 160×80
	/// const auto center = part(40, 0, 80, 80); // 元画像の (60, 20, 40, 40) を 80×80 で描く範囲
	/// @endcode
	struct TextureRegion
	{
		/// @brief 参照するテクスチャ
		Texture texture;

		/// @brief 描画起点と、そこから幅・高さだけ進んだ点に対応する UV 座標（端点）
		/// @remark 画像全体は `{ 0, 0, 1, 1 }` です。左右の値を入れ替えると左右反転、上下の値を入れ替えると上下反転します。
		FloatRect uvRect{ 0.0f, 0.0f, 0.0f, 0.0f };

		/// @brief 描画時の幅と高さ（ピクセル）
		/// @remark 通常、`draw()` の描画起点は左上です。幅が負なら起点から左に、高さが負なら上に広がります。
		/// 負の軸では画像と頂点色の並びがともに反転します。`mirrored()` と `flipped()` は画像だけを反転します。
		/// `region()`、`regionAt()`、`draw()`、`drawAt()` の戻り値も幅と高さの符号を保ちます。
		Float2 size{ 0.0f, 0.0f };

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ。空の部分テクスチャを作成します。
		[[nodiscard]]
		TextureRegion() = default;

		/// @brief テクスチャ全体を元のサイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		[[nodiscard]]
		TextureRegion(const Texture& _texture);

		/// @brief テクスチャ全体を指定サイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		/// @param width 描画する幅（ピクセル）
		/// @param height 描画する高さ（ピクセル）
		[[nodiscard]]
		TextureRegion(const Texture& _texture, double width, double height);

		/// @brief テクスチャ全体を指定サイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		/// @param _size 描画する幅と高さ（ピクセル）
		[[nodiscard]]
		TextureRegion(const Texture& _texture, const SizeF& _size);

		/// @brief UV 座標で指定した範囲を指定サイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		/// @param l 左端の U 座標
		/// @param t 上端の V 座標
		/// @param r 右端の U 座標
		/// @param b 下端の V 座標
		/// @param width 描画する幅（ピクセル）
		/// @param height 描画する高さ（ピクセル）
		[[nodiscard]]
		TextureRegion(const Texture& _texture, float l, float t, float r, float b, double width, double height);

		/// @brief UV 座標で指定した範囲を指定サイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		/// @param l 左端の U 座標
		/// @param t 上端の V 座標
		/// @param r 右端の U 座標
		/// @param b 下端の V 座標
		/// @param _size 描画する幅と高さ（ピクセル）
		[[nodiscard]]
		TextureRegion(const Texture& _texture, float l, float t, float r, float b, const SizeF& _size);

		/// @brief UV 座標で指定した範囲を指定サイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		/// @param _uvRect 左・上・右・下の UV 座標（端点）
		/// @param width 描画する幅（ピクセル）
		/// @param height 描画する高さ（ピクセル）
		[[nodiscard]]
		TextureRegion(const Texture& _texture, const FloatRect& _uvRect, double width, double height);

		/// @brief UV 座標で指定した範囲を指定サイズで描く部分テクスチャを作成します。
		/// @param _texture 参照するテクスチャ
		/// @param _uvRect 左・上・右・下の UV 座標（端点）
		/// @param _size 描画する幅と高さ（ピクセル）
		[[nodiscard]]
		TextureRegion(const Texture& _texture, const FloatRect& _uvRect, const SizeF& _size);

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の TextureRegion と内容を交換します。
		/// @param other 別の TextureRegion
		void swap(TextureRegion& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	region
		//
		////////////////////////////////////////////////////////////////

		/// @brief `draw()` での配置領域を描画せずに求めます。
		/// @param x 描画起点の X 座標
		/// @param y 描画起点の Y 座標
		/// @return 座標変換前の描画領域
		[[nodiscard]]
		RectF region(double x, double y) const noexcept;

		/// @brief `draw()` での配置領域を描画せずに求めます。
		/// @param pos 描画起点の座標
		/// @return 座標変換前の描画領域
		[[nodiscard]]
		RectF region(Vec2 pos = Vec2{ 0, 0 }) const noexcept;

		/// @brief `drawAt()` での配置領域を描画せずに求めます。
		/// @param x 中心の X 座標
		/// @param y 中心の Y 座標
		/// @return 座標変換前の描画領域
		[[nodiscard]]
		RectF regionAt(double x, double y) const noexcept;

		/// @brief `drawAt()` での配置領域を描画せずに求めます。
		/// @param pos 中心の座標
		/// @return 座標変換前の描画領域
		[[nodiscard]]
		RectF regionAt(Vec2 pos) const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	stretched
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右と上下の各辺を指定量だけ動かした部分テクスチャを返します。
		/// @anchor texture_region_stretch
		/// @param x 左右それぞれの追加幅（ピクセル）
		/// @param y 上下それぞれの追加高さ（ピクセル）
		/// @return 拡大率と向きを保ち、参照範囲と描画サイズを変えた部分テクスチャ
		/// @remark 現在の描画座標で、正の値は外側へ、負の値は内側へ各辺を動かします。
		/// 例えば 2 倍に拡大した後の `stretched(10, 0)` は、元画像で左右 5 ピクセルずつ参照範囲を広げます。
		/// 元の UV 範囲を越えても切り詰めません。元の幅か高さが 0、または縮めて一辺の長さが 0 以下になる場合は、
		/// テクスチャと UV 座標を保ち、描画サイズを `{ 0, 0 }` にします。
		[[nodiscard]]
		TextureRegion stretched(double x, double y) const;

		/// @brief 左右と上下の各辺を指定量だけ動かした部分テクスチャを返します。
		/// @param _size 左右それぞれの追加幅と上下それぞれの追加高さ（ピクセル）
		/// @return 参照範囲と描画サイズを変えた部分テクスチャ
		/// @see @ref texture_region_stretch "各辺の移動量と描画サイズの条件"
		[[nodiscard]]
		TextureRegion stretched(Vec2 _size) const;

		/// @brief 上、右、下、左の順に各辺の移動量を指定します。
		/// @param top 上側の追加高さ（ピクセル）
		/// @param right 右側の追加幅（ピクセル）
		/// @param bottom 下側の追加高さ（ピクセル）
		/// @param left 左側の追加幅（ピクセル）
		/// @return 参照範囲と描画サイズを変えた部分テクスチャ
		/// @remark 反転後に見える各辺を基準にします。幅が負の場合、`left` は描画起点から幅だけ進んだ側に適用されます。
		/// @see @ref texture_region_stretch "各辺の移動量と描画サイズの条件"
		[[nodiscard]]
		TextureRegion stretched(double top, double right, double bottom, double left) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const ColorF& diffuse = Palette::White) const;

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 位置 (0, 0) に部分テクスチャを描画します。
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 描画起点の X 座標
		/// @param y 描画起点の Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 描画起点の X 座標
		/// @param y 描画起点の Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 描画起点の X 座標
		/// @param y 描画起点の Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param x 描画起点の X 座標
		/// @param y 描画起点の Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 描画起点の座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 描画起点の座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 描画起点の座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置に部分テクスチャを描画します。
		/// @param pos 描画起点の座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param x アンカーの X 座標
		/// @param y アンカーの Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定したアンカーを基準に部分テクスチャを描画します。
		/// @param anchor 指定座標に合わせる画像上の基準位置
		/// @param pos アンカーの座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF draw(Anchor anchor, const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(double x, double y, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param diffuse 描画時に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param topLeftColor 描画時に左上の頂点に乗算する色
		/// @param topRightColor 描画時に右上の頂点に乗算する色
		/// @param bottomRightColor 描画時に右下の頂点に乗算する色
		/// @param bottomLeftColor 描画時に左下の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, const ColorF& topLeftColor, const ColorF& topRightColor, const ColorF& bottomRightColor, const ColorF& bottomLeftColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param topColor 描画時に上側の頂点に乗算する色
		/// @param bottomColor 描画時に下側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, Arg::top_<ColorF> topColor, Arg::bottom_<ColorF> bottomColor) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画します。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param leftColor 描画時に左側の頂点に乗算する色
		/// @param rightColor 描画時に右側の頂点に乗算する色
		/// @return 部分テクスチャが描画された領域
		RectF drawAt(const Vec2& pos, Arg::left_<ColorF> leftColor, Arg::right_<ColorF> rightColor) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawCover
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の縦横比を保って矩形全体を覆うように拡大縮小し、中央を残して描画します。
		/// @param rect 描画先の矩形
		/// @param diffuse 描画時に乗算する色
		/// @return rect。描画しない場合は rect.pos を左上とする幅・高さ 0 の矩形
		/// @remark 縦横比は size の絶対値を基準とします。UV の反転と負の描画サイズによる反転を維持します。
		/// @see @ref texture_draw_cover "切り抜き、座標系、空の領域の扱い"
		RectF drawCover(const RectF& rect, const ColorF& diffuse = Palette::White) const;

		/// @brief 現在の縦横比を保って矩形全体を覆うように拡大縮小し、指定した基準位置を残して描画します。
		/// @param rect 描画先の矩形
		/// @param anchor 反転を適用した画像で残す基準位置。指定した側の画像端と rect の辺を揃えます。
		/// @param diffuse 描画時に乗算する色
		/// @return rect。描画しない場合は rect.pos を左上とする幅・高さ 0 の矩形
		/// @see drawCover(const RectF&, const ColorF&) const
		/// @see @ref texture_draw_cover "切り抜き、座標系、空の領域の扱い"
		RectF drawCover(const RectF& rect, Anchor anchor, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawClipped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @remark 負の描画サイズは draw() と同じ向きで描画します。
		/// @param x 部分テクスチャの描画起点の X 座標
		/// @param y 部分テクスチャの描画起点の Y 座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawClipped(double x, double y, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param pos 部分テクスチャの描画起点の座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawAtClipped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param x 部分テクスチャの中心を配置する X 座標
		/// @param y 部分テクスチャの中心を配置する Y 座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawAtClipped(double x, double y, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		/// @brief 指定した位置を中心に部分テクスチャを描画し、指定矩形の外側を切り落とします。
		/// @param pos 部分テクスチャの中心を配置する座標
		/// @param clipRect 描画を残す矩形
		/// @param diffuse 描画時に乗算する色
		/// @return 変換前のクリップ後の領域
		/// @see @ref texture_draw_clipped "座標系と空の領域の扱い"
		RectF drawAtClipped(const Vec2& pos, const RectF& clipRect, const ColorF& diffuse = Palette::White) const;

		////////////////////////////////////////////////////////////////
		//
		//	mirrored
		//
		////////////////////////////////////////////////////////////////

		/// @brief 左右反転した部分テクスチャを返します。
		/// @return 描画サイズを保ち、両端の U 座標を入れ替えた部分テクスチャ
		[[nodiscard]]
		TextureRegion mirrored() const;

		/// @brief 指定に応じて左右反転した部分テクスチャを返します。
		/// @param doMirror `true` で左右反転
		/// @return 反転後の部分テクスチャ。`false` の場合は元の部分テクスチャのコピー
		[[nodiscard]]
		TextureRegion mirrored(bool doMirror) const;

		////////////////////////////////////////////////////////////////
		//
		//	flipped
		//
		////////////////////////////////////////////////////////////////

		/// @brief 上下反転した部分テクスチャを返します。
		/// @return 描画サイズを保ち、両端の V 座標を入れ替えた部分テクスチャ
		[[nodiscard]]
		TextureRegion flipped() const;

		/// @brief 指定に応じて上下反転した部分テクスチャを返します。
		/// @param doFlip `true` で上下反転
		/// @return 反転後の部分テクスチャ。`false` の場合は元の部分テクスチャのコピー
		[[nodiscard]]
		TextureRegion flipped(bool doFlip) const;

		////////////////////////////////////////////////////////////////
		//
		//	scaled
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の描画サイズを基準に縦横を同じ倍率で拡縮します。
		/// @param s 縦横共通の倍率
		/// @return 参照範囲を保ち、描画サイズに倍率を掛けた部分テクスチャ
		[[nodiscard]]
		TextureRegion scaled(double s) const;

		/// @brief 現在の描画サイズを基準に縦横を別々の倍率で拡縮します。
		/// @param sx 横方向の倍率
		/// @param sy 縦方向の倍率
		/// @return 参照範囲を保ち、描画サイズに倍率を掛けた部分テクスチャ
		[[nodiscard]]
		TextureRegion scaled(double sx, double sy) const;

		/// @brief 現在の描画サイズを基準に縦横を別々の倍率で拡縮します。
		/// @param s 横方向と縦方向の倍率
		/// @return 参照範囲を保ち、描画サイズに倍率を掛けた部分テクスチャ
		[[nodiscard]]
		TextureRegion scaled(SizeF s) const;

		////////////////////////////////////////////////////////////////
		//
		//	resized
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の描画サイズの縦横比を保ち、長辺を指定して拡縮します。
		/// @param _size 長辺の長さ（ピクセル）。負の値を指定すると両軸を反転します。
		/// @return UV 座標を保った部分テクスチャ。現在の描画サイズが 200×100 なら `resized(80)` で 80×40 になります。
		/// @remark 正の値では幅と高さの符号を保ちます。元の幅か高さが 0 の場合は描画サイズを `{ 0, 0 }` にします。
		/// 正方形にするには `resized(80, 80)`、拡大を避けるには `fitted(80, AllowUpscaling::No)` を使います。
		[[nodiscard]]
		TextureRegion resized(double _size) const;

		/// @brief 描画する幅と高さを指定します。
		/// @param width 描画する幅（ピクセル）
		/// @param height 描画する高さ（ピクセル）
		/// @return 参照範囲を保ち、指定サイズに変えた部分テクスチャ
		[[nodiscard]]
		TextureRegion resized(double width, double height) const;

		/// @brief 描画するサイズを指定します。
		/// @param _size 描画する幅と高さ（ピクセル）
		/// @return 参照範囲を保ち、指定サイズに変えた部分テクスチャ
		[[nodiscard]]
		TextureRegion resized(SizeF _size) const;

		////////////////////////////////////////////////////////////////
		//
		//	fitted
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の縦横比を保ち、正方形の枠内に全体を収めます。
		/// @param size 枠の一辺の長さ（ピクセル）
		/// @param allowUpscaling 拡大を許可するか。`AllowUpscaling::No` で拡大を防げます。
		/// @return 指定した条件で枠内に収まる最大の部分テクスチャ
		/// @see @ref texture_region_fit "描画サイズの条件"
		[[nodiscard]]
		TextureRegion fitted(double size, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		/// @brief 現在の縦横比を保ち、指定サイズの枠内に全体を収めます。
		/// @param width 枠の幅（ピクセル）
		/// @param height 枠の高さ（ピクセル）
		/// @param allowUpscaling 拡大を許可するか。`AllowUpscaling::No` で拡大を防げます。
		/// @return 指定した条件で枠内に収まる最大の部分テクスチャ
		/// @anchor texture_region_fit
		/// @remark 枠の幅と高さには 0 以上の値を指定します。テクスチャと UV 座標は変わりません。
		/// 現在の幅と高さの絶対値から縦横比を求め、それぞれの符号を保ちます。
		/// 現在の幅または高さが 0 の場合は、描画サイズを `{ 0, 0 }` にします。
		/// @see @ref texture_draw_cover "枠全体を覆うように描画する場合"
		[[nodiscard]]
		TextureRegion fitted(double width, double height, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		/// @brief 現在の縦横比を保ち、指定サイズの枠内に全体を収めます。
		/// @param size 枠の幅と高さ（ピクセル）
		/// @param allowUpscaling 拡大を許可するか。`AllowUpscaling::No` で拡大を防げます。
		/// @return 指定した条件で枠内に収まる最大の部分テクスチャ
		/// @see @ref texture_region_fit "描画サイズの条件"
		[[nodiscard]]
		TextureRegion fitted(const SizeF& size, AllowUpscaling allowUpscaling = AllowUpscaling::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	operator ()
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の描画サイズを基準に正方形を切り出します。
		/// @param x 範囲の始点の X 座標
		/// @param y 範囲の始点の Y 座標
		/// @param _size 正方形の一辺の長さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_region_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double _size) const;

		/// @brief 現在の描画サイズを基準に矩形を切り出します。
		/// @anchor texture_region_crop
		/// @param x 範囲の始点の X 座標
		/// @param y 範囲の始点の Y 座標
		/// @param w 範囲の幅（ピクセル）
		/// @param h 範囲の高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @remark 描画起点を原点とし、拡縮や反転を反映した UV 座標を求めます。
		/// 幅が負の場合は原点から左へ、高さが負の場合は上へ切り出せます。
		/// 例えば描画サイズが `{ -80, 40 }` なら `region(0, 0, -80, 40)` で同じ UV 座標の全域を得ます。
		/// 指定範囲が部分テクスチャをはみ出すと、元の UV 範囲の外まで参照します。
		/// 現在の描画サイズの幅または高さが 0 の場合は、テクスチャと UV 座標を保ち、描画サイズを `{ 0, 0 }` にします。
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, double w, double h) const;

		/// @brief 現在の描画サイズを基準に矩形を切り出します。
		/// @param xy 範囲の始点の座標
		/// @param w 範囲の幅（ピクセル）
		/// @param h 範囲の高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_region_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double w, double h) const;

		/// @brief 現在の描画サイズを基準に矩形を切り出します。
		/// @param x 範囲の始点の X 座標
		/// @param y 範囲の始点の Y 座標
		/// @param _size 範囲の幅と高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_region_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(double x, double y, const SizeF& _size) const;

		/// @brief 現在の描画サイズを基準に正方形を切り出します。
		/// @param xy 範囲の始点の座標
		/// @param _size 正方形の一辺の長さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_region_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, double _size) const;

		/// @brief 現在の描画サイズを基準に矩形を切り出します。
		/// @param xy 範囲の始点の座標
		/// @param _size 範囲の幅と高さ（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_region_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const Vec2& xy, const SizeF& _size) const;

		/// @brief 現在の描画サイズを基準に矩形を切り出します。
		/// @param rect 切り出す矩形（ピクセル）
		/// @return 指定した幅と高さを描画サイズとする部分テクスチャ
		/// @see @ref texture_region_crop "切り出しの座標系と範囲"
		[[nodiscard]]
		TextureRegion operator ()(const RectF& rect) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画領域の中心を軸に回転した四角形を返します。
		/// @param angle 時計回りの回転角度（ラジアン）
		/// @return 回転後のテクスチャ付き四角形
		[[nodiscard]]
		TexturedQuad rotated(double angle) const;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点を軸に回転した四角形を返します。
		/// @param x 回転中心の X 座標
		/// @param y 回転中心の Y 座標
		/// @param angle 時計回りの回転角度（ラジアン）
		/// @return 回転後のテクスチャ付き四角形。`drawAt()` で回転中心の配置先を指定できます。
		/// @remark 回転中心は描画起点からのピクセル座標で指定します。例えば描画サイズが 80×40 のとき、右下は `(80, 40)` です。
		[[nodiscard]]
		TexturedQuad rotatedAt(double x, double y, double angle) const;

		/// @brief 指定した点を軸に回転した四角形を返します。
		/// @param pos 回転中心の座標
		/// @param angle 時計回りの回転角度（ラジアン）
		/// @return 回転後のテクスチャ付き四角形。`drawAt()` で回転中心の配置先を指定できます。
		/// @remark 回転中心は描画起点からのピクセル座標で指定します。例えば描画サイズが 80×40 のとき、右下は `(80, 40)` です。
		[[nodiscard]]
		TexturedQuad rotatedAt(const Vec2& pos, double angle) const;

		////////////////////////////////////////////////////////////////
		//
		//	rounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 部分テクスチャの角を丸めます。
		/// @param r 角の半径（ピクセル）。絶対値を使い、描画サイズの短辺の長さの半分を上限とします。
		/// @return 参照範囲と描画サイズを保ったテクスチャ付き角丸長方形
		[[nodiscard]]
		TexturedRoundRect rounded(double r) const;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの TextureRegion を入れ替えます。
		/// @param lhs 一方の TextureRegion
		/// @param rhs もう一方の TextureRegion
		friend void swap(TextureRegion& lhs, TextureRegion& rhs) noexcept
		{
			lhs.swap(rhs);
		}
	};
}
