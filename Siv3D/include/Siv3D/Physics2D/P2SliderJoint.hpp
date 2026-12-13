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
	/// @brief 初期の相対角を保ったまま、軸に沿った移動を許すジョイント
	/// @remark 作成時の位置を基準に、物体 A に固定した軸の向きを正とします。
	/// @see P2World::createSliderJoint()
	class P2SliderJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2SliderJoint() noexcept = default;

		/// @brief 現在の軸の向きを世界座標の単位ベクトルで返します。
		[[nodiscard]]
		Vec2 getAxis() const;

		/// @brief 軸方向の変位（cm）を返します。
		[[nodiscard]]
		double getTranslation() const;

		/// @brief 軸の回転を考慮した変位の変化率（cm/s）を返します。
		[[nodiscard]]
		double getSpeed() const;

		/// @brief モーターの目標速度と力の上限を設定します。
		/// @param speed 軸方向の目標速度（cm/s）。軸の向きが正です。
		/// @param maxForce 力の上限（kg·cm/s²）。0 でモーターを無効にします。
		/// @throws Error 上限が負の場合
		void setMotor(double speed, double maxForce);

		/// @brief 設定値を保持してモーターを無効にします。
		void disableMotor();

		/// @brief モーターが有効かを返します。
		[[nodiscard]]
		bool isMotorEnabled() const;

		/// @brief モーターの目標速度（cm/s）を返します。
		[[nodiscard]]
		double getMotorSpeed() const;

		/// @brief モーターの力の上限（kg·cm/s²）を返します。
		[[nodiscard]]
		double getMaxMotorForce() const;

		/// @brief モーターが現在発生している力（kg·cm/s²）を返します。
		[[nodiscard]]
		double getMotorForce() const;

		/// @brief 軸方向の変位の制限を設定して有効にします。
		/// @param lower 変位の下限（cm）
		/// @param upper 変位の上限（cm）
		/// @throws Error 下限が上限を超える場合
		void setLimits(double lower, double upper);

		/// @brief 設定値を保持して変位の制限を解除します。
		void disableLimits();

		/// @brief 変位の制限が有効かを返します。
		[[nodiscard]]
		bool hasLimits() const;

		/// @brief 変位の下限（cm）を返します。
		[[nodiscard]]
		double getLowerLimit() const;

		/// @brief 変位の上限（cm）を返します。
		[[nodiscard]]
		double getUpperLimit() const;

		/// @brief 軸方向のばねを設定します。
		/// @param hertz 固有振動数（Hz）。0 でばねを無効にします。
		/// @param dampingRatio 減衰比。1 で臨界減衰です。
		/// @throws Error 固有振動数または減衰比が負の場合
		void setSpring(double hertz, double dampingRatio = 1.0);

		/// @brief 設定値を保持してばねを無効にします。
		void disableSpring();

		/// @brief ばねが有効かを返します。
		[[nodiscard]]
		bool isSpringEnabled() const;

		/// @brief ばねの固有振動数（Hz）を返します。
		[[nodiscard]]
		double getSpringFrequency() const;

		/// @brief ばねの減衰比を返します。
		[[nodiscard]]
		double getSpringDampingRatio() const;

		/// @brief ばねの目標変位を設定します。
		/// @param translation 作成時の位置を 0 とする軸方向の目標変位（cm）
		/// @remark 目標の変更だけではばねは有効になりません。
		/// @see setSpring()
		void setTargetTranslation(double translation);

		/// @brief ばねの目標変位（cm）を返します。
		[[nodiscard]]
		double getTargetTranslation() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}
