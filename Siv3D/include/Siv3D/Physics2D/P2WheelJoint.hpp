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
	/// @remark `auto axle = world.createWheelJoint(chassis, wheel, center, { 0, 1 }).setSpring(4_Hz, 0.7).setLimits(-5, 5);` で車軸を上下に 5 cm ずつ動かせます。
	/// `axle.setMotor(8, 10000)` で車輪を時計回りに駆動し、`axle.draw(2)` で可動範囲と車軸の位置を描けます。
	/// @see P2World::createWheelJoint()
	class [[nodiscard]]
	P2WheelJoint final : public P2Joint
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

		/// @brief サスペンションの軸に沿った変位の変化率（cm/s）を返します。軸の回転も考慮します。
		/// @see getAngularVelocity()
		[[nodiscard]]
		double getSpeed() const;

		/// @brief 作成時からの相対角の変化を返します。
		/// @return A に対する B の回転角（rad）。[−π, π] の範囲で表し、回転数は累積しません。
		[[nodiscard]]
		double getAngle() const;

		/// @brief A に対する B の角速度（rad/s）を返します。
		/// @see getMotorSpeed()
		[[nodiscard]]
		double getAngularVelocity() const;

		/// @brief モーターの目標角速度とトルクの上限を設定します。
		/// @param speed A に対する B の目標角速度（rad/s）。時計回りが正です。
		/// @param maxTorque トルクの上限（kg·cm²/s²）。正の値で駆動を開始し、0 で無効にします。
		/// @throws Error 上限が負の場合
		/// @return `*this`
		P2WheelJoint& setMotor(double speed, double maxTorque) & SIV3D_LIFETIMEBOUND;

		/// @brief モーターの目標角速度とトルクの上限を設定します。
		/// @param speed A に対する B の目標角速度（rad/s）。時計回りが正です。
		/// @param maxTorque トルクの上限（kg·cm²/s²）。正の値で駆動を開始し、0 で無効にします。
		/// @throws Error 上限が負の場合
		/// @return 設定後のジョイント
		P2WheelJoint setMotor(double speed, double maxTorque) &&;

		/// @brief モーターの目標角速度だけを変更します。
		/// @param speed A に対する B の目標角速度（rad/s）。時計回りが正です。
		/// @remark トルクの上限と有効状態を保ちます。
		/// @return `*this`
		P2WheelJoint& setMotorSpeed(double speed) & SIV3D_LIFETIMEBOUND;

		/// @brief モーターの目標角速度だけを変更します。
		/// @param speed A に対する B の目標角速度（rad/s）。時計回りが正です。
		/// @remark トルクの上限と有効状態を保ちます。
		/// @return 設定後のジョイント
		P2WheelJoint setMotorSpeed(double speed) &&;

		/// @brief 目標角速度とトルクの上限を保ってモーターの有効状態を切り替えます。
		/// @param enabled 有効にする場合は true
		/// @throws Error トルクの上限が 0 のまま有効にしようとした場合。先に `setMotor()` で正の上限を指定してください。
		/// @return `*this`
		P2WheelJoint& setMotorEnabled(bool enabled) & SIV3D_LIFETIMEBOUND;

		/// @brief 目標角速度とトルクの上限を保ってモーターの有効状態を切り替えます。
		/// @param enabled 有効にする場合は true
		/// @throws Error トルクの上限が 0 のまま有効にしようとした場合。先に `setMotor()` で正の上限を指定してください。
		/// @return 設定後のジョイント
		P2WheelJoint setMotorEnabled(bool enabled) &&;

		/// @brief モーターが有効かを返します。
		[[nodiscard]]
		bool isMotorEnabled() const;

		/// @brief モーターの目標角速度（rad/s）を返します。
		/// @see getAngularVelocity()
		[[nodiscard]]
		double getMotorSpeed() const;

		/// @brief モーターのトルクの上限（kg·cm²/s²）を返します。
		[[nodiscard]]
		double getMaxMotorTorque() const;

		/// @brief モーターの直近のトルク（kg·cm²/s²）を返します。
		/// @remark 目標角速度を変えただけでは更新されず、有効状態を切り替えると 0 に戻ります。
		/// @remark 回転を固定して両端ともトルクで回転できなくなると、モーターの設定を保ったまま 0 に戻ります。
		/// @see P2JointRef::getReactionTorque()
		[[nodiscard]]
		double getMotorTorque() const;

		/// @brief 軸方向の変位の制限を設定して有効にします。
		/// @param lower 変位の下限（cm）
		/// @param upper 変位の上限（cm）
		/// @throws Error 下限が上限を超える場合
		/// @return `*this`
		P2WheelJoint& setLimits(double lower, double upper) & SIV3D_LIFETIMEBOUND;

		/// @brief 軸方向の変位の制限を設定して有効にします。
		/// @param lower 変位の下限（cm）
		/// @param upper 変位の上限（cm）
		/// @throws Error 下限が上限を超える場合
		/// @return 設定後のジョイント
		P2WheelJoint setLimits(double lower, double upper) &&;

		/// @brief 設定値を保持して変位の制限を解除します。
		/// @return `*this`
		P2WheelJoint& disableLimits() & SIV3D_LIFETIMEBOUND;

		/// @brief 設定値を保持して変位の制限を解除します。
		/// @return 設定後のジョイント
		P2WheelJoint disableLimits() &&;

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
		/// @param frequency 固有振動数（Hz）。`0_Hz` でばねを無効にします。
		/// @param dampingRatio 減衰比。1 で臨界減衰です。
		/// @throws Error 固有振動数または減衰比が負の場合
		/// @return `*this`
		P2WheelJoint& setSpring(Hertz frequency, double dampingRatio = 1.0) & SIV3D_LIFETIMEBOUND;

		/// @brief 軸方向のばねを設定します。
		/// @param frequency 固有振動数（Hz）。`0_Hz` でばねを無効にします。
		/// @param dampingRatio 減衰比。1 で臨界減衰です。
		/// @throws Error 固有振動数または減衰比が負の場合
		/// @return 設定後のジョイント
		P2WheelJoint setSpring(Hertz frequency, double dampingRatio = 1.0) &&;

		/// @brief 設定値を保持してばねを無効にします。
		/// @return `*this`
		P2WheelJoint& disableSpring() & SIV3D_LIFETIMEBOUND;

		/// @brief 設定値を保持してばねを無効にします。
		/// @return 設定後のジョイント
		P2WheelJoint disableSpring() &&;

		/// @brief ばねが有効かを返します。
		[[nodiscard]]
		bool isSpringEnabled() const;

		/// @brief ばねの固有振動数（Hz）を返します。
		[[nodiscard]]
		Hertz getSpringFrequency() const;

		/// @brief ばねの減衰比を返します。
		[[nodiscard]]
		double getSpringDampingRatio() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}

# include "detail/P2WheelJoint.ipp"
