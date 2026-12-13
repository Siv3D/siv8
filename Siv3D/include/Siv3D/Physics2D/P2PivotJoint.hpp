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
	/// @brief 2 つの物体を共通の支点でつなぎ、相対回転を許すジョイント
	/// @remark 作成時の相対角を 0 とし、A に対する B の時計回りを正とします。
	/// @see P2World::createPivotJoint()
	class P2PivotJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2PivotJoint() noexcept = default;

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

		/// @brief 相対角の制限を設定して有効にします。
		/// @param lower 角度の下限（rad）
		/// @param upper 角度の上限（rad）
		/// @remark 上下限はそれぞれ [−0.99π, 0.99π] に収めて設定します。
		/// @throws Error 下限が上限を超える場合、または [−π, π] の範囲外の場合
		void setLimits(double lower, double upper);

		/// @brief 設定値を保持して角度の制限を解除します。
		void disableLimits();

		/// @brief 角度の制限が有効かを返します。
		[[nodiscard]]
		bool hasLimits() const;

		/// @brief 角度の下限（rad）を返します。
		[[nodiscard]]
		double getLowerLimit() const;

		/// @brief 角度の上限（rad）を返します。
		[[nodiscard]]
		double getUpperLimit() const;

		/// @brief 回転ばねを設定します。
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

		/// @brief 回転ばねの目標角度を設定します。
		/// @param angle 作成時を 0 とする目標角度（rad）。[−π, π] の範囲に折り返します。
		/// @remark 目標の変更だけではばねは有効になりません。
		/// @see setSpring()
		void setTargetAngle(double angle);

		/// @brief ばねの目標角度（rad）を返します。
		[[nodiscard]]
		double getTargetAngle() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}
