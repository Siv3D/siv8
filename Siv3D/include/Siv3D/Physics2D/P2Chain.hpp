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
# include "../LineString.hpp"
# include <memory>

namespace s3d
{
	namespace detail
	{
		struct P2ChainData;
		struct P2Geometry;
	}

	/// @brief 地形や境界に使う、面積と質量を持たない折れ線
	/// @remark `createStaticChain(chain)` には世界座標、`createStaticChain(origin, chain)` や P2World::createBody()、部品の追加には局所座標で頂点を指定します（cm）。
	/// @remark 開線は 2 点以上、閉線は 3 点以上とし、閉線の重複終点は取り除きます。
	/// @remark 単精度で各辺の長さが 0.5 cm を超えるようにします。片面では、隣り合わない頂点間の距離も 0.5 cm を超える必要があります。
	/// @remark 頂点列がこれらの条件を満たさない場合や、自己交差や折り返しがある場合、作成時に Error を送出します。
	/// @remark 各辺が入力順に 1 個の子形状になります。閉線の最後の子形状は終点と始点を結ぶ辺です。
	/// @see P2World::createStaticChain(), P2World::createBody(), P2BodyRef::addShape()
	class P2Chain
	{
	public:

		/// @brief 静的な地形用の片面の折れ線を作成します。左から右へ進む辺では上側が表です。
		/// @param points 頂点列
		/// @param closeRing 終点と始点を結ぶ場合は CloseRing::Yes
		/// @remark 隣の辺を考慮して継ぎ目での引っかかりを抑えます。開線では両端の辺を延長して補助点を決めます。
		/// @remark センサーにはできません。別の物体のセンサーからは検出できます。
		[[nodiscard]]
		static P2Chain OneSided(LineString points, CloseRing closeRing = CloseRing::No);

		/// @brief 前後の折れ線に滑らかにつながるよう、開線の補助点を指定して片面の折れ線を作成します。
		/// @param points 頂点列
		/// @param previous 始点の 1 つ前の頂点
		/// @param next 終点の 1 つ後の頂点
		/// @remark 補助点までの区間は衝突判定にも描画にも含めません。
		/// @throws Error 補助点と端点の距離が 0.5 cm 以下、または補助点への辺が折り返す場合
		[[nodiscard]]
		static P2Chain OneSided(LineString points, Vec2 previous, Vec2 next);

		/// @brief 両面から衝突する独立した線分の列を作成します。
		/// @param points 頂点列
		/// @param closeRing 終点と始点を結ぶ場合は CloseRing::Yes
		/// @remark センサーにも使えます。動的な物体に追加する場合は別に質量を持つ部品が必要です。
		[[nodiscard]]
		static P2Chain TwoSided(LineString points, CloseRing closeRing = CloseRing::No);

		/// @brief 衝突判定用の辺の数を返します。
		[[nodiscard]]
		size_t numChildren() const noexcept;

		/// @brief 片面の折れ線かを返します。
		[[nodiscard]]
		bool isOneSided() const noexcept;

		/// @brief 閉じた折れ線かを返します。
		[[nodiscard]]
		bool isClosed() const noexcept;

	private:

		friend struct detail::P2Geometry;

		explicit P2Chain(std::shared_ptr<const detail::P2ChainData> data) noexcept;

		std::shared_ptr<const detail::P2ChainData> m_data;
	};
}
