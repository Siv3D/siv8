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
	/// @brief 速度とばねで 2 物体の相対運動を制御するモーターの設定
	/// @remark 速度制御は上限が正のとき、ばねは周波数と上限がともに正のときに働きます。作成時に少なくとも 1 つを有効にしてください。
	/// @remark 周波数、減衰比、上限は 0 以上で指定します。減衰比 1 が臨界減衰です。
	struct P2MotorJointSettings
	{
		/// @brief A の接続点に対する B の接続点の目標速度（世界座標、cm/s）
		Vec2 linearVelocity{ 0, 0 };

		/// @brief 速度制御の最大の力（kg·cm/s²）
		double maxVelocityForce = 0.0;

		/// @brief A に対する B の目標角速度（rad/s）
		double angularVelocity = 0.0;

		/// @brief 角速度制御の最大トルク（kg·cm²/s²）
		double maxVelocityTorque = 0.0;

		/// @brief 両接続点を引き合わせるばねの周波数（Hz）
		double linearSpringFrequency = 0.0;

		/// @brief 並進ばねの減衰比
		double linearSpringDampingRatio = 1.0;

		/// @brief 並進ばねの最大の力（kg·cm/s²）
		double maxSpringForce = 0.0;

		/// @brief 作成時の相対角に戻すばねの周波数（Hz）
		double angularSpringFrequency = 0.0;

		/// @brief 回転ばねの減衰比
		double angularSpringDampingRatio = 1.0;

		/// @brief 回転ばねの最大トルク（kg·cm²/s²）
		double maxSpringTorque = 0.0;

		/// @brief 接続した物体同士の衝突を許可します。
		bool collideConnected = false;
	};

	/// @brief 2 物体の相対速度や相対姿勢を制御するジョイント
	/// @remark 目標速度を 0、上限を正にするとブレーキとして働きます。駆動を止めるには上限を 0 にします。
	/// @remark 駆動を個別に停止できます。反力と反トルクには、次の更新で設定の変更が反映されます。
	/// @see P2World::createMotorJoint()
	class P2MotorJoint final : public P2Joint
	{
	public:

		/// @brief 物体に接続されていない空のジョイントを作成します。
		[[nodiscard]]
		P2MotorJoint() noexcept = default;

		/// @brief 現在の目標速度、ばね、駆動の上限と衝突設定を返します。
		[[nodiscard]]
		P2MotorJointSettings getSettings() const;

		/// @brief 接続点の相対速度を制御します。
		/// @param velocity A の接続点に対する B の接続点の目標速度（世界座標、cm/s）
		/// @param maxForce 力の上限（kg·cm/s²）。0 で速度制御を無効にします。
		/// @throws Error 上限が負の場合
		void setLinearVelocity(Vec2 velocity, double maxForce);

		/// @brief 相対角速度を制御します。
		/// @param velocity A に対する B の目標角速度（rad/s）
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 で角速度制御を無効にします。
		/// @throws Error 上限が負の場合
		void setAngularVelocity(double velocity, double maxTorque);

		/// @brief 両接続点を引き合わせるばねを設定します。
		/// @param frequency 周波数（Hz）。0 で無効にします。
		/// @param dampingRatio 減衰比
		/// @param maxForce 力の上限（kg·cm/s²）。0 で無効にします。
		/// @throws Error いずれかの引数が負の場合
		void setLinearSpring(double frequency, double dampingRatio, double maxForce);

		/// @brief 作成時の相対角に戻すばねを設定します。
		/// @param frequency 周波数（Hz）。0 で無効にします。
		/// @param dampingRatio 減衰比
		/// @param maxTorque トルクの上限（kg·cm²/s²）。0 で無効にします。
		/// @throws Error いずれかの引数が負の場合
		void setAngularSpring(double frequency, double dampingRatio, double maxTorque);

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};

	/// @brief 2 物体の接続点と作成時の相対角を保つ溶接ジョイント
	/// @remark 並進と回転のそれぞれに、ばねによる柔らかさを設定できます。既定では両方を固定します。
	/// @see P2World::createWeldJoint()
	class P2WeldJoint final : public P2Joint
	{
	public:

		/// @brief 物体に接続されていない空のジョイントを作成します。
		[[nodiscard]]
		P2WeldJoint() noexcept = default;

		/// @brief 接続点のずれに対するばねを設定します。
		/// @param frequency 周波数（Hz）。0 で固定に戻します。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		void setLinearSpring(double frequency, double dampingRatio = 1.0);

		/// @brief 相対角のずれに対するばねを設定します。
		/// @param frequency 周波数（Hz）。0 で固定に戻します。
		/// @param dampingRatio 減衰比。1 が臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		void setAngularSpring(double frequency, double dampingRatio = 1.0);

		/// @brief 並進ばねの周波数（Hz）を返します。固定時は 0 です。
		[[nodiscard]]
		double getLinearSpringFrequency() const;

		/// @brief 並進ばねの減衰比を返します。
		[[nodiscard]]
		double getLinearSpringDampingRatio() const;

		/// @brief 回転ばねの周波数（Hz）を返します。固定時は 0 です。
		[[nodiscard]]
		double getAngularSpringFrequency() const;

		/// @brief 回転ばねの減衰比を返します。
		[[nodiscard]]
		double getAngularSpringDampingRatio() const;

	private:

		friend class P2World;
		using P2Joint::P2Joint;
	};
}
