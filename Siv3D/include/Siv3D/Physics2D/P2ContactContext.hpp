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
# include "../PointsAndVectors.hpp"
# include <concepts>

namespace s3d
{
	class P2Body;
	class P2BodyRef;
	class P2ShapeRef;

	namespace detail
	{
		template <class T>
		concept P2EventTarget = (std::same_as<T, P2BodyID> || std::same_as<T, P2ShapeID>
			|| std::same_as<T, P2Body> || std::same_as<T, P2BodyRef> || std::same_as<T, P2ShapeRef>);
	}

	/// @brief 2 物体の ID の組
	/// @remark `P2World::getContactBodyPairs()` と `P2FilterContext::bodyPair()` は、生成番号が小さい方を `a` にします。
	struct P2BodyIDPair
	{
		/// @brief 物体 A の ID
		P2BodyID a;

		/// @brief 物体 B の ID
		P2BodyID b;

		/// @brief 2 物体の ID を生成番号順に並べた組を作ります。
		/// @param first 物体の ID
		/// @param second 同じワールドのもう一方の物体の ID
		/// @return 生成番号が小さい方を `a` にした組
		/// @remark 物体の指定順にかかわらず、同じ組をハッシュマップのキーとして使えます。
		[[nodiscard]]
		static constexpr P2BodyIDPair Ordered(P2BodyID first, P2BodyID second) noexcept;

		/// @brief 指定した 2 物体の組かを順不同で調べます。
		/// @param first 物体の ID
		/// @param second もう一方の物体の ID
		/// @return 指定した組なら true
		[[nodiscard]]
		bool isPair(P2BodyID first, P2BodyID second) const noexcept;

		/// @brief 指定した物体から見た相手の物体 ID を返します。
		/// @param body A または B の物体 ID
		/// @return もう一方の物体 ID。どちらの物体でもない場合は `P2BodyID{}`
		[[nodiscard]]
		P2BodyID otherBody(P2BodyID body) const noexcept;

		/// @brief 物体の ID が順序も含めて等しいかを調べます。
		friend bool operator ==(const P2BodyIDPair&, const P2BodyIDPair&) noexcept = default;
	};

	/// @brief 衝突の判定や通知で扱う 2 つの形状
	/// @remark A と B の順序は固定されません。物体・部品の指定には P2Body、P2BodyRef、P2ShapeRef またはその ID を使えます。
	/// 判定関数では、物理更新前に取得した ID を使ってください。
	/// @see P2World::setCustomFilter()
	struct P2FilterContext
	{
		/// @brief 形状 A
		P2ShapeInfo a;

		/// @brief 形状 B
		P2ShapeInfo b;

		/// @brief どちらかの部品が指定したタグを持つかを調べます。
		/// @param tag 部品のタグ（0 を含む）
		/// @return 少なくとも一方のタグが一致する場合は true
		[[nodiscard]]
		constexpr bool hasTag(uint64 tag) const noexcept;

		/// @brief 2 つの部品のタグが指定した組に一致するかを順不同で調べます。
		/// @param first 部品のタグ
		/// @param second もう一方の部品のタグ
		/// @return 一致する場合は true。同じタグを 2 回指定したときは、両方がそのタグを持つ場合のみ true
		[[nodiscard]]
		constexpr bool isTagPair(uint64 first, uint64 second) const noexcept;

		/// @brief 物体の ID を生成番号順に並べた組を返します。
		/// @return 物体の破棄後も通知に記録された ID から得られる組
		/// @remark `totals[hit.bodyPair()] += hit.totalNormalImpulse;` で同じ物体の組への衝撃を集計できます。
		/// @see P2BodyIDPair::Ordered()
		[[nodiscard]]
		constexpr P2BodyIDPair bodyPair() const noexcept;

		/// @brief 指定した組かを順不同で調べます。
		/// @param first 物体、部品またはその ID
		/// @param second もう一方の物体、部品またはその ID
		/// @return 両側が 1 つずつ一致すれば true
		/// @remark `event.isPair(player, belt)` のように物体と部品を組み合わせて指定できます。
		template <detail::P2EventTarget First = P2BodyID, detail::P2EventTarget Second = P2BodyID>
		[[nodiscard]]
		constexpr bool isPair(const First& first, const Second& second) const noexcept;

		/// @brief 指定した物体や部品から見た相手の情報を返します。
		/// @param target 物体、部品またはその ID
		/// @return 相手の物体 ID、部品 ID、子形状の番号とタグ。どちら側にも一致しない場合は `none`
		/// @remark `if (const auto other = hit.other(player))` の中で `other->tag` を調べられます。
		template <detail::P2EventTarget Target>
		[[nodiscard]]
		constexpr Optional<P2ShapeInfo> other(const Target& target) const noexcept;

		/// @brief 指定した物体や部品から見た相手の物体 ID を返します。
		/// @param target 物体、部品またはその ID
		/// @return 相手の物体 ID。どちら側にも一致しない場合は `P2BodyID{}`
		/// @remark 終了通知でも `event.otherBody(player)` で破棄済みの相手の ID を取得できます。
		template <detail::P2EventTarget Target = P2BodyID>
		[[nodiscard]]
		constexpr P2BodyID otherBody(const Target& target) const noexcept;
	};

	/// @brief 接触する形状の対と法線
	struct P2ContactPair : P2FilterContext
	{
		/// @brief A から B に向かう法線。向きが定まらない場合はゼロベクトル
		Vec2 normal{ 0, 0 };

		/// @brief 指定した物体や部品から相手へ向かう法線を返します。
		/// @param target 物体、部品またはその ID
		/// @return 指定した側からの法線。どちら側にも一致しない場合はゼロベクトル
		template <detail::P2EventTarget Target = P2BodyID>
		[[nodiscard]]
		constexpr Vec2 normalFrom(const Target& target) const noexcept;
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

/// @brief 物体 ID の組のハッシュ関数
template <>
struct std::hash<s3d::P2BodyIDPair>
{
	/// @brief 物体 ID の組からハッシュ値を計算します。
	/// @param pair 物体 ID の組
	/// @return ハッシュ値
	[[nodiscard]]
	size_t operator ()(const s3d::P2BodyIDPair& pair) const noexcept
	{
		return s3d::Hash(pair);
	}
};

# include "detail/P2ContactContext.ipp"
