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
# include "P2JointBase.hpp"
# include "../Optional.hpp"

namespace s3d
{
	/// @brief ドラッグの追従設定
	struct P2DragJointSettings
	{
		/// @brief 正のばね周波数（Hz）
		Hertz frequency = 7.5_Hz;

		/// @brief 減衰比。0 以上で、1 が臨界減衰です。
		double dampingRatio = 1.0;

		/// @brief 正の最大ばね力（kg·cm/s²）。省略時は作成時の質量 × 12,000 cm/s² です。
		Optional<double> maxForce;
	};

	/// @brief 動的物体の掴んだ点を目標に追従させるジョイント
	/// @remark 目標は変更するまで維持します。`reset()` や物体の破棄により支点も消えます。
	/// @remark 例えば掴める動的物体の部品だけに `.filter = { .category = 4 }` を指定します。
	/// `if (const auto hit = world.findNearest(cursor, 12, { .mask = 4 }))` で見つかったら、
	/// `drag = world.createDragJoint(hit->body, hit->point);` で最寄りの点を掴み、`drag.setTarget(cursor)` でカーソルに追従させます。
	/// @see P2World::createDragJoint(), P2World::findNearest()
	class [[nodiscard]]
	P2DragJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2DragJoint() noexcept = default;

		/// @brief ドラッグの目標を設定します。変更時に掴んだ物体を起こします。
		/// @param target 目標の世界座標（cm）
		/// @return `*this`
		P2DragJoint& setTarget(Vec2 target) & SIV3D_LIFETIMEBOUND;

		/// @brief ドラッグの目標を設定します。変更時に掴んだ物体を起こします。
		/// @param target 目標の世界座標（cm）
		/// @return 設定後のジョイント
		P2DragJoint setTarget(Vec2 target) &&;

		/// @brief 最後に指定した目標の世界座標（cm）を返します。初期値は掴んだ点です。
		[[nodiscard]]
		Vec2 getTarget() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}

# include "detail/P2DragJoint.ipp"
