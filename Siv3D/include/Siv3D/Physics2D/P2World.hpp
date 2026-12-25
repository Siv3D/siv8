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
# include "P2Types.hpp"
# include "P2Body.hpp"
# include "P2BodyPartDef.hpp"
# include "P2DebugDrawOptions.hpp"
# include "P2Events.hpp"
# include "P2Joint.hpp"
# include "P2Query.hpp"
# include "P2SensorTracker.hpp"
# include "../FixedStepClock.hpp"
# include "../Concepts.hpp"
# include <concepts>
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
	/// @remark 等倍描画では 1 cm がシーン上の 1 ピクセルに対応します。右向きが +X、下向きが +Y で、角度は時計回りが正です。
	/// @remark 同じワールドの更新、照会、物体やジョイントの操作と破棄は直列に行ってください。
	///
	/// @par 物理更新と衝突
	/// 描画ループの外で `auto clock = world.makeClock();` を作り、各フレームで `for (auto _ : clock.advance()) { world.step(); }` と書けます。
	/// 衝突する組を絞るには P2Filter、入力などで変わる条件に応じて通過を許可するには setContactRule() を使います。
	/// 衝突後の処理には step() が返す P2StepEvents、接地の確認には P2BodyRef::isGrounded() を使います。
	///
	/// @par 物体とジョイントの寿命
	/// 作成時に返される P2Body やジョイントのハンドルを保持してください。ハンドルを破棄すると、対応する物体やジョイントが消えます。
	/// 物体を破棄すると、接続していたジョイントも消えます。ワールドの破棄や `clear()` で、すべての物体とジョイントが無効になります。
	///
	/// @par ID と生成番号
	/// 比較や検索には `body.id()`、番号の表示や色分けには `body.localID()` を使います。
	/// 生成番号は物体・部品・ジョイントの種類ごとに 1 から増え、破棄した番号は再利用しません。作成に失敗すると欠番が生じることがあります。
	/// 種類ごとに管理枠は最大 16,777,215 個、生成番号は最大 1,099,511,627,775 です。上限を超えて作成しようとすると Error を送出します。
	/// ドラッグの内部支点や終了通知待ちの部品も管理枠を使います。
	///
	/// @par 空間検索
	/// 点を含む形状を選ぶには pick()、線や細い部品を少し離れた位置からもつかむには findNearest() を使います。
	/// overlapShape() は子形状ごと、overlapBodies() は物体ごとに結果を返します。重なりの有無だけなら hasOverlap() を使えます。
	/// 検索中に同じワールドを再検索できます。編集や更新を試みると Error を送出します。物体・ジョイント・ワールドの破棄は最も外側の検索が終わるまで延期します。
	/// 検索結果への参照はコールバックの呼び出し中だけ有効です。コールバックが例外を送出すると検索を終了し、呼び出し元に例外を伝えます。
	///
	/// @par 物体の作成
	/// `createDynamicCircle({ 400, 100 }, 20)` のように種類と形状を指定します。種類を変数で渡すときは `createCircle(type, { 400, 100 }, 20)` と書けます。
	/// 図形だけを渡すと世界座標で配置します。原点と図形を渡す場合、図形はその原点を基準とする局所座標で指定します。
	/// 例えば `createDynamicRect(pos, { 80, 20 })` は中央、`createDynamicRect(pos, RectF{ 0, -10, 80, 20 })` は左辺の中央が回転の基準です。
	/// 初期姿勢や複数の部品をまとめて指定するには createBody() に局所座標の図形を渡します。形状ごとの条件は createBody() と共通です。
	/// 形状や設定が不正な場合、または動的物体の総質量が正でない場合は Error を送出します。同じ多角形を繰り返し配置するときは P2PreparedShape を共有できます。
	///
	/// @par センサーの作成
	/// `world.createStaticCircleSensor({ 400, 300 }, 80)` のように名前の末尾に `Sensor` が付く関数は、設定の `isSensor` にかかわらずセンサーを作成します。
	/// 物体ごとの進入と退出は P2SensorTracker で追跡できます。センサーの既定の密度は 0 です。
	/// 重なりの通知には両方の部品で `enableSensorEvents` を有効にします。センサーだけで動的物体を作る場合は正の密度を指定してください。
	///
	/// @par ジョイントの作成
	/// 2 物体を接続する場合は、このワールドの異なる物体を指定し、少なくとも一方を動的物体にします。条件を満たさない場合は Error を送出します。
	/// 接続点と軸は作成時の世界座標で指定し、接続後は各物体とともに移動・回転します。接続時に両端の物体を起こします。
	class P2World
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	P2World
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物理ワールドを作成します。
		/// @param settings 重力、更新周波数、計算スレッド数などの設定
		/// @throws Error 設定が範囲外、またはワールドを作成できない場合
		[[nodiscard]]
		explicit P2World(const P2WorldSettings& settings = {});

		/// @brief 固定更新の周波数を指定して物理ワールドを作成します。
		/// @param frequency 物理更新の周波数（1 ～ 1,000,000,000 Hz の整数）
		/// @remark `P2World{ 90_Hz }` で周波数を、`P2World{ 90 }` で鉛直方向の重力を指定します。
		/// ほかの設定には P2WorldSettings の既定値を使います。
		/// @throws Error 周波数が整数でない場合、範囲外の場合、またはワールドを作成できない場合
		[[nodiscard]]
		explicit P2World(std::same_as<Hertz> auto frequency);

		/// @brief 重力加速度を指定して物理ワールドを作成します。
		/// @param gravity 重力加速度（cm/s²）。例えば `{ 200, 0 }` は右向きです。
		/// @remark ほかの設定には P2WorldSettings の既定値を使います。
		/// @throws Error ワールドを作成できない場合
		template <std::same_as<Vec2> Gravity = Vec2>
		[[nodiscard]]
		explicit P2World(Gravity gravity);

		/// @brief 鉛直方向の重力を指定して物理ワールドを作成します。
		/// @param gravityY 重力加速度の Y 成分（cm/s²、`bool` を除く数値）。正で下向き、負で上向き、0 で無重力です。
		/// @remark X 成分は 0 です。ほかの設定には P2WorldSettings の既定値を使います。
		/// @throws Error ワールドを作成できない場合
		[[nodiscard]]
		explicit P2World(Concept::Number auto gravityY);

		/// @brief ワールドはコピーできません。
		P2World(const P2World&) = delete;

		/// @brief ワールドはコピー代入できません。
		P2World& operator =(const P2World&) = delete;

		/// @brief ワールドを移動します。物体やジョイントのハンドルと ID は引き続き使えます。
		/// @remark 移動元では再代入まで、`findBody()`、`findShape()`、`findJoint()` は `none` を返し、ほかの照会・操作は Error を送出します。
		P2World(P2World&&) noexcept;

		/// @brief 現在のワールドを破棄し、移動元のワールドを引き継ぎます。
		/// @return 自身への参照
		P2World& operator =(P2World&&) noexcept;

		/// @brief ワールドと、その中のすべての物体とジョイントを破棄します。
		~P2World();

		/// @brief すべての物体、ジョイント、通知を破棄します。
		/// @remark 重力などの設定と登録した判定関数は維持します。次の更新まで判定関数を再登録できます。
		/// @remark ワールドの識別子が変わり、物体・部品・ジョイントの生成番号は 1 から始まります。
		/// @throws Error 通知または空間検索のコールバック中に呼び出した場合や、ワールドの識別子を使い切った場合
		void clear();

		/// @brief これまでの使用状況から、同規模のワールドに必要なメモリの予約量を見積もります。
		/// @return 次のワールドの `P2WorldSettings::capacity` に渡す予約量の目安
		/// @remark 代表的な場面を数回更新してから取得します。物体の状態や設定は含みません。追加のメモリ確保が発生することもあります。
		[[nodiscard]]
		P2WorldCapacity getCapacityHint() const;

		////////////////////////////////////////////////////////////////
		//
		//	numBodies / findBody / findShape / numJoints / findJoint
		//
		////////////////////////////////////////////////////////////////

		/// @brief ワールド内の物体数を取得します。
		/// @return ドラッグ用に内部で作成した支点を除く物体数
		[[nodiscard]]
		size_t numBodies() const;

		/// @brief ID から物体を探します。
		/// @param id 物体の ID
		/// @return 物体の寿命を延ばさない参照。対象が存在しない場合や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2BodyRef> findBody(P2BodyID id) const;

		/// @brief 衝突通知や空間検索で得た ID から部品を探します。
		/// @param id 部品の ID
		/// @return 部品の寿命を延ばさない参照。対象が存在しない場合や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2ShapeRef> findShape(P2ShapeID id) const;

		/// @brief ワールド内のジョイント数を取得します。
		/// @return ドラッグジョイントを含むジョイント数
		[[nodiscard]]
		size_t numJoints() const;

		/// @brief ID からジョイントを探します。
		/// @param id ジョイントの ID
		/// @return ジョイントの寿命を延ばさない参照。対象が存在しない場合や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2JointRef> findJoint(P2JointID id) const;

		////////////////////////////////////////////////////////////////
		//
		//	getGravity / setGravity / makeClock / step
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の重力加速度を取得します。
		/// @return 重力加速度（cm/s²）
		[[nodiscard]]
		Vec2 getGravity() const;

		/// @brief 重力加速度を設定します。休眠中の物体は起こしません。
		/// @param gravity 新しい重力加速度（cm/s²）。例えば `{ 0, 980 }` は下向きです。
		void setGravity(Vec2 gravity);

		/// @brief 重力加速度を `{ 0, gravityY }` に設定します。休眠中の物体は起こしません。
		/// @param gravityY 重力加速度の Y 成分（cm/s²、`bool` を除く数値）。正で下向き、負で上向き、0 で無重力です。
		void setGravity(Concept::Number auto gravityY);

		/// @brief ワールドと同じ更新周波数の時計を作成します。
		/// @param maxSteps 描画 1 フレームあたりの物理更新回数の上限（既定は 8 回）
		/// @return 経過時間から `step()` の呼び出し回数を求める、ワールドから独立した時計
		/// @throws Error maxSteps が 1 未満の場合
		[[nodiscard]]
		FixedStepClock makeClock(int32 maxSteps = detail::DefaultMaxStepsPerFrame) const;

		/// @brief 物理演算を固定時間（既定で 1/120 秒）だけ進めます。
		/// @return 今回の通知のビュー。次の `step()`、`clear()`、ワールドの移動・破棄まで有効です。
		/// @remark 通知は各回の直後に処理してください。接触・衝撃の通知は部品を作るときに P2ShapeDef::events で有効にします。
		/// @throws Error 通知または空間検索のコールバック中に呼び出した場合
		/// @see makeClock(), P2StepEvents
		P2StepEvents step();

		/// @brief 物理演算を固定時間だけ進め、物体の移動と入眠も記録します。
		/// @param moves 今回の移動と入眠の通知で上書きする配列
		/// @return 今回の通知のビュー。次の `step()`、`clear()`、ワールドの移動・破棄まで有効です。
		/// @throws Error 通知または空間検索のコールバック中に呼び出した場合
		P2StepEvents step(Array<P2MoveEvent>& moves);

		////////////////////////////////////////////////////////////////
		//
		//	drawDebug / getContact / getContactBodyPairs
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物理形状の分割線や接触点などを現在の座標変換で描画します。
		/// @param options 描画する範囲と項目、画面上の線幅など
		/// @remark 範囲の省略時は描画先から可視範囲を求めます。範囲は候補の絞り込みに使い、形状は切り抜きません。
		/// @remark 範囲の幅や高さが正でない場合や、座標変換の逆行列が存在しない場合は描画しません。
		void drawDebug(const P2DebugDrawOptions& options = {}) const;

		/// @brief ID から接触の詳細を取得します。
		/// @param id 接触の ID
		/// @return 現在の接触情報。失効した ID や別のワールドの ID の場合は `none`
		[[nodiscard]]
		Optional<P2Contact> getContact(P2ContactID id) const;

		/// @brief ワールド全体で現在接触している固体の物体対を取得します。
		/// @return 生成番号の小さい物体を `a` とした ID の組。複数の部品や接触点があっても各組は 1 回だけ現れ、配列内の順序は未指定です。
		/// @remark 通知の設定にかかわらず、休眠中の接触や予測接触を含みます。センサーの重なりは含みません。
		/// @remark 位置や角度を変更した直後は、次の `step()` まで変更前の接触が残ることがあります。
		/// @remark `for (const auto& [a, b] : world.getContactBodyPairs())` で各組の物体 ID を取り出せます。
		/// @see P2BodyRef::isTouching(), P2BodyRef::getContactBodyIDs()
		[[nodiscard]]
		Array<P2BodyIDPair> getContactBodyPairs() const;

		/// @brief `getContactBodyPairs()` の結果を既存の配列に格納します。
		/// @param dst 接触している物体 ID の組で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		std::span<const P2BodyIDPair> getContactBodyPairs(Array<P2BodyIDPair>& dst SIV3D_LIFETIMEBOUND) const;

		////////////////////////////////////////////////////////////////
		//
		//	pick / findNearest / overlapPoint / overlapAABB / hasOverlap / overlapShape
		//
		////////////////////////////////////////////////////////////////

		/// @brief 指定した点を含む形状を 1 つ選びます。
		/// @param point 世界座標の点（cm）
		/// @param filter 検索条件
		/// @return 条件に合う子形状の情報。見つからない場合は `none`
		/// @remark 線分と折れ線は対象外です。複数の候補がある場合の選択順は未指定です。
		/// 描画順などで選びたい場合は `overlapPoint()` で候補を取得してください。
		[[nodiscard]]
		Optional<P2ShapeInfo> pick(Vec2 point, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した点から最も近い形状を 1 つ探します。
		/// @param point 世界座標の点（cm）
		/// @param maxDistance 検索距離の上限（cm、0 以上）
		/// @param filter 検索条件
		/// @return 上限以内で最も近い子形状の情報、最近点、距離。見つからない場合は `none`
		/// @remark 形状の内部では距離は 0 です。線分や片面の折れ線も両側から検索できます。等距離の場合の選択順は未指定です。
		/// `world.findNearest(cursor, 12)` でカーソルから 12 cm 以内の細い線や小さな物体も選べます。
		/// @throws Error maxDistance が負の場合
		/// @see pick()
		[[nodiscard]]
		Optional<P2NearestHit> findNearest(Vec2 point, double maxDistance, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した点を含む形状を検索します。
		/// @param point 世界座標の点（cm）
		/// @param filter 検索条件
		/// @return 点を含む子形状の一覧（順不同）。線分と折れ線は対象外です。
		[[nodiscard]]
		Array<P2ShapeInfo> overlapPoint(Vec2 point, const P2QueryFilter& filter = {}) const;

		/// @brief 指定した点を含む形状を順不同で配列に出力します。
		/// @param point 世界座標の点（cm）
		/// @param dst 検索結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @see overlapPoint(Vec2, const P2QueryFilter&)
		std::span<const P2ShapeInfo> overlapPoint(Vec2 point, Array<P2ShapeInfo>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 指定した点を含む形状を順不同で列挙します。
		/// @param point 世界座標の点（cm）
		/// @param f 子形状ごとに呼び出す関数。`false` を返すと列挙を終了します。
		/// @param filter 検索条件
		/// @see overlapPoint(Vec2, const P2QueryFilter&)
		void forEachPointOverlap(Vec2 point, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief 軸に平行な長方形と重なる可能性がある形状を検索します。
		/// @param bounds 世界座標の長方形（cm）。幅や高さが 0 でも検索できます。
		/// @param filter 検索条件
		/// @return 候補となる子形状の一覧（順不同）
		/// @remark 余白を持つ境界ボックスで検索します。形状との重なりを調べるには `overlapShape()` を使います。
		/// @throws Error 幅または高さが負の場合
		[[nodiscard]]
		Array<P2ShapeInfo> overlapAABB(const RectF& bounds, const P2QueryFilter& filter = {}) const;

		/// @brief 長方形と重なる可能性がある形状を順不同で配列に出力します。
		/// @param bounds 世界座標の長方形（cm）。幅や高さが 0 でも検索できます。
		/// @param dst 検索結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 幅または高さが負の場合。この場合、dst は空になります。
		/// @see overlapAABB(const RectF&, const P2QueryFilter&)
		std::span<const P2ShapeInfo> overlapAABB(const RectF& bounds, Array<P2ShapeInfo>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 長方形と重なる可能性がある形状を順不同で列挙します。
		/// @param bounds 世界座標の長方形（cm）。幅や高さが 0 でも検索できます。
		/// @param f 子形状ごとに呼び出す関数。`false` を返すと列挙を終了します。
		/// @param filter 検索条件
		/// @throws Error 幅または高さが負の場合
		/// @see overlapAABB(const RectF&, const P2QueryFilter&)
		void forEachAABBOverlap(const RectF& bounds, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で円と重なる形状があるかを調べます。
		/// @param circle 世界座標の円（cm）
		/// @param filter 検索条件
		/// @return 条件に合う形状が 1 つでもあれば true。`overlapShape()` と同じく、わずかな隙間がある場合も含みます。
		/// @throws Error 半径が正でない場合
		[[nodiscard]]
		bool hasOverlap(const Circle& circle, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で凸形状と重なる形状があるかを調べます。
		/// @param shape 世界座標の凸形状（cm）
		/// @param filter 検索条件
		/// @return `overlapShape(shape, filter)` の結果が空でなければ true
		/// @throws Error 検索形状が不正な場合
		[[nodiscard]]
		bool hasOverlap(const P2QueryShape& shape, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で円と重なる形状を検索します。
		/// @param circle 世界座標の円（cm）
		/// @param filter 検索条件
		/// @return 重なる子形状の一覧（順不同）。わずかな隙間がある場合も含みます。
		/// @throws Error 半径が正でない場合
		[[nodiscard]]
		Array<P2ShapeInfo> overlapShape(const Circle& circle, const P2QueryFilter& filter = {}) const;

		/// @brief 現在の位置で凸形状と重なる形状を検索します。
		/// @param shape 世界座標の凸形状（cm）
		/// @param filter 検索条件
		/// @return 重なる子形状の一覧（順不同）。わずかな隙間がある場合も含みます。
		/// @throws Error 検索形状が不正な場合
		[[nodiscard]]
		Array<P2ShapeInfo> overlapShape(const P2QueryShape& shape, const P2QueryFilter& filter = {}) const;

		/// @brief 円と重なる形状を順不同で配列に出力します。
		/// @param circle 世界座標の円（cm）
		/// @param dst 検索結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 半径が正でない場合
		/// @see overlapShape(const Circle&, const P2QueryFilter&)
		std::span<const P2ShapeInfo> overlapShape(const Circle& circle, Array<P2ShapeInfo>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状と重なる形状を順不同で配列に出力します。
		/// @param shape 世界座標の凸形状（cm）
		/// @param dst 検索結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 検索形状が不正な場合
		/// @see overlapShape(const P2QueryShape&, const P2QueryFilter&)
		std::span<const P2ShapeInfo> overlapShape(const P2QueryShape& shape, Array<P2ShapeInfo>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 円と重なる形状を順不同で列挙します。
		/// @param circle 世界座標の円（cm）
		/// @param f 子形状ごとに呼び出す関数。`false` を返すと列挙を終了します。
		/// @param filter 検索条件
		/// @throws Error 半径が正でない場合
		/// @see overlapShape(const Circle&, const P2QueryFilter&)
		void forEachOverlap(const Circle& circle, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状と重なる形状を順不同で列挙します。
		/// @param shape 世界座標の凸形状（cm）
		/// @param f 子形状ごとに呼び出す関数。`false` を返すと列挙を終了します。
		/// @param filter 検索条件
		/// @throws Error 検索形状が不正な場合
		/// @see overlapShape(const P2QueryShape&, const P2QueryFilter&)
		void forEachOverlap(const P2QueryShape& shape, FunctionRef<bool(const P2ShapeInfo&)> f, const P2QueryFilter& filter = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	overlapBodies
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円と重なる物体を検索します。
		/// @param circle 世界座標の円（cm）
		/// @param filter 検索条件
		/// @return 重なる物体への非所有参照の配列（順不同）。複数の部品が重なっても各物体は 1 回だけ現れます。
		/// @remark `for (auto& body : world.overlapBodies(area)) { body.applyForce({ 0, -500 }); }` のように検索後に物体を操作できます。
		/// 結果を保持している間に物体が破棄されると、その参照は無効になります。
		/// @throws Error 半径が正でない場合
		/// @see overlapShape()
		[[nodiscard]]
		Array<P2BodyRef> overlapBodies(const Circle& circle, const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状と重なる物体を検索します。
		/// @param shape 世界座標の凸形状（cm）
		/// @param filter 検索条件
		/// @return 重複のない物体への非所有参照の配列（順不同）
		/// @throws Error 検索形状が不正な場合
		/// @see overlapBodies(const Circle&, const P2QueryFilter&)
		[[nodiscard]]
		Array<P2BodyRef> overlapBodies(const P2QueryShape& shape, const P2QueryFilter& filter = {}) const;

		/// @brief 円と重なる物体を 1 体ずつ配列に出力します。
		/// @param circle 世界座標の円（cm）
		/// @param dst 検索結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 半径が正でない場合
		/// @see overlapBodies(const Circle&, const P2QueryFilter&)
		std::span<P2BodyRef> overlapBodies(const Circle& circle, Array<P2BodyRef>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状と重なる物体を 1 体ずつ配列に出力します。
		/// @param shape 世界座標の凸形状（cm）
		/// @param dst 検索結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 検索形状が不正な場合
		/// @see overlapBodies(const P2QueryShape&, const P2QueryFilter&)
		std::span<P2BodyRef> overlapBodies(const P2QueryShape& shape, Array<P2BodyRef>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	raycast / raycastAll / forEachRaycastHit
		//
		////////////////////////////////////////////////////////////////

		/// @brief レイが最初に衝突する位置と形状を調べます。
		/// @param ray 世界座標のレイ（始点の単位は cm）
		/// @param maxDistance 始点から調べる最大距離（cm、0 以上の有限値）
		/// @param filter 検索条件
		/// @return 最も近い衝突の情報。衝突しない場合や最大距離が 0 の場合は `none`
		/// @remark 距離 0 の衝突は無視します。始点を含む子形状の出口は検出しませんが、同じ部品の別の子形状には当たることがあります。
		/// @throws Error maxDistance が負の場合
		[[nodiscard]]
		Optional<P2RaycastHit> raycast(const Ray2D& ray, double maxDistance, const P2QueryFilter& filter = {}) const;

		/// @brief レイが衝突するすべての形状を調べます。
		/// @param ray 世界座標のレイ（始点の単位は cm）
		/// @param maxDistance 始点から調べる最大距離（cm、0 以上の有限値）
		/// @param filter 検索条件
		/// @return 衝突結果の一覧（順不同）。最大距離が 0 の場合は空です。
		/// @throws Error maxDistance が負の場合
		/// @see raycast()
		[[nodiscard]]
		Array<P2RaycastHit> raycastAll(const Ray2D& ray, double maxDistance, const P2QueryFilter& filter = {}) const;

		/// @brief レイのすべての衝突結果を順不同で配列に出力します。
		/// @param ray 世界座標のレイ（始点の単位は cm）
		/// @param maxDistance 始点から調べる最大距離（cm、0 以上の有限値）
		/// @param dst 衝突結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error maxDistance が負の場合。この場合、dst は空になります。
		/// @see raycast()
		std::span<const P2RaycastHit> raycastAll(const Ray2D& ray, double maxDistance, Array<P2RaycastHit>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief レイが衝突する形状を順不同で列挙します。
		/// @param ray 世界座標のレイ（始点の単位は cm）
		/// @param maxDistance 始点から調べる最大距離（cm、0 以上の有限値）
		/// @param f 衝突ごとに探索の継続、範囲の短縮、終了を選ぶ関数
		/// @param filter 検索条件
		/// @throws Error maxDistance が負の場合
		/// @see raycast()
		void forEachRaycastHit(const Ray2D& ray, double maxDistance, FunctionRef<P2CastAction(const P2RaycastHit&)> f,
			const P2QueryFilter& filter = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	shapeCast / shapeCastAll / forEachShapeCastHit
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在のワールド内で円を直線移動させたときの最初の衝突を調べます。
		/// @param circle 開始位置の円（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param filter 検索条件
		/// @return 最も近い衝突の情報。衝突しない場合は `none`
		/// @remark 初めから重なっていると距離が 0 になることがあります。始点や終点での重なりの確認には `overlapShape()` を使います。
		/// @throws Error 半径が正でない場合
		[[nodiscard]]
		Optional<P2ShapeCastHit> shapeCast(const Circle& circle, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 現在のワールド内で凸形状を直線移動させたときの最初の衝突を調べます。
		/// @param shape 開始位置の凸形状（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param filter 検索条件
		/// @return 最も近い衝突の情報。衝突しない場合は `none`
		/// @remark 初めから重なっていると距離が 0 になることがあります。始点や終点での重なりの確認には `overlapShape()` を使います。
		/// @throws Error 検索形状が不正な場合
		[[nodiscard]]
		Optional<P2ShapeCastHit> shapeCast(const P2QueryShape& shape, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 円の直線移動で衝突するすべての形状を調べます。
		/// @param circle 開始位置の円（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param filter 検索条件
		/// @return 衝突結果の一覧（順不同）
		/// @throws Error 半径が正でない場合
		/// @see shapeCast(const Circle&, Vec2, const P2QueryFilter&)
		[[nodiscard]]
		Array<P2ShapeCastHit> shapeCastAll(const Circle& circle, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状の直線移動で衝突するすべての形状を調べます。
		/// @param shape 開始位置の凸形状（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param filter 検索条件
		/// @return 衝突結果の一覧（順不同）
		/// @throws Error 検索形状が不正な場合
		/// @see shapeCast(const P2QueryShape&, Vec2, const P2QueryFilter&)
		[[nodiscard]]
		Array<P2ShapeCastHit> shapeCastAll(const P2QueryShape& shape, Vec2 translation, const P2QueryFilter& filter = {}) const;

		/// @brief 円の直線移動によるすべての衝突結果を順不同で配列に出力します。
		/// @param circle 開始位置の円（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param dst 衝突結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 半径が正でない場合
		/// @see shapeCast(const Circle&, Vec2, const P2QueryFilter&)
		std::span<const P2ShapeCastHit> shapeCastAll(const Circle& circle, Vec2 translation, Array<P2ShapeCastHit>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状の直線移動によるすべての衝突結果を順不同で配列に出力します。
		/// @param shape 開始位置の凸形状（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param dst 衝突結果で上書きする配列
		/// @param filter 検索条件
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @throws Error 検索形状が不正な場合
		/// @see shapeCast(const P2QueryShape&, Vec2, const P2QueryFilter&)
		std::span<const P2ShapeCastHit> shapeCastAll(const P2QueryShape& shape, Vec2 translation, Array<P2ShapeCastHit>& dst SIV3D_LIFETIMEBOUND,
			const P2QueryFilter& filter = {}) const;

		/// @brief 円の直線移動で衝突する形状を順不同で列挙します。
		/// @param circle 開始位置の円（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param f 衝突ごとに探索の継続、範囲の短縮、終了を選ぶ関数
		/// @param filter 検索条件
		/// @throws Error 半径が正でない場合
		/// @see shapeCast(const Circle&, Vec2, const P2QueryFilter&)
		void forEachShapeCastHit(const Circle& circle, Vec2 translation, FunctionRef<P2CastAction(const P2ShapeCastHit&)> f,
			const P2QueryFilter& filter = {}) const;

		/// @brief 凸形状の直線移動で衝突する形状を順不同で列挙します。
		/// @param shape 開始位置の凸形状（世界座標、cm）
		/// @param translation 終点までの移動ベクトル（cm）
		/// @param f 衝突ごとに探索の継続、範囲の短縮、終了を選ぶ関数
		/// @param filter 検索条件
		/// @throws Error 検索形状が不正な場合
		/// @see shapeCast(const P2QueryShape&, Vec2, const P2QueryFilter&)
		void forEachShapeCastHit(const P2QueryShape& shape, Vec2 translation, FunctionRef<P2CastAction(const P2ShapeCastHit&)> f,
			const P2QueryFilter& filter = {}) const;

		////////////////////////////////////////////////////////////////
		//
		//	setContactRule / setCustomFilter
		//
		////////////////////////////////////////////////////////////////

		/// @brief 接触に応答するかどうかを決める関数を、最初の更新前に登録します。
		/// @param rule `const P2ContactContext&` を受け取り、衝突に応答する場合に `true` を返す関数
		/// @remark 関数はコピー可能で、const オブジェクトから `noexcept` で呼び出せる必要があります。
		/// @remark `P2BodyDef::useContactRule` を有効にした動的物体の固体部品が対象です。通常の接触と連続衝突で呼ばれます。
		/// @remark 休眠中の物体で判定の結果を変えたい場合は、先に物体を起こしてください。
		/// @remark 関数はワールドが保持し、並列に実行することがあります。物理 API の呼び出しや外部状態の変更はできません。
		/// @remark 参照で取り込んだ変数は判定が終わるまで有効に保ってください。引数への参照は判定関数の呼び出し中だけ有効です。
		/// @remark 例えば、降下中だけプレイヤーと床の接触を無効にするには、両者の ID を登録時に保存します。
		/// @code
		/// bool dropping = false;
		/// P2World world;
		/// const auto floor = world.createStaticRect(RectF{ 100, 300, 600, 20 });
		/// auto player = world.createBody({ .type = P2Dynamic, .pos = { 400, 100 }, .useContactRule = true }, Circle{ 20 });
		/// world.setContactRule([&dropping, a = player.id(), b = floor.id()](const P2ContactContext& c) noexcept
		/// {
		///     return !(dropping && c.isPair(a, b));
		/// });
		/// @endcode
		/// `step()` の前に `dropping = true; player.setAwake(true);` を実行し、物体が床を抜けたら `dropping` を false に戻します。
		/// @throws Error ヌル関数ポインタを渡した場合、または最初の更新後に登録した場合
		/// @see setCustomFilter(), P2BodyDef::useContactRule
		template <class F> requires detail::P2Callback<F, P2ContactContext>
		void setContactRule(F&& rule);

		/// @brief 衝突候補を絞り込む関数を最初の更新前に登録します。
		/// @param filter `const P2FilterContext&` を受け取り、判定を続ける場合に `true` を返す関数
		/// @remark 少なくとも片側で `P2ShapeDef::enableCustomFiltering` を有効にした候補が対象です。
		/// @remark 既存の固体の接触は再評価されません。関数の型や寿命、実行時の制約は `setContactRule()` と同じです。
		/// @throws Error ヌル関数ポインタを渡した場合、または最初の更新後に登録した場合
		/// @see setContactRule()
		template <class F> requires detail::P2Callback<F, P2FilterContext>
		void setCustomFilter(F&& filter);

		////////////////////////////////////////////////////////////////
		//
		//	create… (種別を指定して作成)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円から物体を作成します。
		/// @param type 物体の種類
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCircle(P2BodyType type, Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円から物体を作成します。
		/// @param type 物体の種類
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCircle(P2BodyType type, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCircle(P2BodyType type, Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCircleSensor(P2BodyType type, Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCircleSensor(P2BodyType type, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCircleSensor(P2BodyType type, Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 正方形から物体を作成します。
		/// @param type 物体の種類
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRect(P2BodyType type, Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形から物体を作成します。
		/// @param type 物体の種類
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRect(P2BodyType type, Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形から物体を作成します。
		/// @param type 物体の種類
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRect(P2BodyType type, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRect(P2BodyType type, Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 正方形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRectSensor(P2BodyType type, Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRectSensor(P2BodyType type, Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRectSensor(P2BodyType type, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRectSensor(P2BodyType type, Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief カプセルから物体を作成します。
		/// @param type 物体の種類
		/// @param capsule 世界座標のカプセル
		/// @param def 部品の設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCapsule(P2BodyType type, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルから物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCapsule(P2BodyType type, Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param capsule 世界座標のカプセル
		/// @param def センサーの設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCapsuleSensor(P2BodyType type, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createCapsuleSensor(P2BodyType type, Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から物体を作成します。
		/// @param type 物体の種類
		/// @param rect 世界座標の角丸長方形
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRoundRect(P2BodyType type, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRoundRect(P2BodyType type, Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param rect 世界座標の角丸長方形
		/// @param def センサーの設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRoundRectSensor(P2BodyType type, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createRoundRectSensor(P2BodyType type, Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 三角形から物体を作成します。
		/// @param type 物体の種類
		/// @param triangle 世界座標の三角形
		/// @param def 部品の設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createTriangle(P2BodyType type, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createTriangle(P2BodyType type, Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param triangle 世界座標の三角形
		/// @param def センサーの設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createTriangleSensor(P2BodyType type, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createTriangleSensor(P2BodyType type, Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 四角形から物体を作成します。
		/// @param type 物体の種類
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createQuad(P2BodyType type, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createQuad(P2BodyType type, Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createQuadSensor(P2BodyType type, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createQuadSensor(P2BodyType type, Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 両面の線分から物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param line 世界座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 線分の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createLine(P2BodyType type, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分から物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param origin 物体の原点の世界座標（cm）
		/// @param line 局所座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createLine(P2BodyType type, Vec2 origin, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとする物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param line 世界座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 線分の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createLineSensor(P2BodyType type, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとする物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param origin 物体の原点の世界座標（cm）
		/// @param line 局所座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createLineSensor(P2BodyType type, Vec2 origin, const Line& line, const P2ShapeDef& def = {});

		/// @brief 折れ線から物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param chain 世界座標の折れ線。片面の折れ線は静的物体だけに使えます。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 世界座標の (0, 0)を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createChain(P2BodyType type, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線から物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param origin 物体の原点の世界座標（cm）
		/// @param chain 局所座標の折れ線。片面の折れ線は静的物体だけに使えます。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createChain(P2BodyType type, Vec2 origin, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線をセンサーとする物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param chain 世界座標の折れ線。両面の折れ線を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 世界座標の (0, 0)を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createChainSensor(P2BodyType type, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線をセンサーとする物体を作成します。
		/// @param type 物体の種類（`P2Static` または `P2Kinematic`）
		/// @param origin 物体の原点の世界座標（cm）
		/// @param chain 局所座標の折れ線。両面の折れ線を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createChainSensor(P2BodyType type, Vec2 origin, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 多角形から物体を作成します。
		/// @param type 物体の種類
		/// @param polygon 世界座標の多角形
		/// @param def 部品の設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createPolygon(P2BodyType type, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createPolygon(P2BodyType type, Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param polygon 世界座標の多角形
		/// @param def センサーの設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createPolygonSensor(P2BodyType type, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createPolygonSensor(P2BodyType type, Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から物体を作成します。
		/// @param type 物体の種類
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createMultiPolygon(P2BodyType type, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createMultiPolygon(P2BodyType type, Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def センサーの設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createMultiPolygonSensor(P2BodyType type, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形をセンサーとする物体を作成します。
		/// @param type 物体の種類
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createMultiPolygonSensor(P2BodyType type, Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	createStatic… (静的物体)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円から静的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCircle(Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円から静的物体を作成します。
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCircle(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCircle(Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする静的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCircleSensor(Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする静的物体を作成します。
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCircleSensor(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCircleSensor(Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 正方形から静的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRect(Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形から静的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRect(Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形から静的物体を作成します。
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRect(const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRect(Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 正方形をセンサーとする静的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRectSensor(Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする静的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRectSensor(Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする静的物体を作成します。
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRectSensor(const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRectSensor(Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief カプセルから静的物体を作成します。
		/// @param capsule 世界座標のカプセル
		/// @param def 部品の設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCapsule(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルから静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCapsule(Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとする静的物体を作成します。
		/// @param capsule 世界座標のカプセル
		/// @param def センサーの設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCapsuleSensor(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticCapsuleSensor(Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から静的物体を作成します。
		/// @param rect 世界座標の角丸長方形
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRoundRect(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRoundRect(Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとする静的物体を作成します。
		/// @param rect 世界座標の角丸長方形
		/// @param def センサーの設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRoundRectSensor(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticRoundRectSensor(Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 三角形から静的物体を作成します。
		/// @param triangle 世界座標の三角形
		/// @param def 部品の設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticTriangle(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticTriangle(Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとする静的物体を作成します。
		/// @param triangle 世界座標の三角形
		/// @param def センサーの設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticTriangleSensor(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticTriangleSensor(Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 四角形から静的物体を作成します。
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticQuad(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticQuad(Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとする静的物体を作成します。
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticQuadSensor(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticQuadSensor(Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 両面の線分から静的物体を作成します。
		/// @param line 世界座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 線分の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticLine(const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param line 局所座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticLine(Vec2 origin, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとする静的物体を作成します。
		/// @param line 世界座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 線分の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticLineSensor(const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param line 局所座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticLineSensor(Vec2 origin, const Line& line, const P2ShapeDef& def = {});

		/// @brief 折れ線から静的物体を作成します。
		/// @param chain 世界座標の折れ線
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 世界座標の (0, 0)を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticChain(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param chain 局所座標の折れ線
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticChain(Vec2 origin, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線をセンサーとする静的物体を作成します。
		/// @param chain 世界座標の折れ線。両面の折れ線を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 世界座標の (0, 0)を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticChainSensor(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param chain 局所座標の折れ線。両面の折れ線を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticChainSensor(Vec2 origin, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 多角形から静的物体を作成します。
		/// @param polygon 世界座標の多角形
		/// @param def 部品の設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticPolygon(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticPolygon(Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形をセンサーとする静的物体を作成します。
		/// @param polygon 世界座標の多角形
		/// @param def センサーの設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticPolygonSensor(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticPolygonSensor(Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から静的物体を作成します。
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticMultiPolygon(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticMultiPolygon(Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形をセンサーとする静的物体を作成します。
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def センサーの設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticMultiPolygonSensor(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形をセンサーとする静的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createStaticMultiPolygonSensor(Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	createKinematic… (運動学的物体)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円から運動学的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCircle(Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円から運動学的物体を作成します。
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCircle(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCircle(Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする運動学的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCircleSensor(Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする運動学的物体を作成します。
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCircleSensor(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCircleSensor(Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 正方形から運動学的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRect(Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形から運動学的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRect(Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形から運動学的物体を作成します。
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRect(const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRect(Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 正方形をセンサーとする運動学的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRectSensor(Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする運動学的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def センサーの設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRectSensor(Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする運動学的物体を作成します。
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRectSensor(const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRectSensor(Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief カプセルから運動学的物体を作成します。
		/// @param capsule 世界座標のカプセル
		/// @param def 部品の設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCapsule(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルから運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCapsule(Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとする運動学的物体を作成します。
		/// @param capsule 世界座標のカプセル
		/// @param def センサーの設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCapsuleSensor(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicCapsuleSensor(Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から運動学的物体を作成します。
		/// @param rect 世界座標の角丸長方形
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRoundRect(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRoundRect(Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとする運動学的物体を作成します。
		/// @param rect 世界座標の角丸長方形
		/// @param def センサーの設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRoundRectSensor(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicRoundRectSensor(Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 三角形から運動学的物体を作成します。
		/// @param triangle 世界座標の三角形
		/// @param def 部品の設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicTriangle(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicTriangle(Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとする運動学的物体を作成します。
		/// @param triangle 世界座標の三角形
		/// @param def センサーの設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicTriangleSensor(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicTriangleSensor(Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 四角形から運動学的物体を作成します。
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicQuad(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicQuad(Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとする運動学的物体を作成します。
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicQuadSensor(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicQuadSensor(Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 両面の線分から運動学的物体を作成します。
		/// @param line 世界座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 線分の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicLine(const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param line 局所座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicLine(Vec2 origin, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとする運動学的物体を作成します。
		/// @param line 世界座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 線分の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicLineSensor(const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param line 局所座標の両面の線分。長さは 0.5 cm を超える値を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicLineSensor(Vec2 origin, const Line& line, const P2ShapeDef& def = {});

		/// @brief 折れ線から運動学的物体を作成します。
		/// @param chain 世界座標の折れ線。両面の折れ線を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 世界座標の (0, 0)を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicChain(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param chain 局所座標の折れ線。両面の折れ線を指定します。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicChain(Vec2 origin, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線をセンサーとする運動学的物体を作成します。
		/// @param chain 世界座標の折れ線。両面の折れ線を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 世界座標の (0, 0)を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicChainSensor(const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param chain 局所座標の折れ線。両面の折れ線を指定します。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicChainSensor(Vec2 origin, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 多角形から運動学的物体を作成します。
		/// @param polygon 世界座標の多角形
		/// @param def 部品の設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicPolygon(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicPolygon(Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形をセンサーとする運動学的物体を作成します。
		/// @param polygon 世界座標の多角形
		/// @param def センサーの設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicPolygonSensor(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicPolygonSensor(Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から運動学的物体を作成します。
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicMultiPolygon(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicMultiPolygon(Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形をセンサーとする運動学的物体を作成します。
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def センサーの設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicMultiPolygonSensor(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形をセンサーとする運動学的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def センサーの設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createKinematicMultiPolygonSensor(Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	createDynamic… (動的物体)
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円から動的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicCircle(Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円から動的物体を作成します。
		/// @param circle 世界座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return 円の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicCircle(const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicCircle(Vec2 origin, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 正方形から動的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicRect(Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形から動的物体を作成します。
		/// @param center 中心の世界座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def 部品の設定
		/// @return `center` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicRect(Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形から動的物体を作成します。
		/// @param rect 世界座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicRect(const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicRect(Vec2 origin, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief カプセルから動的物体を作成します。
		/// @param capsule 世界座標のカプセル
		/// @param def 部品の設定
		/// @return 中心線の中点を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicCapsule(const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルから動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param capsule 局所座標のカプセル
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicCapsule(Vec2 origin, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から動的物体を作成します。
		/// @param rect 世界座標の角丸長方形
		/// @param def 部品の設定
		/// @return 長方形の中心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicRoundRect(const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param rect 局所座標の角丸長方形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicRoundRect(Vec2 origin, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 三角形から動的物体を作成します。
		/// @param triangle 世界座標の三角形
		/// @param def 部品の設定
		/// @return 三角形の重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicTriangle(const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param triangle 局所座標の三角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicTriangle(Vec2 origin, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 四角形から動的物体を作成します。
		/// @param quad 世界座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return 面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicQuad(const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param quad 局所座標の四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicQuad(Vec2 origin, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 多角形から動的物体を作成します。
		/// @param polygon 世界座標の多角形
		/// @param def 部品の設定
		/// @return 穴を除いた面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicPolygon(const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygon 局所座標の多角形
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicPolygon(Vec2 origin, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から動的物体を作成します。
		/// @param polygons 世界座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return 穴を除いた全体の面積重心を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicMultiPolygon(const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形から動的物体を作成します。
		/// @param origin 物体の原点の世界座標（cm）
		/// @param polygons 局所座標の複数の多角形。まとめて 1 つの部品として扱います。
		/// @param def 部品の設定
		/// @return `origin` を原点とする物体の所有ハンドル
		[[nodiscard]]
		P2Body createDynamicMultiPolygon(Vec2 origin, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	createBody
		//
		////////////////////////////////////////////////////////////////

		/// @brief 部品のない静的物体または運動学的物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @return 作成した物体の所有ハンドル
		/// @throws Error 動的物体を指定した場合、または設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body);

		/// @brief 複数の部品を一括で取り付け、重心が確定してから初速度を設定します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param parts 局所座標で指定した部品定義の列。追加順に `shape(index)` で参照できます。
		/// @return 作成した物体の所有ハンドル
		/// @throws Error 形状や設定が不正、または動的物体の総質量が正でない場合。物体は作成されません。
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, std::span<const P2BodyPartDef> parts);

		/// @brief 部品のリストを指定して物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param parts 局所座標で指定した部品定義のリスト
		/// @return 作成した物体の所有ハンドル
		/// @see createBody(const P2BodyDef&, std::span<const P2BodyPartDef>)
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, std::initializer_list<P2BodyPartDef> parts);

		/// @brief 円を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param circle 局所座標の円（cm）。半径は正の値を指定します。
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @throws Error 半径が正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Circle& circle, const P2ShapeDef& shape = {});

		/// @brief 長方形を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param rect 局所座標の長方形（cm）。幅と高さは正の値を指定します。
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @throws Error 幅または高さが正でない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const RectF& rect, const P2ShapeDef& shape = {});

		/// @brief カプセルを 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param capsule 局所座標のカプセル（cm）。半径は正の値、中心線の長さは 0 cm または 0.5 cm より大きい値を指定します。
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @throws Error 半径や中心線の長さが不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const P2Capsule& capsule, const P2ShapeDef& shape = {});

		/// @brief 角丸長方形を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param rect 局所座標の角丸長方形（cm）。半径は 0 以上で、短辺の半分を上限として扱います。
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @remark 半径が上限に達する場合、幅と高さが等しいか、両者の差が 0.5 cm を超える必要があります。
		/// @remark 角丸の質量と慣性は近似値です。上限では円またはカプセルとして計算するため、値が不連続になることがあります。
		/// @throws Error 寸法が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const RoundRect& rect, const P2ShapeDef& shape = {});

		/// @brief 三角形を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param triangle 局所座標の三角形（cm）
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @throws Error 三角形が退化しているか、薄すぎる場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Triangle& triangle, const P2ShapeDef& shape = {});

		/// @brief 四角形を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param quad 局所座標の四角形（cm）
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @remark 凹四角形は分割して 1 つの部品として扱います。
		/// @throws Error 四角形が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Quad& quad, const P2ShapeDef& shape = {});

		/// @brief 両面の線分を持つ静的物体または運動学的物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param line 局所座標の線分（cm）。長さは 0.5 cm を超える値を指定します。
		/// @param shape 部品の設定。密度は省略するか 0 を指定します。
		/// @return 作成した物体の所有ハンドル
		/// @remark 質量を持たないため、動的物体には質量のある部品と組み合わせて取り付けます。
		/// @throws Error 動的物体を指定した場合、または形状や設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Line& line, const P2ShapeDef& shape = {});

		/// @brief 折れ線を持つ静的物体または運動学的物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param chain 局所座標の折れ線（cm）
		/// @param shape 部品の設定。密度は省略するか 0 を指定します。
		/// @return 作成した物体の所有ハンドル
		/// @remark 片面の折れ線は静的物体の固体部品にのみ使用できます。
		/// @remark 両面の折れ線を動的物体に取り付けるには、質量のある部品と組み合わせます。
		/// @throws Error 動的物体を指定した場合、または形状や設定が不正な場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const P2Chain& chain, const P2ShapeDef& shape = {});

		/// @brief 多角形を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param polygon 局所座標の多角形（cm）
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @remark 物体の原点は `body.pos` に置きます。面積重心への移動は行いません。
		/// @throws Error 多角形を準備できない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const Polygon& polygon, const P2ShapeDef& shape = {});

		/// @brief 複数の多角形を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param polygons 局所座標の複数の多角形（cm）
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @remark 物体の原点は `body.pos` に置きます。面積重心への移動は行いません。
		/// @throws Error 多角形を準備できない場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const MultiPolygon& polygons, const P2ShapeDef& shape = {});

		/// @brief 準備済みの形状を 1 つの部品とする物体を作成します。
		/// @param body 物体の種類や初期姿勢などの設定
		/// @param prepared 局所座標の準備済みの形状（cm）
		/// @param shape 部品の設定
		/// @return 作成した物体の所有ハンドル
		/// @remark 同じ形状を複数の物体で共有できます。作成後に prepared を破棄しても物体は残ります。
		/// @throws Error 移動済みの形状を指定した場合
		[[nodiscard]]
		P2Body createBody(const P2BodyDef& body, const P2PreparedShape& prepared, const P2ShapeDef& shape = {});

		////////////////////////////////////////////////////////////////
		//
		//	Joints
		//
		////////////////////////////////////////////////////////////////

		/// @brief 共通の支点を中心に 2 物体が回転できるように接続します。初期の相対角を 0 とします。
		/// @param a 接続する物体 A
		/// @param b 接続する物体 B
		/// @param anchor 支点（世界座標、cm）
		/// @param settings 接続した物体同士の衝突の設定
		/// @return 作成したジョイントの所有ハンドル
		[[nodiscard]]
		P2PivotJoint createPivotJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, const P2JointSettings& settings = {});

		/// @brief 接続点間の距離を作成時の長さに固定します。
		/// @param a 接続する物体 A
		/// @param b 接続する物体 B
		/// @param anchorA A 側の接続点（世界座標、cm）
		/// @param anchorB B 側の接続点（世界座標、cm）
		/// @param settings 接続した物体同士の衝突の設定
		/// @return 作成したジョイントの所有ハンドル
		/// @remark 作成後にばねや長さの制限を設定できます。
		/// @throws Error 接続点間の距離が 0.5 cm 未満の場合
		[[nodiscard]]
		P2DistanceJoint createDistanceJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchorA, Vec2 anchorB,
			const P2JointSettings& settings = {});

		/// @brief 接続点間の距離に上限を設けるロープを作成します。
		/// @param a 接続する物体 A
		/// @param b 接続する物体 B
		/// @param anchorA A 側の接続点（世界座標、cm）
		/// @param anchorB B 側の接続点（世界座標、cm）
		/// @param maxLength ロープの長さ（cm）
		/// @param settings 接続した物体同士の衝突の設定
		/// @return 長さの制限を有効にした距離ジョイントの所有ハンドル
		/// @remark 接続点間の距離の下限は 0.5 cm です。
		/// @throws Error maxLength が 0.5 cm 以下の場合
		/// @see createDistanceJoint()
		[[nodiscard]]
		P2DistanceJoint createRopeJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchorA, Vec2 anchorB, double maxLength,
			const P2JointSettings& settings = {});

		/// @brief 相対角を保って B を A の軸に沿って動かせるように接続します。
		/// @param a 軸を持つ物体 A
		/// @param b 軸に沿って動く物体 B
		/// @param anchor 両端の接続点の初期位置（世界座標、cm）
		/// @param axis B の移動の正方向（世界座標）。正規化は不要です。
		/// @param settings 接続した物体同士の衝突の設定
		/// @return 作成したジョイントの所有ハンドル
		/// @throws Error 軸がゼロベクトルの場合
		[[nodiscard]]
		P2SliderJoint createSliderJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, Vec2 axis,
			const P2JointSettings& settings = {});

		/// @brief B の回転と A の軸に沿った移動を許す車輪を作成します。
		/// @param a 車体となる物体 A
		/// @param b 車輪となる物体 B
		/// @param anchor 車軸の初期位置（世界座標、cm）
		/// @param axis サスペンションの正方向（世界座標）。下向きは `Vec2{ 0, 1 }` です。
		/// @param settings 接続した物体同士の衝突の設定
		/// @return 作成したジョイントの所有ハンドル
		/// @throws Error 軸がゼロベクトルの場合
		[[nodiscard]]
		P2WheelJoint createWheelJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, Vec2 axis,
			const P2JointSettings& settings = {});

		/// @brief 接続点の相対速度や姿勢を制御するモーターを作成します。
		/// @param a 接続する物体 A
		/// @param b 接続する物体 B
		/// @param anchor 両端の接続点の初期位置（世界座標、cm）
		/// @param settings 速度とばねの設定
		/// @return 作成したジョイントの所有ハンドル
		/// @throws Error 設定が不正な場合や、すべての駆動が無効な場合
		[[nodiscard]]
		P2MotorJoint createMotorJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, const P2MotorJointSettings& settings);

		/// @brief 2 物体の現在の相対位置と角度を保つように接続します。
		/// @param a 接続する物体 A
		/// @param b 接続する物体 B
		/// @param anchor 溶接する点（世界座標、cm）
		/// @param settings 接続した物体同士の衝突の設定
		/// @return 作成したジョイントの所有ハンドル
		[[nodiscard]]
		P2WeldJoint createWeldJoint(const P2BodyRef& a, const P2BodyRef& b, Vec2 anchor, const P2JointSettings& settings = {});

		/// @brief 動的物体の指定した点を掴みます。
		/// @param body 掴む物体
		/// @param anchor 掴む点（世界座標、cm）
		/// @param settings 追従に使うばねや力の上限の設定
		/// @return `setTarget()` で目標位置を変更できるドラッグジョイントの所有ハンドル
		/// @throws Error このワールドの動的物体でない場合、または設定が不正な場合
		[[nodiscard]]
		P2DragJoint createDragJoint(const P2BodyRef& body, Vec2 anchor, const P2DragJointSettings& settings = {});

		/// @brief ID で指定した動的物体を掴みます。
		/// @param body 掴む物体の ID
		/// @param anchor 掴む点（世界座標、cm）
		/// @param settings 追従に使うばねや力の上限の設定
		/// @return ドラッグジョイントの所有ハンドル
		/// @remark `pick()` で動的物体を選んだ場合は `world.createDragJoint(hit->body, point)` で掴めます。
		/// @throws Error このワールドの動的物体を指す ID でない場合、または設定が不正な場合
		[[nodiscard]]
		P2DragJoint createDragJoint(P2BodyID body, Vec2 anchor, const P2DragJointSettings& settings = {});

	private:

		std::shared_ptr<detail::P2WorldDetail> m_detail;

		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		template <class Shape>
		std::span<P2BodyRef> overlapBodiesImpl(const Shape& shape, Array<P2BodyRef>& dst, const P2QueryFilter& filter) const;

		void registerContactRule(std::function<bool(const P2ContactContext&)> rule);
		void registerCustomFilter(std::function<bool(const P2FilterContext&)> filter);
	};
}

# include "detail/P2World.ipp"
# include "detail/P2WorldCreate.ipp"
