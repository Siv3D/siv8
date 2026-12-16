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
# include "P2ShapeRef.hpp"
# include <span>

namespace s3d
{
	/// @brief 1 つのセンサーへの進入と退出を物体ごとに追跡します。
	/// @remark 同じ物体の別の部品や多角形の隣の分割片に検出が移っても、退出や再進入にはなりません。
	/// センサーや物体を所有しません。検出の扱いは P2ShapeRef::getOverlapBodyIDs() と同じです。
	/// @remark 各結果は物体の生成順です。取得した範囲は次の update()、追跡器の移動・代入・破棄まで有効です。
	/// @remark 物理更新を複数回行うフレームでも、各回の直後に update() すると途中の進入・退出も追跡できます。
	/// @code
	/// P2World world;
	/// const auto zone = world.createStaticCircleSensor({ 400, 300 }, 80);
	/// const auto ball = world.createDynamicCircle({ 400, 250 }, 20);
	/// P2SensorTracker goal{ zone.shape() };
	///
	/// // 物理更新ごとに実行
	/// world.step();
	/// goal.update();
	/// for (const auto id : goal.entered())
	/// {
	///     Print << id << U" entered";
	/// }
	/// @endcode
	class P2SensorTracker
	{
	public:

		/// @brief センサーの直前の検出結果を初期状態にして追跡を始めます。
		/// @param sensor 追跡するセンサー部品
		/// @remark すでに検出されている物体は current() にだけ含まれます。
		/// @throws Error 部品が無効またはセンサー以外の場合
		[[nodiscard]]
		explicit P2SensorTracker(const P2ShapeRef& sensor);

		/// @brief 前回の追跡結果と最新の検出結果を比較して進入と退出を更新します。
		/// @remark `world.step()` のたびに呼びます。物理更新を飛ばすと途中の変化は取得できません。
		/// 同じ結果を再度取り込むと entered() と exited() は空になります。
		/// センサーが無効になった場合は追跡中の全物体が一度だけ退出します。
		void update();

		/// @brief 最後に取り込んだ検出結果を返します。
		/// @return 検出した物体の ID の範囲
		[[nodiscard]]
		std::span<const P2BodyID> current() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトからの借用を禁止します。
		std::span<const P2BodyID> current() const&& = delete;

		/// @brief 今回から検出された物体を返します。
		/// @return 進入した物体の ID の範囲
		[[nodiscard]]
		std::span<const P2BodyID> entered() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトからの借用を禁止します。
		std::span<const P2BodyID> entered() const&& = delete;

		/// @brief 今回から検出されなくなった物体を返します。
		/// @return 退出した物体の ID の範囲。破棄された物体の ID も含みます。
		[[nodiscard]]
		std::span<const P2BodyID> exited() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトからの借用を禁止します。
		std::span<const P2BodyID> exited() const&& = delete;

	private:

		P2ShapeRef m_sensor;
		uint64 m_lastUpdate = 0;
		Array<P2BodyID> m_current, m_next, m_entered, m_exited;
	};
}

# include "detail/P2SensorTracker.ipp"
