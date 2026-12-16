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
# include "P2ShapeDef.hpp"
# include "P2Contact.hpp"
# include "P2GroundContact.hpp"
# include "P2Geometry.hpp"
# include "../Array.hpp"
# include "../ColorHSV.hpp"
# include "../MultiPolygon.hpp"
# include <memory>
# include <utility>

namespace s3d
{
	class P2BodyRef;

	namespace detail
	{
		class P2ShapeIterator;
		struct P2WorldState;
		struct P2WorldDetail;
	}

	/// @brief 部品から取得できる図形の種類
	enum class P2ShapeType : uint8
	{
		/// @brief 円。中心線の長さが 0 のカプセルを含みます。
		Circle,

		/// @brief カプセル
		Capsule,

		/// @brief 線分
		Line,

		/// @brief 折れ線
		Chain,

		/// @brief 三角形
		Triangle,

		/// @brief 凸四角形。長方形を含みます。
		Quad,

		/// @brief 角丸長方形。角の半径によって長方形、カプセル、円になるものを除きます。
		RoundRect,

		/// @brief 多角形。凹四角形や複数の島からなる多角形を含みます。
		Polygon,
	};

	/// @brief 物体が所有する部品への参照。物体が消えると無効になります。
	/// @remark 無効な参照からの状態取得（`id()`、`localID()`、`isValid()` を除く）や設定変更は Error を送出します。
	/// @remark 空間検索のコールバック中に同じワールドの状態を変更しようとすると Error を送出します。
	///
	/// @par 図形の取得
	/// 現在の姿勢を反映した世界座標（cm）の図形を返します。取得後に物体が動いても、返した図形は変化しません。
	/// `const Quad floor = body.shape().getQuad();` のように使用します。種類が不明な場合は getType() で調べます。
	/// 図形に合わない取得関数を呼ぶと Error を送出します。三角形と凸四角形の頂点順は作成時と異なる場合があります。
	/// 描画だけが目的なら、図形をコピーせずに draw() や drawFrame() で部品を直接描けます。
	class P2ShapeRef
	{
	public:

		/// @brief 部品の ID を返します。
		/// @return 部品が失効した後も元の ID を返します。
		[[nodiscard]]
		P2ShapeID id() const noexcept;

		/// @brief ワールド内での部品の生成番号を返します。
		/// @return `id().localID()` と同じ値。失効後も元の番号を返します。
		/// @remark 部品の比較や検索には `id()` を使います。
		[[nodiscard]]
		uint64 localID() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return 参照先の部品がワールドに存在する場合は true
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief センサーであるかを返します。
		[[nodiscard]]
		bool isSensor() const;

		/// @brief この部品を構成する衝突判定用の子形状の数を返します。
		[[nodiscard]]
		size_t numChildren() const;

		/// @brief 部品全体から取得できる図形の種類を返します。
		/// @remark 長方形は Quad、角丸長方形は角の半径に応じて Quad、RoundRect、Capsule、Circle のいずれかになります。
		[[nodiscard]]
		P2ShapeType getType() const;

		/// @brief 円を返します。
		[[nodiscard]]
		Circle getCircle() const;

		/// @brief カプセルの中心線と半径を返します。
		[[nodiscard]]
		P2Capsule getCapsule() const;

		/// @brief 線分を返します。
		[[nodiscard]]
		Line getLine() const;

		/// @brief 折れ線の頂点列と閉線・片面の設定を返します。補助点は含みません。
		[[nodiscard]]
		P2ChainGeometry getChain() const;

		/// @brief 折れ線の頂点列と閉線・片面の設定を出力します。
		/// @param dst 結果の格納先。頂点列の領域を再利用します。
		void getChain(P2ChainGeometry& dst) const;

		/// @brief 三角形を返します。
		[[nodiscard]]
		Triangle getTriangle() const;

		/// @brief 長方形または凸四角形の 4 頂点を返します。
		[[nodiscard]]
		Quad getQuad() const;

		/// @brief 角丸長方形と、その中心まわりの回転角を返します。
		[[nodiscard]]
		P2OrientedRoundRect getRoundRect() const;

		/// @brief 多角形の島の数を返します。穴は数えません。
		[[nodiscard]]
		size_t numPolygons() const;

		/// @brief 多角形の指定した島を穴を含めて返します。
		/// @param index 島の番号（0 から）
		/// @throws Error 島の番号が範囲外の場合
		[[nodiscard]]
		Polygon getPolygon(size_t index = 0) const;

		/// @brief 多角形のすべての島を穴を含めて返します。
		[[nodiscard]]
		MultiPolygon getMultiPolygon() const;

		/// @brief 多角形のすべての島を穴を含めて出力します。
		/// @param dst 結果の格納先
		void getMultiPolygon(MultiPolygon& dst) const;

		/// @brief 部品の密度（kg/m²）を返します。
		[[nodiscard]]
		double getDensity() const;

		/// @brief 部品全体の密度を変更し、物体の質量と重心を更新します。
		/// @param density 新しい密度（kg/m²）
		/// @remark 値が変わると物体を起こします。原点の速度を保つため、回転中に重心が移ると重心の速度も変わります。
		/// @throws Error 密度が負の場合、線分や折れ線に 0 以外を指定した場合、または動的物体の質量が 0 になる場合
		void setDensity(double density);

		/// @brief 現在の摩擦係数、反発係数、接線速度などを返します。
		/// @remark 部品で反発の閾値を指定していない場合、`restitutionThreshold` は `none` です。
		[[nodiscard]]
		P2Surface getSurface() const;

		/// @brief 部品の表面の性質を設定します。値が変わると接触している物体を起こします。
		/// @param surface 新しい表面の性質
		/// @remark 既存の接触にも次の物理更新で反映されます。変更自体による接触終了や開始の通知はありません。
		/// @throws Error 摩擦係数、反発係数、転がり抵抗、反発の閾値のいずれかが負の場合
		void setSurface(const P2Surface& surface);

		/// @brief 衝突する組み合わせの設定を返します。
		[[nodiscard]]
		P2Filter getFilter() const;

		/// @brief 衝突する組み合わせを変更します。
		/// @param filter 部品全体に適用するフィルター
		/// @remark 接触中の相手との End と Begin が次の更新で同時に届くことがあります。
		void setFilter(P2Filter filter);

		/// @brief センサーが直前の物理更新で検出した相手を取得します。
		/// @return 子形状の組ごとの相手の情報。センサー以外では空になります。
		/// @remark 高速で通過した相手や既に破棄された相手も含みます。同じ物体を 1 回だけ数えるには getOverlapBodyIDs() を使います。
		[[nodiscard]]
		Array<P2ShapeInfo> getOverlaps() const;

		/// @brief センサーが直前の物理更新で検出した相手を出力します。
		/// @param dst getOverlaps() と同じ結果で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		std::span<const P2ShapeInfo> getOverlaps(Array<P2ShapeInfo>& dst SIV3D_LIFETIMEBOUND) const;

		/// @brief センサーが直前の物理更新で何かを検出したかを調べます。
		/// @return 検出した相手がいれば true。センサー以外では常に false
		/// @remark 高速で通過した相手や更新後に破棄された相手も含みます。現在の位置での重なりは P2World::overlapShape() で調べられます。
		[[nodiscard]]
		bool isOverlapping() const;

		/// @brief センサーが直前の物理更新で指定した物体を検出したかを調べます。
		/// @param other 相手の物体 ID
		/// @return 検出していれば true。別のワールドの ID や空の ID では false
		/// @see isOverlapping()
		[[nodiscard]]
		bool isOverlapping(P2BodyID other) const;

		/// @brief `sensor.isOverlapping(player)` のようにセンサーが物体を検出したかを調べます。
		/// @param other 相手の物体
		/// @return `isOverlapping(other.id())` と同じ結果
		[[nodiscard]]
		bool isOverlapping(const P2BodyRef& other) const;

		/// @brief センサーが直前の物理更新で検出した物体の ID を取得します。
		/// @return 物体の生成順に並んだ重複のない ID の配列。センサー以外では空になります。
		/// @remark 複数の部品や子形状を検出しても 1 物体につき 1 件です。物体ごとの進入・退出は P2SensorTracker で追跡できます。
		/// @see isOverlapping()
		[[nodiscard]]
		Array<P2BodyID> getOverlapBodyIDs() const;

		/// @brief センサーが直前の物理更新で検出した物体の ID を出力します。
		/// @param dst getOverlapBodyIDs() と同じ結果で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		std::span<const P2BodyID> getOverlapBodyIDs(Array<P2BodyID>& dst SIV3D_LIFETIMEBOUND) const;

		/// @brief この部品がほかの物体と接触しているかを調べます。
		/// @return この部品での固体同士の接触が 1 つ以上あれば true。センサーでは常に false
		/// @remark 接触の扱いは P2BodyRef::isTouching() と共通です。センサーの検出結果には getOverlaps() を使います。
		[[nodiscard]]
		bool isTouching() const;

		/// @brief この部品が指定した物体と接触しているかを調べます。
		/// @param other 相手の物体の ID
		/// @return 相手と接触していれば true。所有する物体、別のワールドの ID、無効な ID では false
		/// @see isTouching()
		[[nodiscard]]
		bool isTouching(P2BodyID other) const;

		/// @brief `feet.isTouching(ground)` のように部品と物体の接触を調べます。
		/// @param other 相手の物体
		/// @return `isTouching(other.id())` と同じ結果
		[[nodiscard]]
		bool isTouching(const P2BodyRef& other) const;

		/// @brief この部品で接地しているかを調べます。
		/// @param filter 足場とみなす接触の条件
		/// @return 条件に合う接触が 1 つでもあれば true。センサーでは常に false
		/// @remark `feet.isGrounded()` で足元の固体部品に限定できます。条件と例外は P2BodyRef::isGrounded() と共通です。
		[[nodiscard]]
		bool isGrounded(const P2GroundFilter& filter = {}) const;

		/// @brief この部品を支えている足場との接触を取得します。
		/// @param filter 足場とみなす接触の条件
		/// @return 足場側の接触情報。該当する接触がない場合やセンサーの場合は `none`
		/// @see P2BodyRef::getGroundContact()
		[[nodiscard]]
		Optional<P2GroundContact> getGroundContact(const P2GroundFilter& filter = {}) const;

		/// @brief この部品に接触している相手の物体 ID を取得します。
		/// @return 重複のない物体 ID の配列。順序は未規定です。センサーでは空になります。
		/// @see isTouching()
		[[nodiscard]]
		Array<P2BodyID> getContactBodyIDs() const;

		/// @brief この部品に接触している相手の物体 ID を出力します。
		/// @param dst getContactBodyIDs() と同じ結果で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		std::span<const P2BodyID> getContactBodyIDs(Array<P2BodyID>& dst SIV3D_LIFETIMEBOUND) const;

		/// @brief 部品の接触を取得します。
		/// @return 子形状の組ごとの接触情報。センサーでは空になります。
		/// @remark 接触通知の設定にかかわらず取得できます。センサーの検出結果には getOverlaps() を使います。
		/// @see isTouching(), P2Contact::getPoints()
		[[nodiscard]]
		Array<P2Contact> getContacts() const;

		/// @brief 部品の接触を出力します。
		/// @param dst getContacts() と同じ結果で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		std::span<const P2Contact> getContacts(Array<P2Contact>& dst SIV3D_LIFETIMEBOUND) const;

		////////////////////////////////////////////////////////////////
		//
		//	描画
		//
		////////////////////////////////////////////////////////////////

		/// @brief この部品だけを現在の姿勢で描画します。
		/// @param color 色
		/// @remark 線分と折れ線は画面上で約 1 ピクセルの幅になります。センサーも直接指定すれば描画できます。
		/// @return `*this`
		const P2ShapeRef& draw(const ColorF& color = Palette::White) const& SIV3D_LIFETIMEBOUND;

		/// @brief 現在の姿勢で描画します。
		/// @param color 部品の色
		/// @return 描画した部品への参照
		P2ShapeRef draw(const ColorF& color = Palette::White) &&;

		/// @brief この部品の輪郭を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @return `*this`
		const P2ShapeRef& drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) const& SIV3D_LIFETIMEBOUND;

		/// @brief 輪郭を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @return 描画した部品への参照
		P2ShapeRef drawFrame(double thickness = 1.0, const ColorF& color = Palette::White) &&;

		/// @brief この部品の輪郭と、円の回転を示す半径線を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭と半径線の色
		/// @remark 半径線は円の中心から物体の局所 X 軸の正方向に引きます。多角形の分割線は描きません。
		/// @return `*this`
		const P2ShapeRef& drawWireframe(double thickness = 1.0, const ColorF& color = Palette::White) const& SIV3D_LIFETIMEBOUND;

		/// @brief 輪郭と円の半径線を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭と半径線の色
		/// @return 描画した部品への参照
		P2ShapeRef drawWireframe(double thickness = 1.0, const ColorF& color = Palette::White) &&;

		/// @brief 円の半径線に別の色を指定して輪郭を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @param radiusColor 円の中心から物体の局所 X 軸の正方向に引く線の色
		/// @return `*this`
		const P2ShapeRef& drawWireframe(double thickness, const ColorF& color, const ColorF& radiusColor) const& SIV3D_LIFETIMEBOUND;

		/// @brief 輪郭と円の半径線を別の色で描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @param radiusColor 半径線の色
		/// @return 描画した部品への参照
		P2ShapeRef drawWireframe(double thickness, const ColorF& color, const ColorF& radiusColor) &&;

	private:

		friend class P2BodyRef;
		friend class detail::P2ShapeIterator;
		friend class P2SensorTracker;
		friend class P2World;

		P2ShapeRef(const std::shared_ptr<detail::P2WorldState>& state, P2ShapeID id) noexcept;

		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		void drawShape(double thickness, const ColorF& color, const ColorF* radiusColor) const;

		std::shared_ptr<detail::P2WorldState> m_state;
		P2ShapeID m_id;
	};
}

# include "detail/P2ShapeRef.ipp"
