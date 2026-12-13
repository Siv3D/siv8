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
	/// @see P2Event::Hit, P2WorldSettings::hitEventThreshold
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
	/// @remark ビューと取得した範囲は、次の `step()`、`clear()`、ワールドの移動・破棄まで有効です。
	/// @remark `forEach` の関数はその場で呼ばれます。物体を追加・破棄しても記録は変わりません。列挙中の再更新と `clear()` はできません。
	/// @remark `forEach` の途中でワールドを破棄した場合、進行中の列挙が終わるまで解放を延期します。
	class P2StepEvents
	{
	public:

		/// @brief 接触の開始通知を返します。
		/// @return 接触を開始した形状の対
		[[nodiscard]]
		std::span<const P2ContactEvent> contactBegins() const noexcept;

		/// @brief 接触の終了通知を返します。
		/// @return 離れた場合や、破棄・フィルター変更などで接触が消えた場合の形状の対
		[[nodiscard]]
		std::span<const P2ContactEvent> contactEnds() const noexcept;

		/// @brief 衝撃の通知を返します。
		/// @return 接近速度が閾値を超え、法線方向に力積が発生した衝撃
		/// @remark 少なくとも片側の部品に `{ .events = P2Event::Hit }` を指定します。力積の大きさにかかわらず、接近速度が閾値以下の接触は含みません。
		[[nodiscard]]
		std::span<const P2HitEvent> hits() const noexcept;

		/// @brief センサーの検出開始通知を返します。
		/// @return 検出を開始したセンサーと相手の対
		[[nodiscard]]
		std::span<const P2SensorEvent> sensorBegins() const noexcept;

		/// @brief センサーの検出終了通知を返します。
		/// @return 検出を終了したセンサーと相手の対
		[[nodiscard]]
		std::span<const P2SensorEvent> sensorEnds() const noexcept;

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
