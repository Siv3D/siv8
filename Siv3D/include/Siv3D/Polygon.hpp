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
# include "Array.hpp"
# include "Common.hpp"
# include "Geometry2D/Geometry2DConcepts.hpp"
# include "Optional.hpp"
# include "PointsAndVectors.hpp"
# include "Brush2D.hpp"
# include "2DShapes.hpp"
# include "StringView.hpp"
# include "TriangleIndex.hpp"
# include "PolygonFailureType.hpp"
# include "CurveQuality.hpp"
# include "PredefinedYesNo.hpp"

namespace s3d
{
	struct Mat3x2;
	struct Mesh2D;
	////////////////////////////////////////////////////////////////
	//
	//	Polygon
	//
	////////////////////////////////////////////////////////////////

	/// @brief 多角形（穴をもつことも可能）
	/// @remark 幾何判定では outer() と inners() の頂点座標が表す領域を使います。外周と穴の境界を含み、穴の内部は含みません。
	/// @remark 外周は、末尾から先頭へ戻る辺を含む符号付き面積の 2 倍 `Σ(x[i] * y[i+1] - x[i+1] * y[i])` が正になる順序で指定します。画面座標では時計回りに見える順序です。
	/// @remark 各穴は、同じ式の値が負になる順序で指定します。画面座標では反時計回りに見える順序です。各輪郭では先頭頂点を末尾に重複させません。
	/// @remark 向きは Geometry2D::IsClockwise() で判定できます。単純な非退化輪郭の向きだけを変える場合は頂点列を reverse() します。これは自己交差や重複点の修復にはなりません。
	/// @remark 三角形のインデックスを指定せずに輪郭から構築するとき、外周とすべての穴の合計頂点数が 65,535 を超えると、`SkipValidation::Yes` でも空の Polygon になります。
	/// @remark 構築前に Validate() を使うと WrongOrientation、SelfIntersections などの失敗理由を調べられます。Correct() は形状を修復し、複数の多角形を返す場合があります。Loft などで頂点の対応を保ちたい場合、Correct() による修復を単なる向きの反転の代用にしないでください。
	/// @remark 拡縮で点・線分に縮退しても、空の Polygon にはなりません。
	/// @remark 変形後も面積を持つ場合は、外周・穴の向きを維持します。向きが反転する拡縮では、各輪郭の先頭頂点を保って残りの頂点順を反転します。
	/// @code
	/// const Polygon polygon{ Array<Vec2>{
	///     { 0.0, 0.0 }, { 1.0, 0.0 }, { 1.0, 1.0 }, { 0.0, 1.0 }
	/// } };
	/// @endcode
	class Polygon
	{
	private:

		class PolygonDetail;

	public:

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デフォルトコンストラクタ
		[[nodiscard]]
		Polygon();

		/// @brief 多角形をコピーして作成します。
		/// @param other コピーする多角形
		[[nodiscard]]
		Polygon(const Polygon& other);

		/// @brief 多角形をムーブして作成します。
		/// @param other ムーブする多角形
		[[nodiscard]]
		Polygon(Polygon&& other) noexcept;

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		explicit Polygon(std::initializer_list<Vec2> outer, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		explicit Polygon(std::span<const Vec2> outer, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::initializer_list<Vec2> outer, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::span<const Vec2> outer, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 穴を構成する頂点配列（反時計回り）の配列
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::initializer_list<Vec2> outer, Array<Array<Vec2>> holes, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 穴を構成する頂点配列（反時計回り）の配列
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::span<const Vec2> outer, Array<Array<Vec2>> holes, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 穴を構成する頂点配列（反時計回り）の配列
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::initializer_list<Vec2> outer, Array<Array<Vec2>> holes, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 穴を構成する頂点配列（反時計回り）の配列
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::span<const Vec2> outer, Array<Array<Vec2>> holes, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param indices 三角形分割の頂点インデックス
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::initializer_list<Vec2> outer, Array<TriangleIndex> indices, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param indices 三角形分割の頂点インデックス
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::span<const Vec2> outer, Array<TriangleIndex> indices, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 穴を構成する頂点配列（反時計回り）の配列
		/// @param vertices すべての頂点
		/// @param indices 三角形分割の頂点インデックス
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::initializer_list<Vec2> outer, Array<Array<Vec2>> holes, Array<Float2> vertices, Array<TriangleIndex> indices, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 穴を構成する頂点配列（反時計回り）の配列
		/// @param vertices すべての頂点
		/// @param indices 三角形分割の頂点インデックス
		/// @param boundingRect バウンディングボックス
		/// @param skipValidation 頂点の位置の妥当性を検証しない場合は `SkipValidation::Yes`
		[[nodiscard]]
		Polygon(std::span<const Vec2> outer, Array<Array<Vec2>> holes, Array<Float2> vertices, Array<TriangleIndex> indices, const RectF& boundingRect, SkipValidation skipValidation = SkipValidation::No);

		/// @brief 多角形を作成します。
		/// @param shape 2D 形状
		[[nodiscard]]
		Polygon(const Shape2D& shape);

		////////////////////////////////////////////////////////////////
		//
		//	(destructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief デストラクタ
		~Polygon();

		////////////////////////////////////////////////////////////////
		//
		//	operator =
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形をコピー代入します。
		/// @param other コピーする多角形
		/// @return *this
		Polygon& operator =(const Polygon& other);

		/// @brief 多角形をムーブ代入します。
		/// @param other ムーブする多角形
		/// @return *this
		Polygon& operator =(Polygon&& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を別の多角形と交換します。
		/// @param other 交換する多角形
		void swap(Polygon& other) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形が空であるかを返します。
		/// @return  多角形が空である場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	operator bool
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形が空ではないかを返します。
		/// @return 多角形が空でない場合 true, それ以外の場合は false
		[[nodiscard]]
		explicit operator bool() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	hasHoles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形が穴を持っているかを返します。
		/// @return 穴を持つ場合 true, それ以外の場合は false
		[[nodiscard]]
		bool hasHoles() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	holeCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形が持つ穴の個数を返します。
		/// @return 多角形が持つ穴の個数
		[[nodiscard]]
		size_t holeCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	outer
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の外周の頂点配列を返します。
		/// @return 多角形の外周の頂点配列
		[[nodiscard]]
		const Array<Vec2>& outer() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	inners
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の穴を構成する頂点配列を返します。
		/// @return 多角形の穴を構成する頂点配列
		[[nodiscard]]
		const Array<Array<Vec2>>& inners() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形のすべての頂点を返します。
		/// @remark 描画用の頂点配列です。outer() と inners() を連結した順序とは限りません。拡縮による反転でもこの配列順は変わりません。
		/// @return 多角形のすべての頂点
		[[nodiscard]]
		const Array<Float2>& vertices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	indices
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の三角形分割のすべての頂点インデックスを返します。
		/// @remark `vertices()` の戻り値に対応します。
		/// @return 多角形の三角形分割のすべての頂点インデックス
		[[nodiscard]]
		const Array<TriangleIndex>& indices() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	boundingRect
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形のバウンディングボックスを返します。
		/// @remark バウンディングボックスは計算済みであるため、この関数のコストは小さいです。
		/// @return 多角形のバウンディングボックス
		[[nodiscard]]
		const RectF& boundingRect() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	triangleCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の三角形分割での三角形の個数を返します。
		/// @remark 三角形分割は計算済みであるため、この関数のコストは小さいです。
		/// @return 三角形の個数
		[[nodiscard]]
		size_t triangleCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	triangleAtIndex
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の三角形分割での、個々の三角形を返します。
		/// @param index 三角形のインデックス。0 以上 `(triangleCount() - 1)` 以下
		/// @return 三角形
		[[nodiscard]]
		Triangle triangleAtIndex(size_t index) const;

		////////////////////////////////////////////////////////////////
		//
		//	clear
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を空にします。
		void clear();

		////////////////////////////////////////////////////////////////
		//
		//	addHole
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形に穴を追加します。
		/// @param rect 穴の形状
		/// @return 穴の追加に成功した場合は `true`、失敗した場合は `false`
		/// @anchor polygon_add_hole_limit
		/// @remark すべての addHole() と addHoles() は、外周と追加後のすべての穴の合計頂点数が 65,535 を超える場合、元の多角形を変更せずに `false` を返します。
		bool addHole(const RectF& rect);

		/// @brief 多角形に穴を追加します。
		/// @param triangle 穴の形状
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const Triangle& triangle);

		/// @brief 多角形に穴を追加します。
		/// @param quad 穴の形状
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const Quad& quad);

		/// @brief 多角形に円形の穴を追加します。
		/// @param circle 穴の形状
		/// @param pointsPerCircle 円を近似する頂点数
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const Circle& circle, const PointsPerCircle& pointsPerCircle);

		/// @brief 多角形に円形の穴を追加します。
		/// @param circle 穴の形状
		/// @param curveQuality 円を近似する品質係数
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const Circle& circle, const CurveQuality& curveQuality = CurveQuality{ 1.0 });

		/// @brief 多角形に楕円形の穴を追加します。
		/// @param ellipse 穴の形状
		/// @param pointsPerCircle 楕円を近似する頂点数
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const Ellipse& ellipse, const PointsPerCircle& pointsPerCircle);

		/// @brief 多角形に楕円形の穴を追加します。
		/// @param ellipse 穴の形状
		/// @param curveQuality 楕円を近似する品質係数
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const Ellipse& ellipse, const CurveQuality& curveQuality = CurveQuality{ 1.0 });

		/// @brief 多角形に角丸長方形の穴を追加します。
		/// @param roundRect 穴の形状
		/// @param pointsPerCircle 角の円弧を近似する頂点数
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const RoundRect& roundRect, const PointsPerCircle& pointsPerCircle);

		/// @brief 多角形に角丸長方形の穴を追加します。
		/// @param roundRect 穴の形状
		/// @param curveQuality 角の円弧を近似する品質係数
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(const RoundRect& roundRect, const CurveQuality& curveQuality = CurveQuality{ 1.0 });

		/// @brief 多角形に穴を追加します。
		/// @param hole 穴を構成する頂点配列
		/// @return 穴の追加に成功したら true, それ以外の場合は false
		bool addHole(Array<Vec2> hole);

		////////////////////////////////////////////////////////////////
		//
		//	addHoles
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形に複数の穴をまとめて追加します。
		/// @param holes 穴を構成する頂点配列の配列。頂点数が 3 未満の配列は無視されます。
		/// @return 穴を追加できた場合は `true`、追加対象がない場合や追加に失敗した場合は `false`
		/// @remark @ref polygon_add_hole_limit "頂点数の上限" を超えるなどして追加に失敗した場合、どの穴も追加されません。
		bool addHoles(Array<Array<Vec2>> holes);

		////////////////////////////////////////////////////////////////
		//
		//	movedBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		Polygon movedBy(double x, double y) const&;

		/// @brief 平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		Polygon movedBy(double x, double y) && noexcept;

		/// @brief 平行移動した多角形を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		Polygon movedBy(Vec2 v) const&;

		/// @brief 平行移動した多角形を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形
		[[nodiscard]]
		Polygon movedBy(Vec2 v) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	moveBy
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を平行移動します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return *this
		Polygon& moveBy(double x, double y) noexcept;

		/// @brief 多角形を平行移動します。
		/// @param v 移動量
		/// @return *this
		Polygon& moveBy(Vec2 v) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形
		Polygon withOffset(double x, double y) const&;

		/// @brief 平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @param y Y 方向の移動量
		/// @return 平行移動した多角形
		Polygon withOffset(double x, double y) && noexcept;

		/// @brief 平行移動した多角形を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形
		Polygon withOffset(Vec2 v) const&;

		/// @brief 平行移動した多角形を返します。
		/// @param v 移動量
		/// @return 平行移動した多角形
		Polygon withOffset(Vec2 v) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	withOffsetX, withOffsetY
		//
		////////////////////////////////////////////////////////////////

		/// @brief X 方向に平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @return X 方向に平行移動した多角形
		Polygon withOffsetX(double x) const&;

		/// @brief X 方向に平行移動した多角形を返します。
		/// @param x X 方向の移動量
		/// @return X 方向に平行移動した多角形
		Polygon withOffsetX(double x) && noexcept;

		/// @brief Y 方向に平行移動した多角形を返します。
		/// @param y Y 方向の移動量
		/// @return Y 方向に平行移動した多角形
		Polygon withOffsetY(double y) const&;

		/// @brief Y 方向に平行移動した多角形を返します。
		/// @param y Y 方向の移動量
		/// @return Y 方向に平行移動した多角形
		Polygon withOffsetY(double y) && noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	rotated
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に回転した多角形を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形
		[[nodiscard]]
		Polygon rotated(double angle) const&;

		/// @brief 原点 (0, 0) を中心に回転した多角形を返します。
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形
		[[nodiscard]]
		Polygon rotated(double angle) &&;

		////////////////////////////////////////////////////////////////
		//
		//	rotatedAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を中心に回転した多角形を返します。
		/// @param pos 回転の中心座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形
		[[nodiscard]]
		Polygon rotatedAt(Vec2 pos, double angle) const&;

		/// @brief 指定した座標を中心に回転した多角形を返します。
		/// @param pos 回転の中心座標
		/// @param angle 回転角度（ラジアン）
		/// @return 回転した多角形
		[[nodiscard]]
		Polygon rotatedAt(Vec2 pos, double angle) &&;

		////////////////////////////////////////////////////////////////
		//
		//	rotate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に多角形を回転します。
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		Polygon& rotate(double angle);

		////////////////////////////////////////////////////////////////
		//
		//	rotateAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した座標を中心に多角形を回転します。
		/// @param pos 回転の中心座標
		/// @param angle 回転角度（ラジアン）
		/// @return *this
		Polygon& rotateAt(Vec2 pos, double angle);

		////////////////////////////////////////////////////////////////
		//
		//	transformed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 回転と平行移動を適用した多角形を返します。
		/// @param s 回転角度の sin
		/// @param c 回転角度の cos
		/// @param pos 平行移動量
		/// @return 変換後の多角形
		[[nodiscard]]
		Polygon transformed(double s, double c, const Vec2& pos) const&;

		/// @brief 回転と平行移動を適用した多角形を返します。
		/// @param s 回転角度の sin
		/// @param c 回転角度の cos
		/// @param pos 平行移動量
		/// @return 変換後の多角形
		[[nodiscard]]
		Polygon transformed(double s, double c, const Vec2& pos) &&;

		////////////////////////////////////////////////////////////////
		//
		//	transform
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形に回転と平行移動を適用します。
		/// @param s 回転角度の sin
		/// @param c 回転角度の cos
		/// @param pos 平行移動量
		/// @return *this
		Polygon& transform(double s, double c, const Vec2& pos);

		////////////////////////////////////////////////////////////////
		//
		//	scaledFromOrigin
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFromOrigin(double s) const&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFromOrigin(double s) &&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFromOrigin(double sx, double sy) const&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFromOrigin(double sx, double sy) &&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFromOrigin(Vec2 s) const&;

		/// @brief 原点 (0, 0) を中心に拡大・縮小した多角形を返します。
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFromOrigin(Vec2 s) &&;

		////////////////////////////////////////////////////////////////
		//
		//	scaleFromOrigin
		//
		////////////////////////////////////////////////////////////////

		/// @brief 原点 (0, 0) を中心に拡大・縮小します。
		/// @param s 拡大率
		/// @return *this
		Polygon& scaleFromOrigin(double s);

		/// @brief 原点 (0, 0) を中心に拡大・縮小します。
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return *this
		Polygon& scaleFromOrigin(double sx, double sy);

		/// @brief 原点 (0, 0) を中心に拡大・縮小します。
		/// @param s 拡大率
		/// @return *this
		Polygon& scaleFromOrigin(Vec2 s);

		////////////////////////////////////////////////////////////////
		//
		//	scaledFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFrom(Vec2 pos, double s) const&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFrom(Vec2 pos, double s) &&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFrom(Vec2 pos, double sx, double sy) const&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFrom(Vec2 pos, double sx, double sy) &&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFrom(Vec2 pos, Vec2 s) const&;

		/// @brief 指定した位置を中心に拡大・縮小した多角形を返します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return 拡大・縮小した多角形
		[[nodiscard]]
		Polygon scaledFrom(Vec2 pos, Vec2 s) &&;

		////////////////////////////////////////////////////////////////
		//
		//	scaleFrom
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した位置を中心に拡大・縮小します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return *this
		Polygon& scaleFrom(Vec2 pos, double s);

		/// @brief 指定した位置を中心に拡大・縮小します。
		/// @param pos 拡大・縮小の中心位置
		/// @param sx X 方向の拡大率
		/// @param sy Y 方向の拡大率
		/// @return *this
		Polygon& scaleFrom(Vec2 pos, double sx, double sy);

		/// @brief 指定した位置を中心に拡大・縮小します。
		/// @param pos 拡大・縮小の中心位置
		/// @param s 拡大率
		/// @return *this
		Polygon& scaleFrom(Vec2 pos, Vec2 s);

		////////////////////////////////////////////////////////////////
		//
		//	area
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の面積を返します。
		/// @remark outer() と inners() の頂点座標に基づき、穴の面積を除いて計算します。
		/// @return 多角形の面積。空の場合は 0
		[[nodiscard]]
		double area() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	perimeter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の、穴を含めた輪郭の長さを返します。
		/// @return 多角形の、穴を含めた輪郭の長さ
		[[nodiscard]]
		double perimeter() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	centroid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の重心の座標を返します。
		/// @remark outer() と inners() の頂点座標に基づき、穴を除いた領域の重心を計算します。
		/// @return 多角形の重心の座標、面積を持たない場合は none
		[[nodiscard]]
		Optional<Vec2> centroid() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	computeConvexHull
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の凸包を計算して返します。
		/// @return 多角形の凸包。空の多角形、または外周の頂点がすべて一直線上にある場合は空の Polygon
		/// @remark 重複点と、凸包の直線辺の途中にある点は頂点列に含まれません。
		[[nodiscard]]
		Polygon computeConvexHull() const;

		////////////////////////////////////////////////////////////////
		//
		//	computeMiterBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を太らせた、新しい多角形を返します。
		/// @param distance 太らせる距離。有限の値。負の場合は細らせます。
		/// @return 新しい多角形。入力が空、領域が消滅、複数の成分に分離、または結果を構築できない場合は空の Polygon。距離が 0 の場合は元の多角形。
		/// @pre 空でない場合は、有効な多角形であること。
		/// @see computeMiterBufferMultiPolygon()
		[[nodiscard]]
		Polygon computeMiterBufferPolygon(double distance) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeRoundBufferPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を丸く太らせた、新しい多角形を返します。分割数は半径に応じて自動的に決定されます。
		/// @param distance 太らせる距離。有限の値。負の場合は細らせます。
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return 新しい多角形。入力が空、領域が消滅、複数の成分に分離、または結果を構築できない場合は空の Polygon。距離が 0 の場合は元の多角形。
		/// @pre 空でない場合は、有効な多角形であること。
		/// @see computeRoundBufferMultiPolygon()
		[[nodiscard]]
		Polygon computeRoundBufferPolygon(double distance, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeMiterBufferMultiPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を太らせ、分離した成分も含むすべての多角形を返します。
		/// @param distance 太らせる距離。有限の値。負の場合は細らせます。
		/// @return バッファの全成分。入力が空、領域が消滅、またはいずれかの成分を構築できない場合は空の MultiPolygon。空でない入力で距離が 0 の場合は元の多角形を 1 個含む MultiPolygon。
		/// @pre 空でない場合は、有効な多角形であること。
		/// @remark 成分の順序は保証しません。拡大・縮小によって穴が消滅する場合があります。
		/// @see computeMiterBufferPolygon()
		[[nodiscard]]
		MultiPolygon computeMiterBufferMultiPolygon(double distance) const;

		////////////////////////////////////////////////////////////////
		//
		//	computeRoundBufferMultiPolygon
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を丸く太らせ、分離した成分も含むすべての多角形を返します。
		/// @param distance 太らせる距離。有限の値。負の場合は細らせます。
		/// @param curveQuality 品質係数。大きいほど分割数が増えます。
		/// @return バッファの全成分。入力が空、領域が消滅、またはいずれかの成分を構築できない場合は空の MultiPolygon。空でない入力で距離が 0 の場合は元の多角形を 1 個含む MultiPolygon。
		/// @pre 空でない場合は、有効な多角形であること。
		/// @remark 成分の順序は保証しません。拡大・縮小によって穴が消滅する場合があります。
		/// @see computeRoundBufferPolygon()
		[[nodiscard]]
		MultiPolygon computeRoundBufferMultiPolygon(double distance, const CurveQuality& curveQuality = CurveQuality{ 1.0 }) const;

		////////////////////////////////////////////////////////////////
		//
		//	simplified
		//
		////////////////////////////////////////////////////////////////

		/// @brief 外周と穴の頂点を間引き、多角形を単純化します。
		/// @param maxDistance 頂点を省略するときに許容する線分からの距離。有限の値。0 以下の場合は元の多角形を返します。
		/// @return 単純化した多角形。頂点を削減できない場合や、結果を構築できない場合は元の多角形。空の多角形は空のまま返します。
		/// @pre 空でない場合は、有効な多角形であること。
		/// @remark 穴の数と順序、各輪郭の始点を保持します。輪郭が縮退したり、自己交差や他の輪郭との不正な交差を生じたりする簡略化は採用しません。
		/// @remark 外周は時計回り、穴は反時計回りを維持します。輪郭同士の位置関係によっては、指定した距離で簡略化できる頂点も保持します。
		[[nodiscard]]
		Polygon simplified(double maxDistance = 2.0) const;

		////////////////////////////////////////////////////////////////
		//
		//	outline
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の外周を LineString で返します。
		/// @param closeRing 始点と終点を一致させる場合は `CloseRing::Yes`, それ以外の場合は `CloseRing::No`
		/// @return 多角形の外周
		[[nodiscard]]
		LineString outline(CloseRing closeRing = CloseRing::No) const;

		/// @brief 多角形の外周の一部を LineString で返します。
		/// @param distanceFromOrigin 取得の開始位置（Polygon 外周の最初の頂点からの距離）
		/// @param length 取得する LineString の長さ
		/// @return 取得した多角形の外周の一部。空の多角形の場合は空の LineString
		[[nodiscard]]
		LineString outline(double distanceFromOrigin, double length) const;

		////////////////////////////////////////////////////////////////
		//
		//	append
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形に新しい領域を追加します。新しい領域は既存の多角形と接続していなければなりません。
		/// @param other 新しい領域
		/// @return 新しい領域の追加に成功した場合 true, それ以外の場合は false
		bool append(const RectF& other);

		/// @brief 多角形に新しい領域を追加します。新しい領域は既存の多角形と接続していなければなりません。
		/// @param other 新しい領域
		/// @return 新しい領域の追加に成功した場合 true, それ以外の場合は false
		bool append(const Polygon& other);

		////////////////////////////////////////////////////////////////
		//
		//	intersects
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差しているかを返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 別の図形と交差している場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
		[[nodiscard]]
		constexpr bool intersects(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	overlaps
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形と交差する領域が面積を持つかを返します。
		/// @tparam Shape2DType `Geometry2D::Overlaps(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形と交差する領域が面積を持つ場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsOverlaps<Polygon, Shape2DType>
		[[nodiscard]]
		constexpr bool overlaps(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	contains
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形を完全に含んでいるかを返します。
		/// @tparam Shape2DType `Geometry2D::Contains(*this, other)` が呼び出せる型
		/// @param other 別の図形
		/// @return 別の図形を完全に含んでいる場合 true, それ以外の場合は false
		/// @see @ref geometry2d_queries
		template <class Shape2DType>
			requires detail::SupportsContains<Polygon, Shape2DType>
		[[nodiscard]]
		constexpr bool contains(const Shape2DType& other) const;

		////////////////////////////////////////////////////////////////
		//
		//	intersectsAt
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の図形との孤立した交点を返します。
		/// @tparam Shape2DType 別の図形の型
		/// @param other 別の図形
		/// @return 交点の配列、または none。空配列を含む返り値の意味は @ref geometry2d_intersection_points を参照。
		template <class Shape2DType>
		[[nodiscard]]
		Optional<Array<Vec2>> intersectsAt(const Shape2DType& other) const;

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

		/// @brief 多角形を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& paint(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形を移動させた位置で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& paint(ImagePaintTarget dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwrite
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& overwrite(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形を移動させた位置で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& overwrite(MutableImageView dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	paintFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& paintFrame(ImagePaintTarget dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形の枠を Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& paintFrame(ImagePaintTarget dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形の枠を移動させた位置で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		void paintFrame(ImagePaintTarget dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形の枠を移動させた位置で Image に描き込みます。
		/// @param dst @ref image_paint_alpha "描き込み先"。既定はアルファ乗算済み、未乗算なら `{ image, IsAlphaPremultiplied::No }`
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ
		/// @param color アルファ未乗算の色
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		void paintFrame(ImagePaintTarget dst, const Vec2& offset, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	overwriteFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& overwriteFrame(MutableImageView dst, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形の枠を Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		/// @return *this
		const Polygon& overwriteFrame(MutableImageView dst, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形の枠を移動させた位置で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		void overwriteFrame(MutableImageView dst, const Vec2& offset, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		/// @brief 多角形の枠を移動させた位置で Image に上書きします。
		/// @param dst 上書き先の画像またはビュー
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ
		/// @param color @ref image_overwrite_alpha "格納する RGBA 値"
		/// @param enableAntialiasing アンチエイリアスを有効にするか
		void overwriteFrame(MutableImageView dst, const Vec2& offset, double thickness, const Color& color, EnableAntialiasing enableAntialiasing = EnableAntialiasing::Yes) const;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を描画します。
		/// @param color 色
		/// @return *this
		/// @remark 移動には `draw(offset, color)`、回転と移動には `drawTransformed(angle, pos, color)` を使うと、
		/// 描画のたびに変換後の Polygon を作らずに済みます。
		const Polygon& draw(const ColorF& color = Palette::White) const;

		/// @brief 移動させた位置に多角形を描画します。
		/// @param offset 座標のオフセット
		/// @param color 色
		void draw(const Vec2& offset, const ColorF& color = Palette::White) const;

		/// @brief 多角形を描画します。
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Polygon& draw(const Brush2D& brush) const;

		/// @brief 移動させた位置に多角形を描画します。
		/// @param offset 座標のオフセット
		/// @param brush 模様またはグラデーション
		void draw(const Vec2& offset, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawTransformed
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を回転 + 移動して描画します。
		/// @param angle 回転角度（ラジアン）
		/// @param pos 位置
		/// @param color 色
		void drawTransformed(double angle, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 多角形を回転 + 移動して描画します。
		/// @param s 回転角度のサイン
		/// @param c 回転角度のコサイン
		/// @param pos 位置
		/// @param color 色
		void drawTransformed(double s, double c, const Vec2& pos, const ColorF& color = Palette::White) const;

		/// @brief 多角形を回転 + 移動して描画します。
		/// @param angle 回転角度（ラジアン）
		/// @param pos 位置
		/// @param brush 模様またはグラデーション
		void drawTransformed(double angle, const Vec2& pos, const Brush2D& brush) const;

		/// @brief 多角形を回転 + 移動して描画します。
		/// @param s 回転角度のサイン
		/// @param c 回転角度のコサイン
		/// @param pos 位置
		/// @param brush 模様またはグラデーション
		void drawTransformed(double s, double c, const Vec2& pos, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawFrame
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形の枠を描画します。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const Polygon& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 移動させた位置に多角形の枠を描画します。
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ（ピクセル）
		/// @param color 色
		void drawFrame(const Vec2& offset, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 多角形の枠を描画します。
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Polygon& drawFrame(double thickness, const Brush2D& brush) const;

		/// @brief 移動させた位置に多角形の枠を描画します。
		/// @param offset 座標のオフセット
		/// @param thickness 枠の太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		void drawFrame(const Vec2& offset, double thickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawWireframe
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形をワイヤフレーム表示で描画します。
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param color 色
		/// @return *this
		const Polygon& drawWireframe(double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 移動させた位置に多角形をワイヤフレーム表示で描画します。
		/// @param offset 座標のオフセット
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param color 色
		void drawWireframe(const Vec2& offset, double thickness = 1.0, const ColorF& color = Palette::White) const;

		/// @brief 多角形をワイヤフレーム表示で描画します。
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		/// @return *this
		const Polygon& drawWireframe(double thickness, const Brush2D& brush) const;

		/// @brief 移動させた位置に多角形をワイヤフレーム表示で描画します。
		/// @param offset 座標のオフセット
		/// @param thickness ワイヤフレームの太さ（ピクセル）
		/// @param brush 模様またはグラデーション
		void drawWireframe(const Vec2& offset, double thickness, const Brush2D& brush) const;

		////////////////////////////////////////////////////////////////
		//
		//	toMesh2D
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形をもとに新しい Mesh2D を作成します。
		/// @return 新しい Mesh2D
		/// @remark 各頂点の色は白に、UV 座標は `(0, 0)` に設定されます。
		/// @remark 頂点数が `Mesh2D::MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		Mesh2D toMesh2D() const;

		/// @brief 多角形をもとに、指定した長方形を UV 空間に対応させた新しい Mesh2D を作成します。
		/// @param mappingRect UV 座標 `(0, 0)` から `(1, 1)` に対応させる座標空間上の長方形
		/// @return 新しい Mesh2D
		/// @remark `mappingRect` の左上が UV 座標 `(0, 0)`、右下が UV 座標 `(1, 1)` に対応します。
		/// @remark `mappingRect` の外側にある頂点の UV 座標は `[0, 1]` の範囲外になることがあります。
		/// @remark 頂点数が `Mesh2D::MaxVertexCount` を超える場合、または `mappingRect` の幅または高さが 0 の場合は空の Mesh2D を返します。
		[[nodiscard]]
		Mesh2D toMesh2D(const RectF& mappingRect) const;

		/// @brief 多角形をもとに、指定した変換によって UV 座標を生成した新しい Mesh2D を作成します。
		/// @param uvTransform 頂点座標から UV 座標を計算する変換行列
		/// @return 新しい Mesh2D
		/// @remark 頂点数が `Mesh2D::MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		Mesh2D toMesh2D(const Mat3x2& uvTransform) const;

		////////////////////////////////////////////////////////////////
		//
		//	_detail
		//
		////////////////////////////////////////////////////////////////

		/// @brief 内部実装へのポインタを返します。
		/// @return 内部実装へのポインタ
		[[nodiscard]]
		const PolygonDetail* _detail() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	Parse
		//
		////////////////////////////////////////////////////////////////

		/// @brief 文字列から多角形をパースします。
		/// @param s パースする文字列
		/// @return パースに成功した場合は多角形、失敗した場合は none
		[[nodiscard]]
		static Optional<Polygon> Parse(std::string_view s);

		/// @brief 文字列から多角形をパースします。
		/// @param s パースする文字列
		/// @return パースに成功した場合は多角形、失敗した場合は none
		[[nodiscard]]
		static Optional<Polygon> Parse(StringView s);

		////////////////////////////////////////////////////////////////
		//
		//	Validate
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点配列が多角形として有効かを検証します。
		/// @param outer 外周の頂点配列（時計回り）
		/// @param holes 多角形の穴の頂点配列（反時計回り）
		/// @return 有効なら `PolygonFailureType::Ok`。無効なら、輪郭の向きの誤りや自己交差など、問題の種類を 1 つ返します。
		/// @remark 輪郭の幾何的な妥当性を検証します。構築時の頂点数の上限は検査しません。
		[[nodiscard]]
		static PolygonFailureType Validate(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes = {});

		////////////////////////////////////////////////////////////////
		//
		//	Correct
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点配列を修正して多角形を生成します。
		/// @param outer 外周の頂点配列
		/// @param holes 多角形の穴
		/// @return 頂点配列から生成した多角形の配列
		/// @remark 向きの修正に加え、自己交差の解消などで輪郭や頂点数が変わる場合があります。修復できなければ空配列です。入力の頂点添字との対応は保証しません。
		[[nodiscard]]
		static Array<Polygon> Correct(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes = {});

		////////////////////////////////////////////////////////////////
		//
		//	CorrectOne
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点配列を修正して多角形を生成し、最も面積の大きい多角形を返します。
		/// @param outer 外周の頂点配列
		/// @param holes 多角形の穴
		/// @return 頂点配列から生成した多角形のうち、最も面積の大きい多角形。修復できなければ空の Polygon
		/// @remark Correct() の結果を area() で比較したときの最大の多角形を返します。同面積の場合は、先に現れる多角形を返します。
		[[nodiscard]]
		static Polygon CorrectOne(std::span<const Vec2> outer, const Array<Array<Vec2>>& holes = {});

		////////////////////////////////////////////////////////////////
		//
		//	operator <<
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を出力します。
		/// @tparam CharType 出力ストリームの文字型
		/// @param output 出力ストリーム
		/// @param value 多角形
		/// @return 出力ストリーム
		template <class CharType>
		friend std::basic_ostream<CharType>& operator <<(std::basic_ostream<CharType>& output, const Polygon& value)
		{
			return output << Format(value);
		}

		////////////////////////////////////////////////////////////////
		//
		//	swap
		//
		////////////////////////////////////////////////////////////////

		/// @brief 2 つの多角形を入れ替えます。
		/// @param lhs 一方の多角形
		/// @param rhs もう一方の多角形
		friend void swap(Polygon& lhs, Polygon& rhs) noexcept
		{
			lhs.swap(rhs);
		}

		////////////////////////////////////////////////////////////////
		//
		//	Formatter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を文字列に変換します。
		/// @param formatData 文字列バッファ
		/// @param value 多角形
		/// @remark この関数は Format 用の関数です。通常、ユーザーが直接呼び出す必要はありません。
		friend void Formatter(FormatData& formatData, const Polygon& value);

	private:

		bool addHoleCCW(Array<Vec2> hole);

		[[noreturn]]
		static void ThrowTriangleAtIndexOutOfRange();

		std::unique_ptr<PolygonDetail> pImpl;
	};
}

////////////////////////////////////////////////////////////////
//
//	fmt
//
////////////////////////////////////////////////////////////////

template <>
struct fmt::formatter<s3d::Polygon, s3d::char32>
{
	std::u32string tag;

	s3d::ParseContext::iterator parse(s3d::ParseContext& ctx);

	s3d::BufferContext::iterator format(const s3d::Polygon& value, s3d::BufferContext& ctx) const;
};

# include "detail/Polygon.ipp"
