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
# include "P2Contact.hpp"
# include "../FunctionRef.hpp"
# include <span>

namespace s3d
{
	namespace detail
	{
		struct P2WorldDetail;
	}

	/// @brief 接触の開始または終了
	/// @remark 終了時には片方または両方がすでに破棄されている場合があります。
	struct P2ContactEvent : P2FilterContext
	{
		/// @brief 接触の ID
		P2ContactID contactID;
	};

	/// @brief 衝撃の通知。1 回の物理更新で子形状の対ごとに最大 1 件
	/// @remark 複数の部品や分割された形状が同時に衝突すると、同じ物体対でも複数の通知が届くことがあります。
	/// @see P2EventMask::Hit, P2WorldSettings::hitEventThreshold
	struct P2HitEvent : P2ContactPair
	{
		/// @brief 接触の ID
		P2ContactID contactID;

		/// @brief 法線方向に力積が発生した接触点のうち、接近速度が最大の点の推定位置（世界座標、cm）
		Vec2 point{ 0, 0 };

		/// @brief `point` での衝突前の法線方向の接近速度（cm/s）
		/// @remark 例えば `Math::Saturate(hit.approachSpeed / 800.0)` を衝突音の音量に使えます。
		double approachSpeed = 0.0;

		/// @brief 今回の物理更新でこの形状対の全接触点に加わった法線方向の総力積（kg·cm/s）
		/// @remark 全サブステップと反発を含みます。質量や跳ね返りを考慮したダメージ計算に使えます。
		/// 通知の記録時に接触がすでに失効していた場合は 0 です。
		/// @see P2ContactPoint::totalNormalImpulse
		double totalNormalImpulse = 0.0;
	};

	/// @brief センサーが形状の検出を開始または終了したことを示す通知
	/// @remark 通知は子形状の組ごとに発生します。物体ごとの進入・退出には P2SensorTracker を使えます。
	/// @remark センサー同士は方向別に通知されます。高速通過も検出されることがあります。
	/// @remark 検出終了の通知を受け取ったときには、センサーや相手がすでに破棄されていることがあります。
	struct P2SensorEvent
	{
		/// @brief 検出したセンサー
		P2ShapeInfo sensor;

		/// @brief 検出された形状
		P2ShapeInfo visitor;
	};

	/// @brief 物理更新による物体の移動や休眠の通知
	/// @remark 物体の位置を直接変更した操作は通知されません。
	struct P2MoveEvent
	{
		/// @brief 物体の ID
		P2BodyID body{};

		/// @brief 更新後の物体原点（世界座標、cm）
		Vec2 pos{ 0, 0 };

		/// @brief 更新後の角度（rad）
		double angle = 0.0;

		/// @brief 今回の更新で休眠したか
		bool fellAsleep = false;
	};

	/// @brief 1 回の物理更新で発生した通知の読み取り専用ビュー
	/// @remark 接触・衝撃の通知は、いずれかの部品の `P2ShapeDef::events` に `P2EventMask::Contact`、`P2EventMask::Hit` を指定して有効にします。
	/// センサーの通知には、両側の `P2ShapeDef::enableSensorEvents` を有効にします（既定で有効）。
	/// @remark ビューと取得した範囲は、次の `step()`、`clear()`、ワールドの移動・破棄まで有効です。
	/// @remark `forEach` はその場で関数を呼び出します。関数内で物体を追加・破棄しても記録は変わりません。列挙中の再更新と `clear()` はできません。
	/// @remark `forEach` の途中でワールドを破棄した場合、進行中の列挙が終わるまで解放を延期します。
	///
	/// @par 通知の絞り込み
	/// P2Body、P2BodyRef、P2ShapeRef またはその ID を渡すと、条件に合う通知を元の順で列挙できます。
	/// 接触・衝撃は A と B の順序を問いません。センサーは検出する側を先に指定します。
	/// ID は範囲を取得するときに記録します。破棄した物体の終了通知には、破棄前に保存した ID を使えます。
	/// @remark `if (events.contactBegins(ball, floor))` は該当する通知が 1 件でもあれば成立します。
	/// `for (const auto& hit : events.hits(ball))` は子形状ごとの衝撃をすべて列挙します。
	/// 絞り込みは配列を作らず、一致する通知まで順に探します。多数の物体を処理するときは全件を一度に列挙できます。
	///
	/// @par ボールが受けた衝撃を調べる
	/// @code
	/// P2World world;
	/// const auto floor = world.createStaticRect(RectF{ 0, 300, 800, 20 });
	/// const auto ball = world.createDynamicCircle({ 400, 100 }, 20, { .events = P2EventMask::Hit });
	/// for (int32 i = 0; i < 120; ++i)
	/// {
	///     const auto events = world.step();
	///     for (const auto& hit : events.hits(ball))
	///     {
	///         Print << hit.otherBody(ball) << U"  " << hit.approachSpeed << U" cm/s  " << hit.totalNormalImpulse << U" kg·cm/s";
	///     }
	/// }
	/// @endcode
	/// @see P2HitEvent, P2WorldSettings::hitEventThreshold
	class P2StepEvents
	{
	public:

		/// @brief 接触の開始通知を返します。
		/// @return 接触を開始した形状の対
		[[nodiscard]]
		std::span<const P2ContactEvent> contactBegins() const noexcept;

		/// @brief 指定した対象が関わる接触開始通知を返します。
		/// @param target 物体、部品またはその ID
		/// @return どちらかの側が一致する通知の範囲
		template <detail::P2EventTarget Target>
		[[nodiscard]]
		auto contactBegins(const Target& target) const noexcept;

		/// @brief 指定した組の接触開始通知を返します。
		/// @param first 物体、部品またはその ID
		/// @param second もう一方の物体、部品またはその ID
		/// @return 両側が順不同で一致する通知の範囲
		template <detail::P2EventTarget First, detail::P2EventTarget Second>
		[[nodiscard]]
		auto contactBegins(const First& first, const Second& second) const noexcept;

		/// @brief 接触の終了通知を返します。
		/// @return 離れた場合や、破棄・フィルター変更などで接触が消えた場合の形状の対
		[[nodiscard]]
		std::span<const P2ContactEvent> contactEnds() const noexcept;

		/// @brief 指定した対象が関わる接触終了通知を返します。
		/// @param target 物体、部品またはその ID
		/// @return どちらかの側が一致する通知の範囲
		template <detail::P2EventTarget Target>
		[[nodiscard]]
		auto contactEnds(const Target& target) const noexcept;

		/// @brief 指定した組の接触終了通知を返します。
		/// @param first 物体、部品またはその ID
		/// @param second もう一方の物体、部品またはその ID
		/// @return 両側が順不同で一致する通知の範囲
		template <detail::P2EventTarget First, detail::P2EventTarget Second>
		[[nodiscard]]
		auto contactEnds(const First& first, const Second& second) const noexcept;

		/// @brief 衝撃の通知を返します。
		/// @return 接近速度が閾値を超え、法線方向に力積が発生した衝撃
		/// @remark 少なくとも片側の部品に `{ .events = P2EventMask::Hit }` を指定します。力積の大きさにかかわらず、接近速度が閾値以下の接触は含みません。
		[[nodiscard]]
		std::span<const P2HitEvent> hits() const noexcept;

		/// @brief 指定した対象が関わる衝撃通知を返します。
		/// @param target 物体、部品またはその ID
		/// @return どちらかの側が一致する通知の範囲
		template <detail::P2EventTarget Target>
		[[nodiscard]]
		auto hits(const Target& target) const noexcept;

		/// @brief 指定した組の衝撃通知を返します。
		/// @param first 物体、部品またはその ID
		/// @param second もう一方の物体、部品またはその ID
		/// @return 両側が順不同で一致する通知の範囲
		template <detail::P2EventTarget First, detail::P2EventTarget Second>
		[[nodiscard]]
		auto hits(const First& first, const Second& second) const noexcept;

		/// @brief センサーの検出開始通知を返します。
		/// @return 検出を開始したセンサーと相手の対
		[[nodiscard]]
		std::span<const P2SensorEvent> sensorBegins() const noexcept;

		/// @brief 指定したセンサーの検出開始通知を返します。
		/// @param sensor センサーを持つ物体、センサー部品またはその ID
		/// @return センサー側が一致する通知の範囲
		template <detail::P2EventTarget Target>
		[[nodiscard]]
		auto sensorBegins(const Target& sensor) const noexcept;

		/// @brief 指定したセンサーと相手の検出開始通知を返します。
		/// @param sensor センサーを持つ物体、センサー部品またはその ID
		/// @param visitor 検出される物体、部品またはその ID
		/// @return 検出の向きも含めて一致する通知の範囲
		template <detail::P2EventTarget First, detail::P2EventTarget Second>
		[[nodiscard]]
		auto sensorBegins(const First& sensor, const Second& visitor) const noexcept;

		/// @brief センサーの検出終了通知を返します。
		/// @return 検出を終了したセンサーと相手の対
		[[nodiscard]]
		std::span<const P2SensorEvent> sensorEnds() const noexcept;

		/// @brief 指定したセンサーの検出終了通知を返します。
		/// @param sensor センサーを持つ物体、センサー部品またはその ID
		/// @return センサー側が一致する通知の範囲
		template <detail::P2EventTarget Target>
		[[nodiscard]]
		auto sensorEnds(const Target& sensor) const noexcept;

		/// @brief 指定したセンサーと相手の検出終了通知を返します。
		/// @param sensor センサーを持つ物体、センサー部品またはその ID
		/// @param visitor 検出される物体、部品またはその ID
		/// @return 検出の向きも含めて一致する通知の範囲
		template <detail::P2EventTarget First, detail::P2EventTarget Second>
		[[nodiscard]]
		auto sensorEnds(const First& sensor, const Second& visitor) const noexcept;

		/// @brief 接触の開始通知を列挙します。
		/// @param f 各通知を受け取る関数
		void forEachContactBegin(FunctionRef<void(const P2ContactEvent&)> f) const;

		/// @brief 接触の終了通知を列挙します。
		/// @param f 各通知を受け取る関数
		void forEachContactEnd(FunctionRef<void(const P2ContactEvent&)> f) const;

		/// @brief 衝撃の通知を列挙します。
		/// @param f 各通知を受け取る関数
		void forEachHit(FunctionRef<void(const P2HitEvent&)> f) const;

		/// @brief センサーの検出開始通知を列挙します。
		/// @param f 各通知を受け取る関数
		void forEachSensorBegin(FunctionRef<void(const P2SensorEvent&)> f) const;

		/// @brief センサーの検出終了通知を列挙します。
		/// @param f 各通知を受け取る関数
		void forEachSensorEnd(FunctionRef<void(const P2SensorEvent&)> f) const;

	private:

		friend class P2World;
		friend struct detail::P2WorldDetail;

		explicit P2StepEvents(detail::P2WorldDetail& world) noexcept;

		detail::P2WorldDetail* m_world;
	};
}

# include "detail/P2Events.ipp"
