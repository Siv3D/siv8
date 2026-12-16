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
# include "../Hertz.hpp"
# include "../PointsAndVectors.hpp"

namespace s3d
{
	namespace detail
	{
		struct P2WorldDetail;

		inline constexpr Hertz P2DefaultFrequency = 120_Hz;
		inline constexpr int32 P2DefaultMaxSteps = 8;
	}

	/// @brief 両側の係数と材質 ID から非負の係数を返す関数。並列に呼ばれることがあります。
	/// @remark 引数は順に A の係数、A の材質 ID、B の係数、B の材質 ID です。ワールドの参照や変更はできません。
	using P2MixingFunction = float (*)(float, uint64, float, uint64) noexcept;

	/// @brief 同じ規模のワールドを再び作るときのメモリ予約の目安
	/// @remark 既定値は予約なしです。取得元の物体やワールドを保持せず、破棄後も使用できます。
	/// @see P2World::getCapacityHint()
	struct P2WorldCapacity
	{
		/// @brief 2 つの設定のすべての予約量が一致するかを調べます。
		friend bool operator ==(const P2WorldCapacity&, const P2WorldCapacity&) = default;

	private:

		friend class P2World;
		friend struct detail::P2WorldDetail;

		int32 m_staticShapes = 0;
		int32 m_dynamicShapes = 0;
		int32 m_staticBodies = 0;
		int32 m_dynamicBodies = 0;
		int32 m_contacts = 0;
		int32 m_arenaBytes = 0;

		size_t m_bodies = 0;
		size_t m_parts = 0;
		size_t m_children = 0;
		size_t m_composites = 0;
		size_t m_joints = 0;
		size_t m_targets = 0;
		size_t m_contactBegins = 0;
		size_t m_contactEnds = 0;
		size_t m_sensorBegins = 0;
		size_t m_sensorEnds = 0;
		size_t m_hits = 0;
	};

	/// @brief 物理ワールドの生成設定
	/// @remark 既定では 1 回の P2World::step() で 1/120 秒進め、その間を 2 分割します。
	/// 例えば `P2World world{ { .frequency = 60_Hz, .subSteps = 4 } };` で 1/60 秒ずつ進め、その間を 4 分割できます。
	/// `subSteps` を増やすと 1 回の更新内で拘束をより細かく解きます。入力を反映したり通知を受け取ったりする回数は変わりません。
	/// @see P2World::makeClock(), P2World::step()
	struct P2WorldSettings
	{
		/// @brief 重力加速度（cm/s²）
		Vec2 gravity{ 0, 980 };

		/// @brief 物理更新の周波数（1 ～ 1,000,000,000 Hz の整数。既定は 120 Hz）
		/// @remark 小数部分のある値を指定するとワールド生成時に Error を送出します。
		Hertz frequency = detail::P2DefaultFrequency;

		/// @brief 1 回の物理更新を分割する回数（1 以上）
		int32 subSteps = 2;

		/// @brief 呼び出し元を含めた計算スレッド数（1 ～ 32）
		int32 workerCount = 1;

		/// @brief 両側の部品で `P2Surface::restitutionThreshold` を省略したときの反発の閾値（cm/s、0 以上）
		double restitutionThreshold = 100.0;

		/// @brief 衝撃を通知する接近速度の閾値（cm/s、0 以上）
		double hitEventThreshold = 100.0;

		/// @brief 静止した物体の休眠を許可します。
		bool enableSleep = true;

		/// @brief 高速で移動する物体のすり抜けを抑える連続衝突判定を有効にします。
		bool enableContinuous = true;

		/// @brief 省略時は両側の摩擦係数の幾何平均を使います。
		P2MixingFunction mixFriction = nullptr;

		/// @brief 省略時は両側の反発係数の大きいほうを使います。
		P2MixingFunction mixRestitution = nullptr;

		/// @brief ワールド作成時に物体や接触、通知などの領域を予約します。必要に応じて自動で拡張されます。
		P2WorldCapacity capacity{};
	};
}
