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
# include <array>
# include <span>
# include <Siv3D/FunctionRef.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/PointVector.hpp>
# include "P2Types.hpp"

namespace s3d
{
	namespace detail
	{
		struct P2WorldDetail;
		struct P2EventCodec;
	}

	/// @brief 接触を識別する非所有 ID
	/// @remark 同じ形状の対でも、接触が作り直されると ID は変わります。詳細の取得には `P2World::getContact()` を使います。
	struct P2ContactID
	{
		friend bool operator ==(const P2ContactID&, const P2ContactID&) noexcept = default;

	private:

		friend struct detail::P2EventCodec;
		friend struct std::hash<P2ContactID>;

		uint64 m_world = 0;

		uint32 m_values[3]{};
	};

	/// @brief 判定や通知の対象となった形状の情報
	struct P2ShapeInfo
	{
		/// @brief 物体の ID
		P2BodyID body{};

		/// @brief 物体を構成する部品の ID
		P2ShapeID shape{};

		/// @brief 部品内の子形状の番号（0 から）
		uint32 child = 0;

		/// @brief 部品に設定したタグ
		uint64 tag = 0;
	};

	/// @brief 衝突候補のフィルターに渡される 2 つの形状
	/// @remark A と B の順序は固定されません。
	struct P2FilterContext
	{
		/// @brief 形状 A
		P2ShapeInfo a;

		/// @brief 形状 B
		P2ShapeInfo b;

		/// @brief 指定した 2 物体の組かを順不同で調べます。
		/// @param first 物体の ID
		/// @param second もう一方の物体の ID
		/// @return 指定した組なら true
		[[nodiscard]]
		bool isPair(P2BodyID first, P2BodyID second) const noexcept;
	};

	/// @brief 接触する形状の対と法線
	struct P2ContactPair : P2FilterContext
	{
		/// @brief A から B に向かう法線。向きが定まらない場合はゼロベクトル
		Vec2 normal{ 0, 0 };

		/// @brief 指定した物体から相手へ向かう法線を返します。
		/// @param body 物体の ID
		/// @return 指定した側からの法線。どちらの物体でもない場合はゼロベクトル
		[[nodiscard]]
		Vec2 normalFrom(P2BodyID body) const noexcept;
	};

	/// @brief 衝突応答の判定関数に渡される情報
	struct P2ContactContext : P2ContactPair
	{
		/// @brief 連続衝突判定での衝突候補位置（世界座標、cm）。通常の接触判定では `none`
		Optional<Vec2> continuousPoint;

		/// @brief 連続衝突判定かを返します。
		/// @return 移動経路上の衝突候補を判定している場合は true
		[[nodiscard]]
		bool isContinuous() const noexcept;
	};

	/// @brief 接触の開始または終了
	/// @remark 終了時には片方または両方がすでに破棄されている場合があります。
	struct P2ContactEvent : P2FilterContext
	{
		/// @brief 接触の ID
		P2ContactID contactID;
	};

	/// @brief 衝撃の通知。1 回の物理更新で接触ごとに最大 1 件
	struct P2HitEvent : P2ContactPair
	{
		/// @brief 接触の ID
		P2ContactID contactID;

		/// @brief 衝撃位置の推定値（世界座標、cm）
		Vec2 point{ 0, 0 };

		/// @brief 衝突前の接近速度（cm/s）
		double approachSpeed = 0.0;
	};

	/// @brief センサーが形状の検出を開始または終了したことを示す通知
	/// @remark センサー同士は方向別に通知されます。高速通過も検出されることがあります。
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

	/// @brief 固体同士の接触点
	struct P2ContactPoint
	{
		/// @brief 接触位置の推定値（世界座標、cm）
		Vec2 point{ 0, 0 };

		/// @brief 面の間隔（cm）。負ならめり込み。予測接触などでは正になる場合があります。
		double separation = 0.0;

		/// @brief 法線方向の力積（kg·cm/s）
		double normalImpulse = 0.0;

		/// @brief 摩擦による接線方向の力積（kg·cm/s）
		double tangentImpulse = 0.0;

		/// @brief 初期推定、全サブステップ、反発を含む法線方向の総力積（kg·cm/s）
		double totalNormalImpulse = 0.0;

		/// @brief この接触内で接触点を識別する値
		uint16 id = 0;

		/// @brief 前回の更新から接触点が継続しているか
		bool persisted = false;
	};

	/// @brief 接触の詳細
	/// @remark 休眠中も以前の結果が残ります。新しい衝撃の検出には `P2StepEvents::hits()` を使います。
	struct P2Contact : P2ContactPair
	{
		/// @brief 接触の ID
		P2ContactID contactID;

		/// @brief 接触点。先頭の `pointCount` 個が有効
		std::array<P2ContactPoint, 2> points{};

		/// @brief 有効な接触点の数（0 ～ 2）。接触終了後も ID が有効で点数が 0 の場合があります。
		int32 pointCount = 0;

		/// @brief 転がり抵抗による角力積（kg·cm²/s）
		double rollingImpulse = 0.0;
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

template <>
struct std::hash<s3d::P2ContactID>
{
	[[nodiscard]]
	size_t operator ()(const s3d::P2ContactID& id) const noexcept
	{
		return s3d::MixHash(id.m_world, s3d::Hash(id.m_values));
	}
};
