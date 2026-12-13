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
# include "P2Joint.hpp"

namespace s3d
{
	/// @brief 2 つの物体を共通の支点でつなぎ、相対回転を許すジョイント
	/// @remark 生成時の相対角を 0 とし、A に対する B の時計回りを正とします。
	/// @see P2World::createPivotJoint()
	class P2PivotJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2PivotJoint() noexcept = default;

		/// @brief 生成時からの相対角を [−π, π] の範囲（rad）で返します。
		[[nodiscard]]
		double getAngle() const;

		/// @brief A に対する B の角速度（rad/s）を返します。
		[[nodiscard]]
		double getAngularVelocity() const;

		/// @brief モーターの目標角速度とトルクの上限を設定します。
		/// @param speed 目標角速度（rad/s）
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

		/// @brief 角度の範囲（rad）を設定して制限を有効にします。
		/// @remark ±π まで指定できます。実際に制限できる範囲は ±0.99π です。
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

		/// @brief ばねの目標角度（rad）を [−π, π] の範囲に戻して設定します。
		void setTargetAngle(double angle);

		/// @brief ばねの目標角度（rad）を返します。
		[[nodiscard]]
		double getTargetAngle() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};

	/// @brief 初期の相対角を保ったまま、軸に沿った移動を許すジョイント
	/// @remark 生成時の位置を基準に、物体 A に固定した軸の向きを正とします。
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

		/// @brief 軸方向の変位の変化率（cm/s）を返します。
		[[nodiscard]]
		double getSpeed() const;

		/// @brief モーターの目標速度と力の上限を設定します。
		/// @param speed 目標速度（cm/s）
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

		/// @brief 変位の範囲（cm）を設定して制限を有効にします。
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

		/// @brief ばねの目標変位（cm）を設定します。
		void setTargetTranslation(double translation);

		/// @brief ばねの目標変位（cm）を返します。
		[[nodiscard]]
		double getTargetTranslation() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};

	/// @brief 軸に沿うサスペンションと車輪の回転を組み合わせたジョイント
	/// @remark 軸は物体 A に固定され、ばねは生成時の位置に戻します。初期設定は 1 Hz、減衰比 0.7 です。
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

		/// @brief 軸方向の変位の変化率（cm/s）を返します。
		[[nodiscard]]
		double getSpeed() const;

		/// @brief 生成時からの相対角を [−π, π] の範囲（rad）で返します。
		[[nodiscard]]
		double getAngle() const;

		/// @brief A に対する B の角速度（rad/s）を返します。
		[[nodiscard]]
		double getAngularVelocity() const;

		/// @brief モーターの目標角速度とトルクの上限を設定します。
		/// @param speed 目標角速度（rad/s）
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

		/// @brief 変位の範囲（cm）を設定して制限を有効にします。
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
