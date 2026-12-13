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
# include "P2ShapeInfo.hpp"
# include "../Optional.hpp"
# include "../PointVector.hpp"

namespace s3d
{
	/// @brief 衝突候補のフィルターに渡される 2 つの形状
	/// @remark A と B の順序は固定されません。
	/// @see P2World::setCustomFilter()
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

		/// @brief 指定した物体から見た相手の物体 ID を返します。
		/// @param body A または B の物体 ID
		/// @return もう一方の物体 ID。どちらの物体でもない場合は `P2BodyID{}`
		/// @remark 終了通知でも `event.otherBody(player.id())` で破棄済みの相手の ID を取得できます。
		[[nodiscard]]
		P2BodyID otherBody(P2BodyID body) const noexcept;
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
	/// @see P2World::setContactRule()
	struct P2ContactContext : P2ContactPair
	{
		/// @brief 連続衝突判定での衝突候補位置（世界座標、cm）。通常の接触判定では `none`
		Optional<Vec2> continuousPoint;

		/// @brief 連続衝突判定かを返します。
		/// @return 移動経路上の衝突候補を判定している場合は true
		[[nodiscard]]
		bool isContinuous() const noexcept;
	};
}
