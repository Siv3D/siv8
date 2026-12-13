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
# include "P2Body.hpp"
# include "P2BodyPart.hpp"
# include "P2DebugDraw.hpp"
# include "P2Joint.hpp"
# include "P2AxisJoint.hpp"
# include "P2DistanceJoint.hpp"
# include "P2MotorJoint.hpp"
# include "P2Query.hpp"
# include "P2StepClock.hpp"
# include <functional>
# include <initializer_list>
# include <span>
# include <type_traits>
# include <utility>

namespace s3d
{
	namespace detail
	{
		template <class F, class Context>
		concept P2Callback = (std::is_copy_constructible_v<std::decay_t<F>>
			&& std::is_nothrow_invocable_r_v<bool, const std::decay_t<F>&, const Context&>);
	}

	/// @brief cm・kg・s・rad を使う 2D 物理ワールド
	/// @remark 等倍描画では 1 cm がシーン上の 1 ピクセルに対応します。座標は右向きが +X、下向きが +Y です。
	/// @remark 同じワールドの更新、照会、物体の操作と破棄は直列に行ってください。
	/// @remark 作成した P2Body を保持している間だけ物体が存在します。ワールドを破棄すると全物体が無効になります。
	/// @remark 通知と検索結果は子形状ごとに得られます。同じ多角形を繰り返し配置するときは P2PreparedShape を共有できます。
	/// @remark 空間検索のコールバック中に同じワールドを編集・更新すると Error を送出します。物体・ジョイント・ワールドの破棄は列挙の終了まで延期します。
	/// @remark ジョイントには同じワールドの異なる 2 物体を接続し、少なくとも一方を動的物体にします。違反すると Error を送出します。
	/// @remark 接続点と軸は作成時の世界座標で指定し、接続後は各物体とともに移動・回転します。接続時に両端を起こします。
	class P2World
	{
	public:

		/// @brief 指定した設定で物理ワールドを作成します。
		/// @throws Error 設定が範囲外、またはワールドを作成できない場合
		[[nodiscard]]
		explicit P2World(const P2WorldSettings& settings = {});

		P2World(const P2World&) = delete;
		P2World& operator =(const P2World&) = delete;
		P2World(P2World&&) noexcept;
		P2World& operator =(P2World&&) noexcept;
		~P2World();

		/// @brief 全物体、ジョイントと通知を破棄します。重力などの設定と登録した判定関数を維持します。
		void clear();

		/// @brief これまでの使用状況から次のワールドの予約量を見積もります。
		/// @remark 代表的な場面を数回更新してから取得し、次のワールドの `P2WorldSettings::capacity` に渡します。
		/// @remark 物体の状態や設定は含みません。更新や追加に伴うすべてのメモリ確保を防ぐものではありません。
		[[nodiscard]]
		P2WorldCapacity getCapacityHint() const;

		/// @brief ワールド内の物体数を返します。ドラッグ用の内部の支点は含みません。
		[[nodiscard]]
		size_t numBodies() const;

		/// @brief ID を使って物体を参照します。
		/// @return 対象が存在しない場合や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2BodyRef> findBody(P2BodyID id) const;

		/// @brief ワールド内のジョイント数を返します。
		[[nodiscard]]
		size_t numJoints() const;

		/// @brief ID を使ってジョイントを参照します。
		/// @return 対象が存在しない場合や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2JointRef> findJoint(P2JointID id) const;

		/// @brief 重力加速度（cm/s²）を返します。
		[[nodiscard]]
		Vec2 getGravity() const;

		/// @brief 重力加速度（cm/s²）を設定します。休眠中の物体は起こしません。
		void setGravity(Vec2 gravity);

		/// @brief ワールドと同じ周波数の時計を作成します。
		/// @param maxSteps 描画 1 フレームで追い付く物理更新回数の上限
		[[nodiscard]]
		P2StepClock makeClock(int32 maxSteps = 4) const;

		/// @brief 固定時間だけ物理演算を進め、今回の通知を返します。
		/// @return 次の更新、全消去、ワールドの移動または破棄まで有効な通知
		/// @throws Error 通知のコールバック中に再び更新した場合
		P2StepEvents step();

		/// @brief 固定時間だけ物理演算を進め、移動した物体の情報も出力します。
		/// @param moves 今回の移動と入眠の通知で上書きされる配列
		P2StepEvents step(Array<P2MoveEvent>& moves);

		/// @brief 物理形状の分割線や接触点などを現在の座標変換で描画します。
		/// @param options 描画する範囲と項目、画面上の線幅など
		/// @remark 範囲の省略時は描画先から可視範囲を求めます。範囲は候補の絞り込みに使い、形状は切り抜きません。
		void drawDebug(const P2DebugDrawOptions& options = {}) const;

		/// @brief 接触の詳細を取得します。失効した ID には `none` を返します。
		[[nodiscard]]
		Optional<P2Contact> getContact(P2ContactID id) const;

		/// @brief 指定した点を含む面を持つ形状を順不同で返します。線分とチェーンは対象外です。
		/// @param point 世界座標の点（cm）
		/// @param filter 検索条件
		[[nodiscard]]
		Array<P2ShapeInfo> overlapPoint(Vec2 point, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した点を含む形状で dst を上書きします。
		void overlapPoint(Vec2 point, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した点を含む形状を順不同で列挙します。f が false を返すと終了します。
		void forEachPointOverlap(Vec2 point, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief 軸に平行な長方形と重なる可能性がある形状を順不同で返します。
		/// @param bounds 世界座標の長方形（cm）。幅や高さが 0 でも検索できます。
		/// @param filter 検索条件
		/// @remark 余白を持つ境界ボックスで検索します。形状との重なりを調べるには `overlapShape()` を使います。
		/// @throws Error 幅または高さが負の場合
		[[nodiscard]]
		Array<P2ShapeInfo> overlapAABB(const RectF& bounds, const P2QueryFilter& filter = {}) const;

		/// @brief 長方形と重なる可能性がある形状で dst を上書きします。
		void overlapAABB(const RectF& bounds, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief 長方形と重なる可能性がある形状を順不同で列挙します。f が false を返すと終了します。
		void forEachAABBOverlap(const RectF& bounds, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で円と重なる形状を順不同で返します。わずかな隙間がある場合も含みます。
		/// @param circle 世界座標の円（cm）
		/// @param filter 検索条件
		/// @throws Error 半径が正でない場合
		[[nodiscard]]
		Array<P2ShapeInfo> overlapShape(const Circle& circle, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で指定した形状と重なる形状を順不同で返します。わずかな隙間がある場合も含みます。
		/// @param shape 世界座標の検索形状（cm）
		/// @param filter 検索条件
		/// @throws Error 検索形状が不正な場合
		[[nodiscard]]
		Array<P2ShapeInfo> overlapShape(const P2QueryShape& shape, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で円と重なる形状で dst を上書きします。
		void overlapShape(const Circle& circle, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した形状と重なる形状で dst を上書きします。
		void overlapShape(const P2QueryShape& shape, Array<P2ShapeInfo>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で円と重なる形状を順不同で列挙します。
		/// @param f 形状ごとに呼ぶ関数。false を返すと列挙を終了します。
		/// @remark 関数が送出した例外は列挙を終了してから呼び出し元へ伝えます。
		void forEachOverlap(const Circle& circle, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した形状と重なる形状を順不同で列挙します。f が false を返すと終了します。
		void forEachOverlap(const P2QueryShape& shape, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief レイが最初に衝突する位置と形状を返します。
		/// @param ray 世界座標のレイ
		/// @param maxDistance 始点から調べる有限の最大距離（cm）
		/// @param filter 検索条件
		/// @return 衝突しない場合や最大距離が 0 の場合は `none`
		/// @remark レイの検索では距離 0 の衝突を無視します。始点を含む子形状の出口は得られず、同じ部品の別の子形状には当たることがあります。
		/// @throws Error 最大距離が負の場合
		[[nodiscard]]
		Optional<P2RaycastHit> raycast(const Ray2D& ray, double maxDistance, const P2QueryFilter& filter = {}) const;

		/// @brief レイが衝突するすべての形状の結果を順不同で返します。
		/// @see raycast()
		[[nodiscard]]
		Array<P2RaycastHit> raycastAll(const Ray2D& ray, double maxDistance, const P2QueryFilter& filter = {}) const;

		/// @brief レイが衝突するすべての形状の結果で dst を上書きします。
		void raycastAll(const Ray2D& ray, double maxDistance, Array<P2RaycastHit>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief レイが衝突する形状を順不同で列挙します。
		/// @param f 衝突ごとに探索の継続、範囲の短縮、終了を選ぶ関数
		/// @see raycast()
		void forEachRaycastHit(const Ray2D& ray, double maxDistance, FunctionRef<P2CastAction(const P2RaycastHit&)> f,
			const P2QueryFilter& filter = {}) const;

		/// @brief 現在のワールド内で円を直線移動させたときの最も近い衝突を返します。
		/// @param circle 開始位置の円（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param filter 検索条件
		/// @return 衝突しない場合は `none`
		/// @remark 初期重なりは距離 0 になり得ます。開始位置や終点での重なりを調べるには `overlapShape()` を使います。
		/// @throws Error 半径が正でない場合
		[[nodiscard]]
		Optional<P2ShapeCastHit> shapeCast(const Circle& circle, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 現在のワールド内で形状を直線移動させたときの最も近い衝突を返します。
		/// @param shape 開始位置の形状（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param filter 検索条件
		/// @return 衝突しない場合は `none`。初期重なりは距離 0 になることがあります。
		/// @throws Error 検索形状が不正な場合
		[[nodiscard]]
		Optional<P2ShapeCastHit> shapeCast(const P2QueryShape& shape, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 円の直線移動で衝突するすべての形状の結果を順不同で返します。
		[[nodiscard]]
		Array<P2ShapeCastHit> shapeCastAll(const Circle& circle, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 形状の直線移動で衝突するすべての形状の結果を順不同で返します。
		[[nodiscard]]
		Array<P2ShapeCastHit> shapeCastAll(const P2QueryShape& shape, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 円の直線移動で衝突するすべての形状の結果で dst を上書きします。
		void shapeCastAll(const Circle& circle, Vec2 translation, Array<P2ShapeCastHit>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief 形状の直線移動で衝突するすべての形状の結果で dst を上書きします。
		void shapeCastAll(const P2QueryShape& shape, Vec2 translation, Array<P2ShapeCastHit>& dst, const P2QueryFilter& filter = {}) const;

		/// @brief 円の直線移動で衝突する形状を順不同で列挙します。
		/// @param f 衝突ごとに探索の継続、範囲の短縮、終了を選ぶ関数
		/// @remark 関数が送出した例外は列挙を終了してから呼び出し元へ伝えます。
		void forEachShapeCastHit(const Circle& circle, Vec2 translation, FunctionRef<P2CastAction(const P2ShapeCastHit&)> f,
			const P2QueryFilter& filter = {}) const;

		/// @brief 形状の直線移動で衝突する形状を順不同で列挙します。
		/// @param f 衝突ごとに探索の継続、範囲の短縮、終了を選ぶ関数
		void forEachShapeCastHit(const P2QueryShape& shape, Vec2 translation, FunctionRef<P2CastAction(const P2ShapeCastHit&)> f,
			const P2QueryFilter& filter = {}) const;

		/// @brief 接触への応答を許可するかを決める関数を、最初の更新前に登録します。
		/// @param rule 通常の接触と連続衝突の候補に対し、応答する場合に true を返す関数
		/// @remark `useContactRule` を有効にした動的物体が対象です。休眠中は必要に応じて物体を起こしてください。
		/// @remark 関数はワールドが保持し、並列に実行することがあります。物理 API の呼び出しや外部状態の変更はできません。
		/// @remark コピー可能で、const オブジェクトから例外を送出せずに呼び出せる関数を指定してください。
		/// @throws Error ヌル関数ポインタを渡した場合、または最初の更新後に登録した場合
		template <class F> requires detail::P2Callback<F, P2ContactContext>
		void setContactRule(F&& rule);

		/// @brief 衝突候補を絞り込む関数を最初の更新前に登録します。
		/// @param filter 少なくとも片側で `enableCustomFiltering` を指定した候補について、許可する場合に true を返す関数
		/// @remark 既存の固体の接触は再評価されません。判定関数の制約は `setContactRule()` と同じです。
		/// @throws Error ヌル関数ポインタを渡した場合、または最初の更新後に登録した場合
		template <class F> requires detail::P2Callback<F, P2FilterContext>
		void setCustomFilter(F&& filter);

		/// @brief 世界座標の円から静的物体を作成します。
		[[nodiscard]]
		P2Body createStatic(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 世界座標の長方形から静的物体を作成します。
		[[nodiscard]]
		P2Body createStatic(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標のカプセルの中心線の中点を原点とする静的物体を作成します。
		/// @see createBody(const P2BodyDef&, const P2Capsule&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createStatic(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 世界座標の角丸長方形の中心を原点とする静的物体を作成します。
		/// @see createBody(const P2BodyDef&, const RoundRect&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createStatic(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標の三角形の面積重心を原点とする静的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Triangle&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createStatic(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 世界座標の四角形の面積重心を原点とする静的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Quad&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createStatic(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 世界座標の両面の線分の中点を原点とする静的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Line&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createStatic(const Line& line, const P2ShapeDef& def = {});

		/// @brief 座標原点 (0, 0) を基準に世界座標の折れ線を持つ静的物体を作成します。
		/// @see createBody(const P2BodyDef&, const P2Chain&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createStatic(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 世界座標の多角形の面積重心（穴を除く）を原点とする静的物体を作成します。
		/// @throws Error 形状を準備できない、または設定が不正な場合
		[[nodiscard]]
		P2Body createStatic(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 世界座標の複数の多角形全体の面積重心（穴を除く）を原点とする静的物体を作成します。
		/// @throws Error 形状を準備できない、または設定が不正な場合
		[[nodiscard]]
		P2Body createStatic(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 世界座標の円から運動学的物体を作成します。
		[[nodiscard]]
		P2Body createKinematic(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 世界座標の長方形から運動学的物体を作成します。
		[[nodiscard]]
		P2Body createKinematic(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標のカプセルの中心線の中点を原点とする運動学的物体を作成します。
		/// @see createBody(const P2BodyDef&, const P2Capsule&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createKinematic(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 世界座標の角丸長方形の中心を原点とする運動学的物体を作成します。
		/// @see createBody(const P2BodyDef&, const RoundRect&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createKinematic(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標の三角形の面積重心を原点とする運動学的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Triangle&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createKinematic(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 世界座標の四角形の面積重心を原点とする運動学的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Quad&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createKinematic(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 世界座標の両面の線分の中点を原点とする運動学的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Line&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createKinematic(const Line& line, const P2ShapeDef& def = {});

		/// @brief 座標原点 (0, 0) を基準に世界座標の両面の折れ線を持つ運動学的物体を作成します。
		/// @throws Error 片面の折れ線を指定した場合、または設定が不正な場合
		[[nodiscard]]
		P2Body createKinematic(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 世界座標の多角形の面積重心（穴を除く）を原点とする運動学的物体を作成します。
		/// @throws Error 形状を準備できない、または設定が不正な場合
		[[nodiscard]]
		P2Body createKinematic(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 世界座標の複数の多角形全体の面積重心（穴を除く）を原点とする運動学的物体を作成します。
		/// @throws Error 形状を準備できない、または設定が不正な場合
		[[nodiscard]]
		P2Body createKinematic(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 世界座標の円の中心を原点とする動的物体を作成します。
		[[nodiscard]]
		P2Body createDynamic(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 世界座標の長方形の中心を原点とする動的物体を作成します。
		[[nodiscard]]
		P2Body createDynamic(const RectF& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標のカプセルの中心線の中点を原点とする動的物体を作成します。
		/// @see createBody(const P2BodyDef&, const P2Capsule&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createDynamic(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 世界座標の角丸長方形の中心を原点とする動的物体を作成します。
		/// @see createBody(const P2BodyDef&, const RoundRect&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createDynamic(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 世界座標の三角形の面積重心を原点とする動的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Triangle&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createDynamic(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 世界座標の四角形の面積重心を原点とする動的物体を作成します。
		/// @see createBody(const P2BodyDef&, const Quad&, const P2ShapeDef&)
		[[nodiscard]]
		P2Body createDynamic(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 世界座標の多角形の面積重心（穴を除く）を原点とする動的物体を作成します。
		/// @throws Error 形状を準備できない、または設定が不正な場合
		[[nodiscard]]
		P2Body createDynamic(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 世界座標の複数の多角形全体の面積重心（穴を除く）を原点とする動的物体を作成します。
		/// @throws Error 形状を準備できない、または設定が不正な場合
		[[nodiscard]]
		P2Body createDynamic(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 部品のない静的物体または運動学的物体を作成します。
		/// @throws Error 動的物体を指定した場合、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body);

		/// @brief 局所座標で指定した部品を一括で取り付け、重心が確定してから初速度を設定します。
		/// @param body 物体の設定
		/// @param parts 部品の列。追加順に `shape(index)` で参照できます。
		/// @throws Error 形状や設定が不正、または動的物体の総質量が正でない場合。物体は作成されません。
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, std::span<const P2BodyPart> parts);

		/// @brief 部品のリストを指定して物体を作成します。
		/// @see createBody(const P2BodyDef&, std::span<const P2BodyPart>)
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, std::initializer_list<P2BodyPart> parts);

		/// @brief 局所座標で指定した円を持つ物体を作成します。
		/// @throws Error 半径が正でない、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Circle& circle, const P2ShapeDef& shape = {});

		/// @brief 局所座標で指定した長方形を持つ物体を作成します。
		/// @throws Error 幅または高さが正でない、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const RectF& rect, const P2ShapeDef& shape = {});

		/// @brief 局所座標のカプセルを持つ物体を作成します。中心線の長さは 0 または 0.5 cm を超える値を指定します。
		/// @throws Error 形状や設定が不正、または動的物体の質量が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const P2Capsule& capsule, const P2ShapeDef& shape = {});

		/// @brief 局所座標の角丸長方形を持つ物体を作成します。半径は 0 以上で、短辺の半分を上限として扱います。
		/// @remark 上限では幅と高さの差が 0 または 0.5 cm を超える必要があります。
		/// @remark 角丸の質量と慣性は近似値です。半径が上限に達すると円またはカプセルとして計算するため、値が不連続になることがあります。
		/// @throws Error 形状や設定が不正、または動的物体の質量が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const RoundRect& rect, const P2ShapeDef& shape = {});

		/// @brief 局所座標の三角形を持つ物体を作成します。
		/// @throws Error 形状や設定が不正、または動的物体の質量が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Triangle& triangle, const P2ShapeDef& shape = {});

		/// @brief 局所座標の四角形を持つ物体を作成します。凹四角形は分割して 1 つの部品として扱います。
		/// @throws Error 形状や設定が不正、または動的物体の質量が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Quad& quad, const P2ShapeDef& shape = {});

		/// @brief 局所座標の両面の線分を持つ物体を作成します。長さは 0.5 cm を超える値を指定します。密度は 0 です。
		/// @throws Error 形状や設定が不正、または動的物体の質量が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Line& line, const P2ShapeDef& shape = {});

		/// @brief 局所座標の折れ線を持つ物体を作成します。片面の折れ線は静的物体にのみ使用できます。
		/// @throws Error 形状や設定が不正、または動的物体の質量が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const P2Chain& chain, const P2ShapeDef& shape = {});

		/// @brief 局所座標の多角形を 1 つの部品とする物体を作成します。
		/// @throws Error 形状が不正、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Polygon& polygon, const P2ShapeDef& shape = {});

		/// @brief 局所座標の複数の多角形を 1 つの部品とする物体を作成します。
		/// @throws Error 形状が不正、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const MultiPolygon& polygons, const P2ShapeDef& shape = {});

		/// @brief 準備済みの形状を 1 つの部品とする物体を作成します。
		/// @throws Error 形状が不正、動的物体の質量が正でない、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const P2PreparedShape& prepared, const P2ShapeDef& shape = {});

		/// @brief 共通の支点を中心に 2 物体を回転できるように接続します。初期の相対角を 0 とします。
		/// @param anchor 支点（世界座標、cm）
		[[nodiscard]]
		P2PivotJoint createPivotJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, const P2JointSettings& settings = {});

		/// @brief 接続点間の距離を作成時の長さに固定します。作成後にばねや長さの制限を設定できます。
		/// @param anchorA A 側の接続点（世界座標、cm）
		/// @param anchorB B 側の接続点（世界座標、cm）
		/// @throws Error 接続点間の距離が 0.5 cm 未満の場合
		[[nodiscard]]
		P2DistanceJoint createDistanceJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchorA, Vec2 anchorB,
			const P2JointSettings& settings = {});

		/// @brief 接続点間の距離に上限を設けるロープを作成します。物理演算上の下限は 0.5 cm です。
		/// @param maxLength ロープの長さ（cm）
		/// @throws Error 長さが 0.5 cm 以下の場合
		/// @see createDistanceJoint()
		[[nodiscard]]
		P2DistanceJoint createRopeJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchorA, Vec2 anchorB, double maxLength,
			const P2JointSettings& settings = {});

		/// @brief 相対角を保って B を A の軸に沿って動かせるように接続します。
		/// @param anchor 両端の接続点の初期位置（世界座標、cm）
		/// @param axis B の移動の正方向（世界座標）。長さは問いません。
		/// @throws Error 軸がゼロベクトルの場合
		[[nodiscard]]
		P2SliderJoint createSliderJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, Vec2 axis,
			const P2JointSettings& settings = {});

		/// @brief B の回転と A の軸に沿った移動を許す車輪を作成します。
		/// @param anchor 車軸の初期位置（世界座標、cm）
		/// @param axis サスペンションの正方向（世界座標）。下向きは `Vec2{ 0, 1 }` です。
		/// @throws Error 軸がゼロベクトルの場合
		[[nodiscard]]
		P2WheelJoint createWheelJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, Vec2 axis,
			const P2JointSettings& settings = {});

		/// @brief 接続点の相対速度や姿勢を制御するモーターを作成します。
		/// @param anchor 両端の接続点の初期位置（世界座標、cm）
		/// @param settings 速度とばねの設定
		/// @throws Error 設定が不正な場合や、すべての駆動が無効な場合
		[[nodiscard]]
		P2MotorJoint createMotorJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, const P2MotorJointSettings& settings);

		/// @brief 2 物体の現在の相対位置と角度を保つように接続します。
		/// @param anchor 溶接する点（世界座標、cm）
		[[nodiscard]]
		P2WeldJoint createWeldJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, const P2JointSettings& settings = {});

		/// @brief 動的物体の指定した点を掴みます。`setTarget()` で目標位置を更新できます。
		/// @param body 掴む物体
		/// @param anchor 掴む点（世界座標、cm）
		/// @throws Error このワールドの動的物体でない場合、または設定が不正な場合
		[[nodiscard]]
		P2DragJoint createDragJoint(const P2BodyRef& body, Vec2 anchor, const P2DragJointSettings& settings = {});

	private:

		std::shared_ptr<detail::P2WorldDetail> m_detail;

		[[nodiscard]]
		detail::P2WorldDetail& world() const;
		void registerContactRule(std::function<bool(const P2ContactContext&)> rule);
		void registerCustomFilter(std::function<bool(const P2FilterContext&)> filter);
	};
}

# include "detail/P2World.ipp"
