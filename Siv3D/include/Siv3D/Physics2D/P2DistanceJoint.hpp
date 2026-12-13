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
# include <utility>

namespace s3d
{
	/// @brief 2 つの接続点の間の距離を制御するジョイント
	/// @remark `createDistanceJoint()` は作成時の距離で固定します。`createRopeJoint()` は指定した長さを上限とする距離制限を有効にします。
	/// @remark 固定長の状態で距離制限、ばね、モーターのいずれかを有効にすると、固定が解除されます。
	/// @remark これらは併用できます。すべてを無効にすると距離は自由になります。再び固定するには `setFixedLength()` を使います。
	/// @see P2World::createDistanceJoint(), P2World::createRopeJoint()
	class P2DistanceJoint final : public P2Joint
	{
	public:

		/// @brief 接続先を持たないジョイントを作成します。
		[[nodiscard]]
		P2DistanceJoint() noexcept = default;

		/// @brief 現在の接続点間の距離（cm）を返します。
		/// @see getRestLength()
		[[nodiscard]]
		double getLength() const;

		/// @brief 接続点間の距離を固定しているかを調べます。
		/// @return 自然長で固定している場合は true
		[[nodiscard]]
		bool isFixedLength() const;

		/// @brief 距離制限、ばね、モーターを無効にし、指定した長さを自然長として距離を固定します。
		/// @param length 固定する長さ（cm）
		/// @throws Error 長さが 0.5 cm 未満の場合
		void setFixedLength(double length);

		/// @brief 固定長またはばねの基準となる自然長（cm）を返します。
		/// @return 初期値は作成時の接続点間の距離です。ロープでは作成時に指定した長さです。
		[[nodiscard]]
		double getRestLength() const;

		/// @brief 固定やばねの有効状態を保ったまま自然長を変更します。
		/// @param length 自然長（cm）
		/// @throws Error 長さが 0.5 cm 未満の場合
		void setRestLength(double length);

		/// @brief 距離の上下限が有効かを調べます。
		/// @return 距離制限が有効な場合は true。固定長の場合は false です。
		[[nodiscard]]
		bool hasLimits() const;

		/// @brief 距離の下限の設定値（cm）を返します。
		[[nodiscard]]
		double getLowerLimit() const;

		/// @brief 距離の上限の設定値（cm）を返します。
		[[nodiscard]]
		double getUpperLimit() const;

		/// @brief 接続点間の距離を指定した範囲に制限します。
		/// @param lower 下限（cm）。0 を指定するとロープとして使えます。
		/// @param upper 上限（cm）
		/// @remark 上下限が等しい場合は `setFixedLength(lower)` と同じ動作になります。異なる場合、0.5 cm 未満の下限は 0.5 cm に引き上げます。
		/// @throws Error 下限が負の場合、固定長が 0.5 cm 未満の場合、または異なる上下限を指定して上限が補正後の下限以下になる場合
		void setLimits(double lower, double upper);

		/// @brief 距離の上下限を解除します。固定長の状態には影響しません。
		void disableLimits();

		/// @brief ばねが有効かを返します。
		[[nodiscard]]
		bool isSpringEnabled() const;

		/// @brief ばねの周波数（Hz）を返します。無効な場合は 0 です。
		[[nodiscard]]
		double getSpringFrequency() const;

		/// @brief ばねの減衰比の設定値を返します。
		[[nodiscard]]
		double getSpringDampingRatio() const;

		/// @brief ばねが現在加えている力（kg·cm/s²）を返します。
		/// @return 押し離す力は正、引き寄せる力は負です。固定長のときやばねが無効なときは 0 です。
		/// @remark 固定や制限の反力を含む値は `getReactionForce()` で取得します。
		[[nodiscard]]
		double getSpringForce() const;

		/// @brief 接続点間にばねを設定します。
		/// @param hertz 周波数（Hz）。0 でばねを無効にします。
		/// @param dampingRatio 減衰比。1 で臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		void setSpring(double hertz, double dampingRatio = 1.0);

		/// @brief ばね力の範囲（kg·cm/s²）を設定します。固定長・距離制限・モーターの力には影響しません。
		/// @param lower 下限。負の値で引き寄せる力を許可します。
		/// @param upper 上限。正の値で押し離す力を許可します。
		/// @remark 例として `setSpringForceRange(-2000, 0)` で最大 2,000 kg·cm/s² で引き寄せるだけのばねになります。
		/// @throws Error 下限が上限を超える場合
		void setSpringForceRange(double lower, double upper);

		/// @brief ばね力の制限範囲（kg·cm/s²）を返します。
		/// @return 下限と上限の組。既定値は `{ -FLT_MAX, FLT_MAX }` です。
		[[nodiscard]]
		std::pair<double, double> getSpringForceRange() const;

		/// @brief ばね力の制限を既定に戻します。
		void resetSpringForceRange();

		/// @brief ばねの周波数を 0 にして無効にします。距離制限やモーターの設定は保たれます。
		void disableSpring();

		/// @brief モーターが有効かを返します。
		[[nodiscard]]
		bool isMotorEnabled() const;

		/// @brief モーターの目標速度（cm/s）を返します。
		[[nodiscard]]
		double getMotorSpeed() const;

		/// @brief モーターの力の上限（kg·cm/s²）を返します。
		[[nodiscard]]
		double getMaxMotorForce() const;

		/// @brief モーターが現在加えている力（kg·cm/s²）を返します。
		/// @return 押し離す力は正、引き寄せる力は負です。
		[[nodiscard]]
		double getMotorForce() const;

		/// @brief 接続点間の距離を変化させるモーターを設定します。
		/// @param speed 目標速度（cm/s）。正で伸び、負で縮みます。
		/// @param maxForce 力の大きさの上限（kg·cm/s²）。0 でモーターを無効にします。
		/// @throws Error 力の上限が負の場合
		void setMotor(double speed, double maxForce);

		/// @brief モーターを無効にします。距離制限やばねの設定は保たれます。
		void disableMotor();

	private:

		friend class P2World;

		using P2Joint::P2Joint;
	};
}
