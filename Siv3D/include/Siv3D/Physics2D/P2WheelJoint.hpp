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
	/// @brief 軸に沿うサスペンションと車輪の回転を組み合わせたジョイント
	/// @remark 作成時の位置を基準に、物体 A に固定した軸の向きを正とします。
	/// @remark ばねは作成時の位置に戻す方向に働きます。初期設定は 1 Hz、減衰比 0.7 です。
	/// @see P2World::createWheelJoint()
	class P2WheelJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2WheelJoint() noexcept = default;

		/// @brief 現在の軸の向きを世界座標の単位ベクトルで返します。
		[[nodiscard]]
		Vec2 getAxis() const;

		/// @brief 軸方向の変位（cm）を返します。
		[[nodiscard]]
		double getTranslation() const;

		/// @brief 軸の回転を考慮した変位の変化率（cm/s）を返します。
		[[nodiscard]]
		double getSpeed() const;

		/// @brief 作成時からの相対角の変化を返します。
		/// @return A に対する B の回転角（rad）。[−π, π] の範囲で表し、回転数は累積しません。
		[[nodiscard]]
		double getAngle() const;

		/// @brief A に対する B の角速度（rad/s）を返します。
		[[nodiscard]]
		double getAngularVelocity() const;

		/// @brief モーターの目標角速度とトルクの上限を設定します。
		/// @param speed A に対する B の目標角速度（rad/s）。時計回りが正です。
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 でモーターを無効にします。
		/// @throws Error 上限が負の場合
		void setMotor(double speed, double maxTorque);

		/// @brief 設定値を保持してモーターを無効にします。
		void disableMotor();

		/// @brief モーターが有効かを返します。
		[[nodiscard]]
		bool isMotorEnabled() const;

		/// @brief モーターの目標角速度（rad/s）を返します。
		[[nodiscard]]
		double getMotorSpeed() const;

		/// @brief モーターのトルクの上限（kg·cm²/s²）を返します。
		[[nodiscard]]
		double getMaxMotorTorque() const;

		/// @brief モーターが現在発生しているトルク（kg·cm²/s²）を返します。
		[[nodiscard]]
		double getMotorTorque() const;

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

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}
