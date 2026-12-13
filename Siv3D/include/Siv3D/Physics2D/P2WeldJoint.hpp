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

namespace s3d
{
	/// @brief 2 つの物体の接続点を一致させ、作成時の相対角を保つ溶接ジョイント
	/// @remark 並進と回転のそれぞれに、ばねによる柔らかさを設定できます。既定では両方を固定します。
	/// @see P2World::createWeldJoint()
	class [[nodiscard]]
	P2WeldJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2WeldJoint() noexcept = default;

		/// @brief 接続点のずれに対するばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で固定に戻します。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		/// @return `*this`
		P2WeldJoint& setLinearSpring(Hertz frequency, double dampingRatio = 1.0) & SIV3D_LIFETIMEBOUND;

		/// @brief 接続点のずれに対するばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で固定に戻します。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		/// @return 設定後のジョイント
		P2WeldJoint setLinearSpring(Hertz frequency, double dampingRatio = 1.0) &&;

		/// @brief 相対角のずれに対するばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で固定に戻します。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		/// @return `*this`
		P2WeldJoint& setAngularSpring(Hertz frequency, double dampingRatio = 1.0) & SIV3D_LIFETIMEBOUND;

		/// @brief 相対角のずれに対するばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で固定に戻します。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		/// @return 設定後のジョイント
		P2WeldJoint setAngularSpring(Hertz frequency, double dampingRatio = 1.0) &&;

		/// @brief 並進ばねの周波数（Hz）を返します。固定時は 0 です。
		[[nodiscard]]
		Hertz getLinearSpringFrequency() const;

		/// @brief 並進ばねの減衰比を返します。
		[[nodiscard]]
		double getLinearSpringDampingRatio() const;

		/// @brief 回転ばねの周波数（Hz）を返します。固定時は 0 です。
		[[nodiscard]]
		Hertz getAngularSpringFrequency() const;

		/// @brief 回転ばねの減衰比を返します。
		[[nodiscard]]
		double getAngularSpringDampingRatio() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}

# include "detail/P2WeldJoint.ipp"
