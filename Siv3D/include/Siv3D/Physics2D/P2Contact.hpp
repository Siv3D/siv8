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
# include "P2ContactContext.hpp"
# include <array>
# include <span>

namespace s3d
{
	/// @brief 接触している 2 物体の ID
	/// @remark `P2World::getContactBodyPairs()` の結果では、生成番号が小さい方が `a` です。
	struct P2BodyIDPair
	{
		/// @brief 物体 A の ID
		P2BodyID a;

		/// @brief 物体 B の ID
		P2BodyID b;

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

		/// @brief 有効な接触点だけを取得します。
		/// @return `points` の先頭 `pointCount` 個を参照する範囲。この接触情報の変更・破棄まで有効です。
		/// @remark `for (const auto& p : contact.getPoints())` で有効な接触点を 1 つずつ調べられます。
		[[nodiscard]]
		constexpr std::span<const P2ContactPoint> getPoints() const& noexcept SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトからの借用を禁止します。
		std::span<const P2ContactPoint> getPoints() const&& = delete;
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

# include "detail/P2Contact.ipp"
