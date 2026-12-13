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
# include "../JoinStyle.hpp"
# include "../SpringStyle.hpp"
# include <utility>

namespace s3d
{
	/// @brief 2 つの接続点の間の距離を制御するジョイント
	/// @remark `createDistanceJoint()` は作成時の距離で固定します。`createRopeJoint()` は指定した長さを上限とする距離制限を有効にします。
	/// @remark 固定長の状態で距離制限、ばね、モーターのいずれかを有効にすると、固定が解除されます。
	/// @remark これらは併用できます。すべてを無効にすると距離は自由になります。再び固定するには `setFixedLength()` を使います。
	/// @remark `auto spring = world.createDistanceJoint(a, b, p, q).setSpring(4_Hz, 0.7);` で作成時の距離を自然長とするばねを作れます。
	/// `spring.drawSpring(2, Palette::Skyblue)` で巻き数を保ち、伸縮に応じて巻きの間隔が変わるばねを描けます。
	/// @see P2World::createDistanceJoint(), P2World::createRopeJoint()
	class [[nodiscard]]
	P2DistanceJoint final : public P2Joint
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
		/// @return `*this`
		P2DistanceJoint& setFixedLength(double length) & SIV3D_LIFETIMEBOUND;

		/// @brief 距離制限、ばね、モーターを無効にし、指定した長さを自然長として距離を固定します。
		/// @param length 固定する長さ（cm）
		/// @throws Error 長さが 0.5 cm 未満の場合
		/// @return 設定後のジョイント
		P2DistanceJoint setFixedLength(double length) &&;

		/// @brief 固定長またはばねの基準となる自然長（cm）を返します。
		/// @return 初期値は作成時の接続点間の距離です。ロープでは作成時に指定した長さです。
		[[nodiscard]]
		double getRestLength() const;

		/// @brief 固定やばねの有効状態を保ったまま自然長を変更します。
		/// @param length 自然長（cm）
		/// @throws Error 長さが 0.5 cm 未満の場合
		/// @return `*this`
		P2DistanceJoint& setRestLength(double length) & SIV3D_LIFETIMEBOUND;

		/// @brief 固定やばねの有効状態を保ったまま自然長を変更します。
		/// @param length 自然長（cm）
		/// @throws Error 長さが 0.5 cm 未満の場合
		/// @return 設定後のジョイント
		P2DistanceJoint setRestLength(double length) &&;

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
		/// @return `*this`
		P2DistanceJoint& setLimits(double lower, double upper) & SIV3D_LIFETIMEBOUND;

		/// @brief 接続点間の距離を指定した範囲に制限します。
		/// @param lower 下限（cm）。0 を指定するとロープとして使えます。
		/// @param upper 上限（cm）
		/// @remark 上下限が等しい場合は `setFixedLength(lower)` と同じ動作になります。異なる場合、0.5 cm 未満の下限は 0.5 cm に引き上げます。
		/// @throws Error 下限が負の場合、固定長が 0.5 cm 未満の場合、または異なる上下限を指定して上限が補正後の下限以下になる場合
		/// @return 設定後のジョイント
		P2DistanceJoint setLimits(double lower, double upper) &&;

		/// @brief 距離の上下限を解除します。固定長の状態には影響しません。
		/// @return `*this`
		P2DistanceJoint& disableLimits() & SIV3D_LIFETIMEBOUND;

		/// @brief 距離の上下限を解除します。固定長の状態には影響しません。
		/// @return 設定後のジョイント
		P2DistanceJoint disableLimits() &&;

		/// @brief ばねが有効かを返します。
		[[nodiscard]]
		bool isSpringEnabled() const;

		/// @brief ばねの周波数（Hz）を返します。無効な場合は 0 です。
		[[nodiscard]]
		Hertz getSpringFrequency() const;

		/// @brief ばねの減衰比の設定値を返します。
		[[nodiscard]]
		double getSpringDampingRatio() const;

		/// @brief ばねが現在加えている力（kg·cm/s²）を返します。
		/// @return 押し離す力は正、引き寄せる力は負です。固定長のときやばねが無効なときは 0 です。
		/// @remark 固定や制限の反力を含む値は `getReactionForce()` で取得します。
		[[nodiscard]]
		double getSpringForce() const;

		/// @brief 接続点間にばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` でばねを無効にします。
		/// @param dampingRatio 減衰比。1 で臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		/// @return `*this`
		P2DistanceJoint& setSpring(Hertz frequency, double dampingRatio = 1.0) & SIV3D_LIFETIMEBOUND;

		/// @brief 接続点間にばねを設定します。
		/// @param frequency 周波数（Hz）。`0_Hz` でばねを無効にします。
		/// @param dampingRatio 減衰比。1 で臨界減衰です。
		/// @throws Error 周波数または減衰比が負の場合
		/// @return 設定後のジョイント
		P2DistanceJoint setSpring(Hertz frequency, double dampingRatio = 1.0) &&;

		/// @brief ばね力の範囲（kg·cm/s²）を設定します。固定長・距離制限・モーターの力には影響しません。
		/// @param lower 下限。負の値で引き寄せる力を許可します。
		/// @param upper 上限。正の値で押し離す力を許可します。
		/// @remark 例として `setSpringForceRange(-2000, 0)` で最大 2,000 kg·cm/s² で引き寄せるだけのばねになります。
		/// @throws Error 下限が上限を超える場合
		/// @return `*this`
		P2DistanceJoint& setSpringForceRange(double lower, double upper) & SIV3D_LIFETIMEBOUND;

		/// @brief ばね力の範囲（kg·cm/s²）を設定します。固定長・距離制限・モーターの力には影響しません。
		/// @param lower 下限。負の値で引き寄せる力を許可します。
		/// @param upper 上限。正の値で押し離す力を許可します。
		/// @remark 例として `setSpringForceRange(-2000, 0)` で最大 2,000 kg·cm/s² で引き寄せるだけのばねになります。
		/// @throws Error 下限が上限を超える場合
		/// @return 設定後のジョイント
		P2DistanceJoint setSpringForceRange(double lower, double upper) &&;

		/// @brief ばね力の制限範囲（kg·cm/s²）を返します。
		/// @return 下限と上限の組。既定値は `{ -FLT_MAX, FLT_MAX }` です。
		[[nodiscard]]
		std::pair<double, double> getSpringForceRange() const;

		/// @brief ばね力の制限を既定に戻します。
		/// @return `*this`
		P2DistanceJoint& resetSpringForceRange() & SIV3D_LIFETIMEBOUND;

		/// @brief ばね力の制限を既定に戻します。
		/// @return 設定後のジョイント
		P2DistanceJoint resetSpringForceRange() &&;

		/// @brief ばねの周波数を 0 にして無効にします。距離制限やモーターの設定は保たれます。
		/// @return `*this`
		P2DistanceJoint& disableSpring() & SIV3D_LIFETIMEBOUND;

		/// @brief ばねの周波数を 0 にして無効にします。距離制限やモーターの設定は保たれます。
		/// @return 設定後のジョイント
		P2DistanceJoint disableSpring() &&;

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
		/// @remark 直近の計算値です。目標速度を変えただけでは更新されず、有効状態を切り替えると 0 に戻ります。
		[[nodiscard]]
		double getMotorForce() const;

		/// @brief 接続点間の距離を変化させるモーターを設定します。
		/// @param speed 目標速度（cm/s）。正で伸び、負で縮みます。
		/// @param maxForce 力の大きさの上限（kg·cm/s²）。正の値で固定長を解除して駆動を開始し、0 でモーターだけを無効にします。
		/// @throws Error 力の上限が負の場合
		/// @return `*this`
		P2DistanceJoint& setMotor(double speed, double maxForce) & SIV3D_LIFETIMEBOUND;

		/// @brief 接続点間の距離を変化させるモーターを設定します。
		/// @param speed 目標速度（cm/s）。正で伸び、負で縮みます。
		/// @param maxForce 力の大きさの上限（kg·cm/s²）。正の値で固定長を解除して駆動を開始し、0 でモーターだけを無効にします。
		/// @throws Error 力の上限が負の場合
		/// @return 設定後のジョイント
		P2DistanceJoint setMotor(double speed, double maxForce) &&;

		/// @brief モーターの目標速度だけを変更します。
		/// @param speed 目標速度（cm/s）。正で伸び、負で縮みます。
		/// @remark 力の上限と有効状態を保ちます。固定長の場合は固定を保ちます。
		/// @return `*this`
		P2DistanceJoint& setMotorSpeed(double speed) & SIV3D_LIFETIMEBOUND;

		/// @brief モーターの目標速度だけを変更します。
		/// @param speed 目標速度（cm/s）。正で伸び、負で縮みます。
		/// @remark 力の上限と有効状態を保ちます。固定長の場合は固定を保ちます。
		/// @return 設定後のジョイント
		P2DistanceJoint setMotorSpeed(double speed) &&;

		/// @brief 目標速度と力の上限を保ってモーターの有効状態を切り替えます。
		/// @param enabled 有効にする場合は true
		/// @remark 有効にすると固定長を解除します。無効にしても距離制限やばねの設定を保ち、固定長には戻りません。
		/// @throws Error 力の上限が 0 のまま有効にしようとした場合。先に `setMotor()` で正の上限を指定してください。
		/// @return `*this`
		P2DistanceJoint& setMotorEnabled(bool enabled) & SIV3D_LIFETIMEBOUND;

		/// @brief 目標速度と力の上限を保ってモーターの有効状態を切り替えます。
		/// @param enabled 有効にする場合は true
		/// @remark 有効にすると固定長を解除します。無効にしても距離制限やばねの設定を保ち、固定長には戻りません。
		/// @throws Error 力の上限が 0 のまま有効にしようとした場合。先に `setMotor()` で正の上限を指定してください。
		/// @return 設定後のジョイント
		P2DistanceJoint setMotorEnabled(bool enabled) &&;

		////////////////////////////////////////////////////////////////
		//
		//	drawSpring
		//
		////////////////////////////////////////////////////////////////

		/// @brief 現在の接続点をピンで示し、間にばねを描きます。
		/// @param thickness 線の太さ（cm）。0 以下では描きません。
		/// @param color ばねとピンの色
		/// @param joinStyle 折れ目の結合方法。`JoinStyle::Round` で角を丸めます。
		/// @return `*this`
		/// @see @ref p2distancejoint_draw_spring
		const P2DistanceJoint& drawSpring(double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const& SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトの接続点を結ぶばねを描きます。
		/// @param thickness 線の太さ（cm）。0 以下では描きません。
		/// @param color ばねとピンの色
		/// @param joinStyle 折れ目の結合方法
		/// @see @ref p2distancejoint_draw_spring
		void drawSpring(double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const&&;

		/// @anchor p2distancejoint_draw_spring
		/// @brief 巻き数や幅を指定して、現在の接続点を結ぶばねを描きます。
		/// @param style ばねの形状。幅と両端の直線の長さは cm で指定します。
		/// @param thickness 線の太さ（cm）。0 以下では描きません。
		/// @param color ばねとピンの色
		/// @param joinStyle 折れ目の結合方法
		/// @remark ばねの有効状態にかかわらず描画できます。物理演算の設定は変わりません。
		/// `spring.drawSpring({ .turns = 8, .width = 24 }, 2, Palette::Skyblue, JoinStyle::Round)` は幅 24 cm、8 巻きで折れ目を丸く描きます。
		/// @remark 両端の直線はピンの中心から測り、ピンの外に線幅の半分以上を確保します。ピンの半径は線幅の 2 倍で、隙間がないときはピンだけを描きます。
		/// @return `*this`
		/// @throws Error 描画時にジョイントが無効な場合
		/// @see @ref line_draw_spring, @ref p2joint_draw
		const P2DistanceJoint& drawSpring(const SpringStyle& style, double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const& SIV3D_LIFETIMEBOUND;

		/// @brief 一時オブジェクトの接続点を結ぶばねを指定した形状で描きます。
		/// @param style ばねの形状
		/// @param thickness 線の太さ（cm）。0 以下では描きません。
		/// @param color ばねとピンの色
		/// @param joinStyle 折れ目の結合方法
		/// @see @ref p2distancejoint_draw_spring
		void drawSpring(const SpringStyle& style, double thickness = 1.0, const ColorF& color = Palette::White, JoinStyle joinStyle = JoinStyle::Bevel) const&&;

	private:

		friend class P2World;

		using P2Joint::P2Joint;
	};
}

# include "detail/P2DistanceJoint.ipp"
