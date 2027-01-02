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
# include "Array.hpp"
# include "PointsAndVectors.hpp"
# include "Brush2D.hpp"
# include "TriangleIndex.hpp"
# include "2DShapes.hpp"
# include "CurveQuality.hpp"

namespace s3d
{
	struct Mat3x2;
	struct Mesh2D;

	////////////////////////////////////////////////////////////////
	//
	//	Shape2D
	//
	////////////////////////////////////////////////////////////////

	/// @brief 多角形作成ユーティリティ
	/// @remark 同じ形の星を多数描く場合は、`const auto star = Shape2D::Star(12);` のように一度だけ作成し、
	/// 各位置で `star.draw(pos, color)` を呼ぶと、星ごとに頂点とインデックスの配列を作らずに済みます。
	/// @remark Image への描き込みには、頂点を順に結んだ輪郭を使います。三角形インデックスは使いません。
	class Shape2D
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Shape2D() = default;

		/// @brief 頂点配列と頂点インデックスから多角形を作成します。
		/// @param vertices 頂点配列
		/// @param indices 頂点インデックス
		[[nodiscard]]
		Shape2D(Array<Float2> vertices, Array<TriangleIndex> indices);

		/// @brief 頂点配列と頂点インデックスから多角形を作成します。
		/// @param vertices 頂点配列
		/// @param indices 頂点インデックス
		/// @param boundingRect 外接長方形
		[[nodiscard]]
		Shape2D(Array<Float2> vertices, Array<TriangleIndex> indices, const Optional<RectF>& boundingRect);

		////////////////////////////////////////////////////////////////
		//
		//	Cross
		//
		////////////////////////////////////////////////////////////////

		/// @brief × の形状を作成します。
		/// @param r 基準となる円の半径（ピクセル）
		/// @param width パーツの幅（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Cross(double r, double width, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	Plus
		//
		////////////////////////////////////////////////////////////////

		/// @brief 十字形を作成します。
		/// @param r 基準となる円の半径（ピクセル）
		/// @param width パーツの幅（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Plus(double r, double width, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	Pentagon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正五角形を作成します。
		/// @param r 外接する円の半径（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Pentagon(double r, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	Hexagon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正六角形を作成します。
		/// @param r 外接する円の半径（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Hexagon(double r, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	Ngon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正 N 角形を作成します。
		/// @param n N 角形の N (3 以上)
		/// @param r 外接する円の半径（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Ngon(uint32 n, double r, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	Star
		//
		////////////////////////////////////////////////////////////////

		/// @brief 五芒星（★）を作成します。
		/// @param r 外接する円の半径（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Star(double r, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	NStar
		//
		////////////////////////////////////////////////////////////////

		/// @brief 星形を作成します。
		/// @param n 星の先端の個数 (3 以上)
		/// @param rOuter 外側の頂点の中心からの距離（ピクセル）
		/// @param rInner 内側の頂点の中心からの距離（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D NStar(uint32 n, double rOuter, double rInner, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	Arrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 矢印を作成します。
		/// @param from 矢印の始点の座標
		/// @param to 矢印の終点の座標
		/// @param width 矢印の幅（ピクセル）
		/// @param headSize 矢印の先端部分のサイズ（ピクセル）
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Arrow(const Vec2& from, const Vec2& to, double width, const Vec2& headSize);

		/// @brief 矢印を作成します。
		/// @param line 矢印の始点と終点を表す線分
		/// @param width 矢印の幅（ピクセル）
		/// @param headSize 矢印の先端部分のサイズ（ピクセル）
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Arrow(const Line& line, double width, const Vec2& headSize);

		////////////////////////////////////////////////////////////////
		//
		//	DoubleHeadedArrow
		//
		////////////////////////////////////////////////////////////////

		/// @brief 両端にアローヘッドを持つ矢印を作成します。
		/// @param from 矢印の始点の座標
		/// @param to 矢印の終点の座標
		/// @param width 矢印の幅（ピクセル）
		/// @param headSize 矢印の先端部分のサイズ（ピクセル）
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D DoubleHeadedArrow(const Vec2& from, const Vec2& to, double width, const Vec2& headSize);

		/// @brief 両端にアローヘッドを持つ矢印を作成します。
		/// @param line 矢印の始点と終点を表す線分
		/// @param width 矢印の幅（ピクセル）
		/// @param headSize 矢印の先端部分のサイズ（ピクセル）
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D DoubleHeadedArrow(const Line& line, double width, const Vec2& headSize);

		////////////////////////////////////////////////////////////////
		//
		//	Rhombus
		//
		////////////////////////////////////////////////////////////////

		/// @brief ひし形を作成します。
		/// @param w ひし形の幅
		/// @param h ひし形の高さ
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Rhombus(double w, double h, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0);

		////////////////////////////////////////////////////////////////
		//
		//	RectBalloon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形と三角形による吹き出し形状を作成します。
		/// @param rect 長方形エリア
		/// @param target 吹き出しの先端の位置
		/// @param pointingRootRatio 吹き出しの三角形部分の大きさ [0.0, 1.0]
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D RectBalloon(const RectF& rect, const Vec2& target, double pointingRootRatio = 0.5);

		////////////////////////////////////////////////////////////////
		//
		//	Stairs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 階段の形状を作成します。
		/// @param base 階段の基準位置
		/// @param w 階段全体の幅
		/// @param h 階段全体の高さ
		/// @param steps 階段の段数
		/// @param upStairs 右上に上る向きであるか
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Stairs(const Vec2& base, double w, double h, uint32 steps, bool upStairs = true);

		////////////////////////////////////////////////////////////////
		//
		//	Crescent
		//
		////////////////////////////////////////////////////////////////

		/// @brief 三日月の形状を作成します。
		/// @param circle 元の円
		/// @param openingAngle 開く方向（ラジアン）。12 時方向が 0、時計回りが正です。
		/// @param width 円中心を通る開口方向の線で測った厚み
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 作成した形状。半径が 0、または width が 0 以下なら空の形状
		/// @see @ref circle_crescent "三日月の定義と入力条件"
		[[nodiscard]]
		static Shape2D Crescent(const Circle& circle, double openingAngle, double width, const CurveQuality& curveQuality = CurveQuality{ 1.0 });

		////////////////////////////////////////////////////////////////
		//
		//	Lens
		//
		////////////////////////////////////////////////////////////////

		/// @brief 二つの端点を共有する対称な二円弧で囲まれたレンズ形状を作成します。
		/// @param from 一方の端点
		/// @param to もう一方の端点
		/// @param halfWidth 端点を結ぶ軸から輪郭までの中央の距離
		/// @param curveQuality 大きいほど細かく分割します。既定では描画時の拡大率に依存しません。拡大率に合わせるには CurveQuality::FromSceneScaling() を指定します。
		/// @pre 入力は有限で、計算結果が double、頂点座標が float に収まること。
		/// @remark halfWidth が端点間距離の半分なら円になります。
		/// @return 作成した形状。同一点、halfWidth が 0 以下、または端点間距離の半分を超える場合は空の形状
		[[nodiscard]]
		static Shape2D Lens(const Vec2& from, const Vec2& to, double halfWidth, const CurveQuality& curveQuality = CurveQuality{ 1.0 });

		////////////////////////////////////////////////////////////////
		//
		//	Teardrop
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円と先端の凸包である、しずくの形状を作成します。
		/// @param circle 丸い膨らみの円
		/// @param tip 先端の座標
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 作成した形状。半径が 0 なら空の形状
		/// @see @ref circle_teardrop "しずくの定義と入力条件"
		[[nodiscard]]
		static Shape2D Teardrop(const Circle& circle, const Vec2& tip, const CurveQuality& curveQuality = CurveQuality{ 1.0 });

		////////////////////////////////////////////////////////////////
		//
		//	Heart
		//
		////////////////////////////////////////////////////////////////

		/// @brief ハート形を作成します。分割数はサイズに応じて自動的に決定されます。
		/// @param r 外接する円の半径（ピクセル）
		/// @param center 中心座標
		/// @param angle 時計回りの回転角度
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Heart(double r, const Vec2& center = Vec2{ 0, 0 }, double angle = 0.0, const CurveQuality& curveQuality = CurveQuality::FromSceneScaling());

		////////////////////////////////////////////////////////////////
		//
		//	Squircle
		//
		////////////////////////////////////////////////////////////////

		/// @brief 正方形と円の中間の形状 (Squircle) を作成します。
		/// @param r 円の半径
		/// @param center 中心座標
		/// @param quality 輪郭の頂点数。8 の倍数に切り上げます。
		/// @return 作成した形状。`r` が 0 以下、または `quality` が 1～65,528 の範囲外の場合は空の形状
		[[nodiscard]]
		static Shape2D Squircle(double r, const Vec2& center, uint32 quality);

		////////////////////////////////////////////////////////////////
		//
		//	Astroid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 星芒形（アステロイド）を作成します。分割数はサイズに応じて自動的に決定されます。
		/// @param center 中心座標
		/// @param a 外接する楕円の X 軸半径
		/// @param b 外接する楕円の Y 軸半径
		/// @param angle 時計回りの回転角度
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 作成した形状
		[[nodiscard]]
		static Shape2D Astroid(const Vec2& center, double a, double b, double angle = 0.0, const CurveQuality& curveQuality = CurveQuality::FromSceneScaling());

		////////////////////////////////////////////////////////////////
		//
		//	vertices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点座標の配列を返します。
		/// @return 頂点座標の配列
		[[nodiscard]]
		const Array<Float2>& vertices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	indices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点インデックスの配列を返します。
		/// @return 頂点インデックスの配列
		[[nodiscard]]
		const Array<TriangleIndex>& indices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////
		
		/// @brief 図形の外接長方形を返します。
		/// @return 図形の外接長方形
		[[nodiscard]]
		const RectF& boundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	toPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形をもとに新しい Polygon を作成します。
		/// @return 新しい Polygon
		[[nodiscard]]
		Polygon toPolygon() const;

		////////////////////////////////////////////////////////////////
		//
		//	rounded
		//
		////////////////////////////////////////////////////////////////

		/// @brief 角を丸めて作成した、新しい多角形を返します。分割数は半径に応じて自動的に決定されます。
		/// @param round 角の半径
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 新しい多角形
		[[nodiscard]]
		Polygon rounded(double round, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeMiterBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 辺を外側に拡大または内側に縮小した新しい多角形を返します。
		/// @param distance 拡大縮小の量（正の値で外側に拡大、負の値で内側に縮小）
		/// @return 拡大縮小した新しい多角形
		/// @remark 縮小時に三角形になる場合にも正しく処理されます。
		[[nodiscard]]
		Polygon computeMiterBufferPolygon(double distance) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeRoundBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を丸く太らせて作成した、新しい多角形を返します。分割数は半径に応じて自動的に決定されます。
		/// @param distance 太らせる距離
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 新しい多角形。distance が 0 以下の場合は空の多角形
		[[nodiscard]]
		Polygon computeRoundBufferPolygon(double distance, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	leftClicked, leftPressed, leftReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形が現在のフレームで左クリックされ始めたかを返します。
		/// @return 多角形が現在のフレームで左クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftClicked() const noexcept;

		/// @brief 多角形が左クリックされているかを返します。
		/// @return 多角形が左クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftPressed() const noexcept;

		/// @brief 現在のフレームで多角形への左クリックが離されたかを返します。
		/// @return 現在のフレームで多角形への左クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool leftReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rightClicked, rightPressed, rightReleased
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形が現在のフレームで右クリックされ始めたかを返します。
		/// @return 多角形が現在のフレームで右クリックされ始めた場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightClicked() const noexcept;

		/// @brief 多角形が右クリックされているかを返します。
		/// @return 多角形が右クリックされている場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightPressed() const noexcept;

		/// @brief 現在のフレームで多角形への右クリックが離されたかを返します。
		/// @return 現在のフレームで多角形への右クリックが離された場合 true, それ以外の場合は false
		[[nodiscard]]
		bool rightReleased() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	mouseOver
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形上にマウスカーソルがあるかを返します。
		/// @return 多角形上にマウスカーソルがある場合 true, それ以外の場合は false
		[[nodiscard]]
		bool mouseOver() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	paint
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 図形を移動させた位置に Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& paint(ImagePaintTarget dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 図形を移動させた位置に Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& overwrite(MutableImageView dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& paintFrame(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 図形の枠を移動させた位置に Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& paintFrame(ImagePaintTarget dst, const Vec2& offset, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& overwriteFrame(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 図形の枠を移動させた位置に Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Shape2D& overwriteFrame(MutableImageView dst, const Vec2& offset, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形を描画します。
		/// @param color 色
		/// @return *this
		const Shape2D& draw(const ColorF& color = Palette::White) const;
		
		/// @brief 図形を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param color 色
		/// @return *this
		const Shape2D& draw(const Vec2& offset, const ColorF& color = Palette::White) const;

		/// @brief 図形を描画します。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Shape2D& draw(const Brush2D& brush) const;

		/// @brief 図形を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Shape2D& draw(const Vec2& offset, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形の枠を描画します。
		/// @param thickness 枠の太さ
		/// @param color 色
		/// @return *this
		const Shape2D& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 図形の枠を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ
		/// @param color 色
		/// @return *this
		const Shape2D& drawFrame(const Vec2& offset, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 図形の枠を描画します。
		/// @param thickness 枠の太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Shape2D& drawFrame(double thickness, const Brush2D& brush) const;

		/// @brief 図形の枠を移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Shape2D& drawFrame(const Vec2& offset, double thickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawWireframe
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形を構成する三角形をワイヤフレームで描画します。
		/// @param thickness ワイヤフレームの太さ
		/// @param color 色
		/// @return *this
		const Shape2D& drawWireframe(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 図形を構成する三角形をワイヤフレームで、移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param thickness ワイヤフレームの太さ
		/// @param color 色
		/// @return *this
		const Shape2D& drawWireframe(const Vec2& offset, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 図形を構成する三角形をワイヤフレームで描画します。
		/// @param thickness ワイヤフレームの太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Shape2D& drawWireframe(double thickness, const Brush2D& brush) const;

		/// @brief 図形を構成する三角形をワイヤフレームで、移動させた位置に描画します。
		/// @param offset 座標のオフセット
		/// @param thickness ワイヤフレームの太さ
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Shape2D& drawWireframe(const Vec2& offset, double thickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	toMesh2D
		//
		////////////////////////////////////////////////////////////////

		/// @brief 図形をもとに新しい Mesh2D を作成します。
		/// @return 新しい Mesh2D
		/// @remark 各頂点の色は白に、UV 座標は `(0, 0)` に設定されます。
		/// @remark 頂点数が `Mesh2D::MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		Mesh2D toMesh2D() const;

		/// @brief 図形をもとに、指定した長方形を UV 空間に対応させた新しい Mesh2D を作成します。
		/// @param mappingRect UV 座標 `(0, 0)` から `(1, 1)` に対応させる座標空間上の長方形
		/// @return 新しい Mesh2D
		/// @remark `mappingRect` の左上が UV 座標 `(0, 0)`、右下が UV 座標 `(1, 1)` に対応します。
		/// @remark `mappingRect` の外側にある頂点の UV 座標は `[0, 1]` の範囲外になることがあります。
		/// @remark 頂点数が `Mesh2D::MaxVertexCount` を超える場合、または `mappingRect` の幅または高さが 0 の場合は空の Mesh2D を返します。
		[[nodiscard]]
		Mesh2D toMesh2D(const RectF& mappingRect) const;

		/// @brief 図形をもとに、指定した変換によって UV 座標を生成した新しい Mesh2D を作成します。
		/// @param uvTransform 頂点座標から UV 座標を計算する変換行列
		/// @return 新しい Mesh2D
		/// @remark 頂点数が `Mesh2D::MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		Mesh2D toMesh2D(const Mat3x2& uvTransform) const;

	private:

		Array<Float2> m_vertices;

		Array<TriangleIndex> m_indices;

		mutable Optional<RectF> m_boundingRect;
	};
}

# include "detail/Shape2D.ipp"
