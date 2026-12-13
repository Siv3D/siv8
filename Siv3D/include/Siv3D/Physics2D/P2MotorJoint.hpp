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
# include "P2WeldJoint.hpp"

namespace s3d
{
	/// @brief 2 つの物体の相対運動を制御するモーターの設定
	/// @remark 並進と回転のそれぞれで速度制御とばねを併用できます。作成時には少なくとも 1 つを有効にしてください。
	/// @remark 速度制御は力やトルクの上限が正のとき、ばねは周波数と上限がともに正のときに働きます。
	/// @remark 周波数、減衰比、上限は 0 以上で指定します。減衰比 1 が臨界減衰です。
	/// @remark 例えば `{ .linearVelocity = { 100, 0 }, .maxVelocityForce = 600 }` は右向きに 100 cm/s の相対速度を目指します。
	/// 車輪の回転だけを駆動する場合は車輪ジョイントの `setMotor()` を使えます。
	/// @see P2World::createMotorJoint(), P2WheelJoint::setMotor()
	struct P2MotorJointSettings
	{
		/// @brief A の接続点に対する B の接続点の目標速度（世界座標、cm/s）
		Vec2 linearVelocity{ 0, 0 };

		/// @brief 速度制御に使う力の上限（kg·cm/s²）
		double maxVelocityForce = 0.0;

		/// @brief A に対する B の目標角速度（rad/s）。時計回りが正です。
		double angularVelocity = 0.0;

		/// @brief 角速度制御の最大トルク（kg·cm²/s²）
		double maxVelocityTorque = 0.0;

		/// @brief 両接続点を引き合わせるばねの周波数（Hz）
		Hertz linearSpringFrequency = 0_Hz;

		/// @brief 並進ばねの減衰比
		double linearSpringDampingRatio = 1.0;

		/// @brief 並進ばねの力の上限（kg·cm/s²）
		double maxSpringForce = 0.0;

		/// @brief 作成時の相対角に戻すばねの周波数（Hz）
		Hertz angularSpringFrequency = 0_Hz;

		/// @brief 回転ばねの減衰比
		double angularSpringDampingRatio = 1.0;

		/// @brief 回転ばねの最大トルク（kg·cm²/s²）
		double maxSpringTorque = 0.0;

		/// @brief 接続した物体同士の衝突を許可する場合は true
		/// @see P2JointSettings::collideConnected
		bool collideConnected = false;
	};

	/// @brief 2 つの物体の相対速度や相対姿勢を制御するジョイント
	/// @remark 目標速度を 0、上限を正にするとブレーキとして働きます。駆動を止めるには上限を 0 にします。
	/// @remark 作成後はすべての駆動を停止しても接続が残ります。設定の変更は次の更新で反力と反トルクに反映されます。
	/// @see P2World::createMotorJoint()
	class [[nodiscard]]
	P2MotorJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2MotorJoint() noexcept = default;

		/// @brief モーターの現在の設定を取得します。
		/// @return 目標速度、ばね、駆動の上限、衝突設定を含む設定のコピー
		[[nodiscard]]
		P2MotorJointSettings getSettings() const;

		/// @brief 接続点の相対速度を制御します。
		/// @param velocity A の接続点に対する B の接続点の目標速度（世界座標、cm/s）
		/// @param maxForce 力の上限（kg·cm/s²）。0 で速度制御を無効にします。
		/// @throws Error 上限が負の場合
		/// @return `*this`
		P2MotorJoint& setLinearVelocity(Vec2 velocity, double maxForce) & SIV3D_LIFETIMEBOUND;

		/// @brief 接続点の相対速度を制御します。
		/// @param velocity A の接続点に対する B の接続点の目標速度（世界座標、cm/s）
		/// @param maxForce 力の上限（kg·cm/s²）。0 で速度制御を無効にします。
		/// @throws Error 上限が負の場合
		/// @return 設定後のジョイント
		P2MotorJoint setLinearVelocity(Vec2 velocity, double maxForce) &&;

		/// @brief 相対角速度を制御します。
		/// @param velocity A に対する B の目標角速度（rad/s）
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 で角速度制御を無効にします。
		/// @throws Error 上限が負の場合
		/// @return `*this`
		P2MotorJoint& setAngularVelocity(double velocity, double maxTorque) & SIV3D_LIFETIMEBOUND;

		/// @brief 相対角速度を制御します。
		/// @param velocity A に対する B の目標角速度（rad/s）
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 で角速度制御を無効にします。
		/// @throws Error 上限が負の場合
		/// @return 設定後のジョイント
		P2MotorJoint setAngularVelocity(double velocity, double maxTorque) &&;

		/// @brief 両接続点を引き合わせるばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で無効にします。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @param maxForce 力の上限（kg·cm/s²）。0 で無効にします。
		/// @throws Error いずれかの引数が負の場合
		/// @return `*this`
		P2MotorJoint& setLinearSpring(Hertz frequency, double dampingRatio, double maxForce) & SIV3D_LIFETIMEBOUND;

		/// @brief 両接続点を引き合わせるばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で無効にします。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @param maxForce 力の上限（kg·cm/s²）。0 で無効にします。
		/// @throws Error いずれかの引数が負の場合
		/// @return 設定後のジョイント
		P2MotorJoint setLinearSpring(Hertz frequency, double dampingRatio, double maxForce) &&;

		/// @brief 作成時の相対角に戻すばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で無効にします。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 で無効にします。
		/// @throws Error いずれかの引数が負の場合
		/// @return `*this`
		P2MotorJoint& setAngularSpring(Hertz frequency, double dampingRatio, double maxTorque) & SIV3D_LIFETIMEBOUND;

		/// @brief 作成時の相対角に戻すばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` で無効にします。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 で無効にします。
		/// @throws Error いずれかの引数が負の場合
		/// @return 設定後のジョイント
		P2MotorJoint setAngularSpring(Hertz frequency, double dampingRatio, double maxTorque) &&;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}

# include "detail/P2MotorJoint.ipp"
