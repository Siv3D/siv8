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
# include "Brush2D.hpp"
# include "PredefinedYesNo.hpp"
# include "Vertex2D.hpp"
# include "TriangleIndex.hpp"

namespace s3d
{
	struct ColorF;
	class Polygon;
	class Shape2D;
	class Texture;
	struct Mat3x2;
	struct RectF;
	struct Quad;
	struct Circle;
	struct Line;

	/// @brief 帯の隣り合う断面 A→B, C→D を結ぶ四角形の分割方法
	/// @remark Adaptive と WeightedFan は両対角線で三角形の向きが食い違う交差区間だけを退化させ、区間番号を保ちます。
	/// 離れた区間同士の重なりは補正しません。
	enum class BandSplit : uint8
	{
		/// @brief Grid と同じ対角線 AD に固定します。判定を省くため、凹みや交差で重複して塗ることがあります。
		Fixed,

		/// @brief AD で分けた三角形の向きが異なる場合は BC に切り替えます。切り替わる瞬間に模様や色が跳ねることがあります。
		Adaptive,

		/// @brief 凹みに応じて動く頂点を各区間に 1 つ追加し、4 三角形で結びます。変形時に対角線の切り替えによる模様の跳ねを抑えます。
		WeightedFan,
	};

	/// @brief Mesh2D の帯の生成設定
	struct BandOptions
	{
		/// @brief 最後の断面と最初の断面を結ぶか
		CloseRing closeRing = CloseRing::No;

		/// @brief 各区間の分割方法
		BandSplit split = BandSplit::Adaptive;
	};

	/// @brief 2D 描画用のメッシュ
	/// @remark 頂点配列と三角形インデックス配列を保持し、低いオーバーヘッドで 2D 描画を行います。
	/// @remark 頂点やインデックスは `vertices`, `indices` を通して直接編集できます。
	struct Mesh2D
	{
		/// @brief 頂点配列
		Array<Vertex2D> vertices;

		/// @brief 三角形インデックス配列
		Array<TriangleIndex> indices;

		/// @brief 使用可能な最大の頂点インデックス
		/// @remark 16-bit index の最大値 0xFFFF は、一部のグラフィックス API で
		/// primitive restart / strip cut の特殊値として予約されているため使用しません。
		static constexpr size_t MaxVertexIndex = 65534;

		/// @brief Mesh2D が保持できる最大の頂点数
		static constexpr size_t MaxVertexCount = (MaxVertexIndex + 1);

		////////////////////////////////////////////////////////////////
		//
		//	(constructor)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D() = default;

		/// @brief 指定した数の頂点と三角形を持つ Mesh2D を作成します。
		/// @param vertexCount 頂点の個数
		/// @param triangleCount 三角形の個数
		/// @remark `vertexCount` が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(size_t vertexCount, size_t triangleCount);

		/// @brief 頂点配列と三角形インデックス配列から Mesh2D を作成します。
		/// @param _vertices 頂点配列
		/// @param _indices 三角形インデックス配列
		/// @remark `_vertices` の要素数が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(Array<Vertex2D> _vertices, Array<TriangleIndex> _indices);

		/// @brief 頂点と三角形インデックスの範囲から Mesh2D を作成します。
		/// @param _vertices コピーする頂点の範囲
		/// @param _indices コピーする三角形インデックスの範囲
		/// @remark `_vertices` の要素数が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(std::span<const Vertex2D> _vertices, std::span<const TriangleIndex> _indices);

		/// @brief Polygon から Mesh2D を作成します。
		/// @param polygon Mesh2D に変換する Polygon
		/// @remark 各頂点の色は白に、UV 座標は `(0, 0)` に設定されます。
		/// @remark `polygon` の頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		explicit Mesh2D(const Polygon& polygon);

		/// @brief Polygon から、指定した長方形を UV 空間に対応させた Mesh2D を作成します。
		/// @param polygon Mesh2D に変換する Polygon
		/// @param mappingRect UV 座標 `(0, 0)` から `(1, 1)` に対応させる座標空間上の長方形
		/// @remark `mappingRect` の左上が UV 座標 `(0, 0)`、右下が UV 座標 `(1, 1)` に対応します。
		/// @remark `mappingRect` の外側にある頂点の UV 座標は `[0, 1]` の範囲外になることがあります。
		/// @remark `polygon` の頂点数が `MaxVertexCount` を超える場合、または `mappingRect` の幅または高さが 0 の場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(const Polygon& polygon, const RectF& mappingRect);

		/// @brief Polygon から、指定した変換によって UV 座標を生成した Mesh2D を作成します。
		/// @param polygon Mesh2D に変換する Polygon
		/// @param uvTransform 頂点座標から UV 座標を計算する変換行列
		/// @remark 各頂点の UV 座標は、その頂点座標に `uvTransform` を適用して計算されます。
		/// @remark `polygon` の頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(const Polygon& polygon, const Mat3x2& uvTransform);

		/// @brief Shape2D から Mesh2D を作成します。
		/// @param shape2D Mesh2D に変換する Shape2D
		/// @remark 各頂点の色は白に、UV 座標は `(0, 0)` に設定されます。
		/// @remark `shape2D` の頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		explicit Mesh2D(const Shape2D& shape2D);

		/// @brief Shape2D から、指定した長方形を UV 空間に対応させた Mesh2D を作成します。
		/// @param shape2D Mesh2D に変換する Shape2D
		/// @param mappingRect UV 座標 `(0, 0)` から `(1, 1)` に対応させる座標空間上の長方形
		/// @remark `mappingRect` の左上が UV 座標 `(0, 0)`、右下が UV 座標 `(1, 1)` に対応します。
		/// @remark `mappingRect` の外側にある頂点の UV 座標は `[0, 1]` の範囲外になることがあります。
		/// @remark `shape2D` の頂点数が `MaxVertexCount` を超える場合、または `mappingRect` の幅または高さが 0 の場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(const Shape2D& shape2D, const RectF& mappingRect);

		/// @brief Shape2D から、指定した変換によって UV 座標を生成した Mesh2D を作成します。
		/// @param shape2D Mesh2D に変換する Shape2D
		/// @param uvTransform 頂点座標から UV 座標を計算する変換行列
		/// @remark 各頂点の UV 座標は、その頂点座標に `uvTransform` を適用して計算されます。
		/// @remark `shape2D` の頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を作成します。
		[[nodiscard]]
		Mesh2D(const Shape2D& shape2D, const Mat3x2& uvTransform);

		////////////////////////////////////////////////////////////////
		//
		//	isEmpty
		//
		////////////////////////////////////////////////////////////////

		/// @brief 描画可能な三角形を持たないかを返します。
		/// @return 頂点または三角形が空の場合 true, それ以外の場合は false
		[[nodiscard]]
		bool isEmpty() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	validate
		//
		////////////////////////////////////////////////////////////////

		/// @brief Mesh2D の頂点数とインデックスの範囲を検証します。
		/// @return 頂点数が `MaxVertexCount` 以下で、すべてのインデックスが頂点配列の範囲内にある場合 true, それ以外の場合は false
		/// @remark 三角形の面積、頂点の並び順、頂点座標や UV 座標の値など、幾何学的な妥当性は検証しません。
		/// @remark 計算量は三角形の個数を n として O(n) です。
		[[nodiscard]]
		bool validate() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	vertexCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief 頂点の個数を返します。
		/// @return 頂点の個数
		[[nodiscard]]
		size_t vertexCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	triangleCount
		//
		////////////////////////////////////////////////////////////////

		/// @brief 三角形の個数を返します。
		/// @return 三角形の個数
		[[nodiscard]]
		size_t triangleCount() const noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	append
		//
		////////////////////////////////////////////////////////////////

		/// @brief 別の Mesh2D の頂点と三角形を末尾に追加します。
		/// @param mesh 追加する Mesh2D
		/// @return 追加に成功した場合 true, 追加できない場合は false
		/// @remark 追加される三角形のインデックスは、追加先の既存の頂点数に合わせて自動的に調整されます。
		/// @remark `mesh` が不正な Mesh2D である場合、または追加後の頂点数が `MaxVertexCount` を超える場合は追加に失敗します。
		/// @remark この関数が false を返した場合、この Mesh2D の内容は変更されません。
		[[nodiscard]]
		bool append(const Mesh2D& mesh);

		////////////////////////////////////////////////////////////////
		//
		//	setColor
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての頂点の色を設定します。
		/// @param color 設定する色
		/// @return *this
		Mesh2D& setColor(const ColorF& color) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	transformUV
		//
		////////////////////////////////////////////////////////////////

		/// @brief すべての頂点の UV 座標を変換します。
		/// @param transform UV 座標に適用する変換行列
		/// @return *this
		/// @remark 各頂点の現在の UV 座標に `transform` が適用されます。
		Mesh2D& transformUV(const Mat3x2& transform) noexcept;

		////////////////////////////////////////////////////////////////
		//
		//	draw
		//
		////////////////////////////////////////////////////////////////

		/// @brief Mesh2D を描画します。
		/// @remark 各頂点の色が描画色として使用されます。
		void draw() const;

		/// @brief 移動させた位置に Mesh2D を描画します。
		/// @param offset 座標のオフセット
		void draw(const Vec2& offset) const;

		/// @brief テクスチャを使用して Mesh2D を描画します。
		/// @param texture 描画に使用するテクスチャ
		/// @remark 各頂点の UV 座標がテクスチャ座標として使用されます。
		/// @remark 各頂点の色がテクスチャの色に乗算されます。
		void draw(const Texture& texture) const;

		/// @brief 移動させた位置にテクスチャを使用して Mesh2D を描画します。
		/// @param offset 座標のオフセット
		/// @param texture 描画に使用するテクスチャ
		void draw(const Vec2& offset, const Texture& texture) const;

		/// @brief 描画座標を基準にブラシで Mesh2D を塗ります。
		/// @param brush 塗りに使う模様またはグラデーション
		/// @remark 頂点の位置を変えても模様は描画座標に留まります。変形に追従させるには map を指定します。
		/// ブラシで塗るときは頂点色を使いません。全体に色や不透明度を掛けるには ScopedColorMul2D を使います。
		void draw(const Brush2D& brush) const;

		/// @brief 移動後の描画座標を基準にブラシで Mesh2D を塗ります。
		/// @param offset 座標のオフセット
		/// @param brush 塗りに使う模様またはグラデーション
		void draw(const Vec2& offset, const Brush2D& brush) const;

		/// @brief テクスチャと同じ UV を使い、変形に追従する模様やグラデーションで Mesh2D を塗ります。
		/// @param brush 塗りに使う模様またはグラデーション
		/// @param map UV の (0, 0) から (1, 1) に対応するブラシの座標範囲
		/// @remark ブラシの座標は `map.pos + UV * map.size` です。範囲外の UV もそのまま使います。
		/// 幅や高さを負にするとその軸を反転し、0 にするとその軸の座標を固定します。
		/// @remark 同じメッシュを重ねて描くと、その都度頂点とインデックスを転送します。
		/// 図柄が固定なら Layer2D にまとめて draw(layer.getTexture()) で描くと、転送と重ね描きを減らせます。
		/// 拡大時の細かさはレイヤーの解像度に依存します。
		/// @code
		/// Mesh2D paper = Mesh2D::Grid(SizeF{ 320, 160 }, Size{ 12, 4 });
		/// for (auto& v : paper.vertices)
		/// {
		/// 	v.pos.y += (40 * v.tex.x * v.tex.x);
		/// }
		/// paper.draw(Pattern::Grid{}, RectF{ 0, 0, 320, 160 });
		/// @endcode
		void draw(const Brush2D& brush, const RectF& map) const;

		/// @brief UV に対応するブラシの座標を保ったまま、Mesh2D を移動して塗ります。
		/// @param offset 座標のオフセット
		/// @param brush 塗りに使う模様またはグラデーション
		/// @param map UV の (0, 0) から (1, 1) に対応するブラシの座標範囲
		void draw(const Vec2& offset, const Brush2D& brush, const RectF& map) const;

		////////////////////////////////////////////////////////////////
		//
		//	drawSubset
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した範囲の三角形を描画します。
		/// @param startTriangle 描画を開始する三角形のインデックス
		/// @param triangleCount 描画する三角形の個数
		/// @remark `startTriangle + triangleCount` が三角形配列の末尾を超える場合、存在する範囲のみ描画されます。
		/// @remark `startTriangle` が三角形配列の範囲外の場合は何も描画されません。
		/// @remark どの `drawSubset()` でも、参照する頂点が配列内で離れていると、少数の三角形を描く場合でも全頂点を転送することがあります。
		/// @remark 同じ部分を繰り返し描くときは、必要な頂点だけを別の `Mesh2D` にまとめておくと、追加のメモリと引き換えに転送量を減らせます。
		void drawSubset(size_t startTriangle, size_t triangleCount) const;

		/// @brief 移動させた位置に、指定した範囲の三角形を描画します。
		/// @param startTriangle 描画を開始する三角形のインデックス
		/// @param triangleCount 描画する三角形の個数
		/// @param offset 座標のオフセット
		/// @remark `startTriangle + triangleCount` が三角形配列の末尾を超える場合、存在する範囲のみ描画されます。
		/// @remark `startTriangle` が三角形配列の範囲外の場合は何も描画されません。
		void drawSubset(size_t startTriangle, size_t triangleCount, const Vec2& offset) const;

		/// @brief テクスチャを使用して、指定した範囲の三角形を描画します。
		/// @param startTriangle 描画を開始する三角形のインデックス
		/// @param triangleCount 描画する三角形の個数
		/// @param texture 描画に使用するテクスチャ
		/// @remark `startTriangle + triangleCount` が三角形配列の末尾を超える場合、存在する範囲のみ描画されます。
		/// @remark `startTriangle` が三角形配列の範囲外の場合は何も描画されません。
		/// @remark 各頂点の UV 座標がテクスチャ座標として使用されます。
		/// @remark 各頂点の色がテクスチャの色に乗算されます。
		void drawSubset(size_t startTriangle, size_t triangleCount, const Texture& texture) const;

		/// @brief 移動させた位置に、テクスチャを使用して指定した範囲の三角形を描画します。
		/// @param startTriangle 描画を開始する三角形のインデックス
		/// @param triangleCount 描画する三角形の個数
		/// @param offset 座標のオフセット
		/// @param texture 描画に使用するテクスチャ
		/// @remark `startTriangle + triangleCount` が三角形配列の末尾を超える場合、存在する範囲のみ描画されます。
		/// @remark `startTriangle` が三角形配列の範囲外の場合は何も描画されません。
		/// @remark 各頂点の UV 座標がテクスチャ座標として使用されます。
		/// @remark 各頂点の色がテクスチャの色に乗算されます。
		void drawSubset(size_t startTriangle, size_t triangleCount, const Vec2& offset, const Texture& texture) const;

		////////////////////////////////////////////////////////////////
		//
		//	Band
		//
		////////////////////////////////////////////////////////////////

		/// @anchor mesh2d_band
		/// @brief 対応する 2 点を結ぶ断面を順に並べて帯を作成します。
		/// @param sections 断面の列。閉じる場合も先頭の断面を末尾に重ねません。
		/// @param options 閉路と分割方法の設定
		/// @return 作成した帯。断面が 2 本未満（閉路では 3 本未満）、または頂点数が MaxVertexCount を超える場合は空の Mesh2D
		/// @remark 閉路では末尾に先頭の座標を複製します。複製を含む行数を R とすると、行 i の始点と終点は
		/// vertices[2*i] と vertices[2*i+1] です。幅 0 でも両方を残し、U は順に 0, 1、V は i / (R - 1) です。
		/// @remark 三角形は区間順に 2 個ずつ並びます。WeightedFan では 4 個ずつになり、区間 i の中央頂点は
		/// vertices[2*R+i]、UV は四隅の平均です。すべての頂点色は白です。
		/// @remark 繰り返し生成するときは setBand() で配列を再利用できます。
		/// @code
		/// const Mesh2D shore = Mesh2D::Band(sections, { .closeRing = CloseRing::Yes });
		/// @endcode
		[[nodiscard]]
		static Mesh2D Band(std::span<const Line> sections, const BandOptions& options = {});

		/// @brief 2 本の縁の同じ添字の点を断面の始点と終点にして帯を作成します。
		/// @param first 断面の始点の列
		/// @param second 断面の終点の列
		/// @param options 閉路と分割方法の設定
		/// @return 点数が異なる場合は空の Mesh2D。それ以外は断面列から作成する場合と同じです。
		/// @see @ref mesh2d_band
		[[nodiscard]]
		static Mesh2D Band(std::span<const Vec2> first, std::span<const Vec2> second, const BandOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	setBand
		//
		////////////////////////////////////////////////////////////////

		/// @anchor mesh2d_set_band
		/// @brief 配列を再利用して Band() と同じ帯に置き換えます。Band() が空を返す入力では両配列を空にします。
		/// @param sections 断面の列
		/// @param options 閉路と分割方法の設定
		/// @return *this
		/// @remark 毎回、色・UV・インデックスも作り直します。凸性を保ち、位置だけを変える場合は、
		/// 横 1 分割の Grid() を一度作り、頂点座標と閉じ目を自分で更新すると再生成を省けます。
		/// @code
		/// ribbon.setBand(sections, { .split = BandSplit::WeightedFan }).draw(texture);
		/// @endcode
		/// @see @ref mesh2d_band
		Mesh2D& setBand(std::span<const Line> sections, const BandOptions& options = {});

		/// @brief 2 本の縁から帯を作成し、断面列を渡す setBand() と同様に置き換えます。
		/// @param first 断面の始点の列
		/// @param second 断面の終点の列。始点と点数が異なる場合は両配列を空にします。
		/// @param options 閉路と分割方法の設定
		/// @return *this
		/// @see @ref mesh2d_set_band
		Mesh2D& setBand(std::span<const Vec2> first, std::span<const Vec2> second, const BandOptions& options = {});

		////////////////////////////////////////////////////////////////
		//
		//	Grid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を格子状に分割した Mesh2D を作成します。
		/// @param size Mesh2D を作成する長方形のサイズ
		/// @param divisions 横方向および縦方向の分割数
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、頂点数は `(x + 1) * (y + 1)`、三角形数は `2 * x * y` になります。
		/// @remark 頂点は上の行から順に、各行では左から右に並びます。横 1 分割なら `vertices[2 * i]` と `vertices[2 * i + 1]` を両端とする帯を作れます。
		/// @remark 長方形の左上から右下にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 分割数が正でない場合、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D Grid(const SizeF& size, const Size& divisions);

		/// @brief 長方形を格子状に分割した Mesh2D を作成します。
		/// @param rect Mesh2D を作成する長方形
		/// @param divisions 横方向および縦方向の分割数
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、頂点数は `(x + 1) * (y + 1)`、三角形数は `2 * x * y` になります。
		/// @remark 長方形の左上から右下にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 分割数が正でない場合、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D Grid(const RectF& rect, const Size& divisions);

		/// @brief 四角形を格子状に分割した Mesh2D を作成します。
		/// @param quad Mesh2D を作成する四角形
		/// @param divisions 横方向および縦方向の分割数
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、頂点数は `(x + 1) * (y + 1)`、三角形数は `2 * x * y` になります。
		/// @remark 四角形の各辺を補間して格子状の頂点を生成します。
		/// @remark 四角形の左上側から右下側にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 分割数が正でない場合、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D Grid(const Quad& quad, const Size& divisions);

		////////////////////////////////////////////////////////////////
		//
		//	TriangleGrid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 長方形を三角格子状に分割した Mesh2D を作成します。
		/// @param size Mesh2D を作成する長方形のサイズ
		/// @param divisions 横方向および縦方向の分割数
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、三角形数は `y * (2 * x + 1)` になります。
		/// @remark 各行の頂点を 1 段おきに横方向へ半分ずらして配置します。
		/// @remark 偶数行には `x + 1` 個、奇数行には `x + 2` 個の頂点を配置します。
		/// @remark 長方形の左上から右下にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 分割数が正でない場合、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D TriangleGrid(const SizeF& size, const Size& divisions);

		/// @brief 長方形を三角格子状に分割した Mesh2D を作成します。
		/// @param rect Mesh2D を作成する長方形
		/// @param divisions 横方向および縦方向の分割数
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、三角形数は `y * (2 * x + 1)` になります。
		/// @remark 各行の頂点を 1 段おきに横方向へ半分ずらして配置します。
		/// @remark 偶数行には `x + 1` 個、奇数行には `x + 2` 個の頂点を配置します。
		/// @remark 長方形の左上から右下にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 分割数が正でない場合、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D TriangleGrid(const RectF& rect, const Size& divisions);

		/// @brief 四角形を三角格子状に分割した Mesh2D を作成します。
		/// @param quad Mesh2D を作成する四角形
		/// @param divisions 横方向および縦方向の分割数
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、三角形数は `y * (2 * x + 1)` になります。
		/// @remark 各行の頂点を 1 段おきに横方向へ半分ずらして配置します。
		/// @remark 偶数行には `x + 1` 個、奇数行には `x + 2` 個の頂点を配置します。
		/// @remark 長方形の左上から右下にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 分割数が正でない場合、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D TriangleGrid(const Quad& quad, const Size& divisions);

		////////////////////////////////////////////////////////////////
		//
		//	RadialGrid
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円を放射状の格子に分割した Mesh2D を作成します。
		/// @param circle Mesh2D を作成する円
		/// @param divisions `{ 周方向の分割数, 半径方向の分割数 }`
		/// @return 作成した Mesh2D
		/// @remark `divisions` が `{ x, y }` の場合、頂点数は `1 + x * y`、三角形数は `x * (2 * y - 1)` になります。
		/// @remark 円の外接正方形の左上から右下にかけて、UV 座標 `(0, 0)` から `(1, 1)` が割り当てられます。
		/// @remark 各頂点の色は白に設定されます。
		/// @remark 周方向の分割数が 3 未満、半径方向の分割数が正でない、または必要な頂点数が `MaxVertexCount` を超える場合は空の Mesh2D を返します。
		[[nodiscard]]
		static Mesh2D RadialGrid(const Circle& circle, const Size& divisions);
	};
}

# include "detail/Mesh2D.ipp"
