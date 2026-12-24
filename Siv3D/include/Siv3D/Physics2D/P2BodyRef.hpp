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
# include <concepts>
# include <utility>
# include "P2BodyDef.hpp"
# include "P2ShapeRange.hpp"
# include "P2PreparedShape.hpp"
# include "P2Geometry.hpp"
# include "P2Chain.hpp"
# include "../Colors.hpp"
# include "../Concepts.hpp"

namespace s3d
{
	class P2World;
	class P2Body;
	class P2BodyRef;

	namespace detail
	{
		template <class Type>
		concept P2MutableBody = (std::same_as<Type, P2Body> || std::same_as<Type, P2BodyRef>);
	}

	/// @brief 物体の寿命を延ばさずに操作できる参照
	/// @remark 所有者の P2Body が物体を破棄したときや、ワールドを全消去または破棄したときに無効になります。
	/// @remark 無効な参照からの状態取得（`id()`、`localID()`、`isValid()`、`bool` への変換を除く）や設定変更は Error を送出します。
	/// @remark 空間検索のコールバック中に同じワールドの状態を変更しようとすると Error を送出します。
	/// @remark 位置は cm、速度は cm/s、角度は rad、角速度は rad/s です。物理演算で扱える範囲の有限値を指定してください。
	///
	/// @par 部品の追加
	/// `body.addCircle(20).addRectSensor({ 0, 20 }, { 24, 4 })` のように、物体の原点を基準とする局所座標で部品を追加します。
	/// `addRect(w, h)` や `addRectSensor(side)` のように寸法だけを指定すると、物体の原点が中心になります。寸法には `bool` を除く数値を使います。
	/// 末尾に `Sensor` が付く関数は設定の `isSensor` にかかわらずセンサーを追加します。既定の密度は 0 です。
	/// 形状の条件は P2World::createBody() と共通です。不正な形状や設定を渡すと、その部品を追加せずに Error を送出します。
	/// 質量のある部品の追加で重心が移っても物体の原点は変わりません。最初から部品が揃っているときは P2World::createBody() で一括作成できます。
	/// 部品の ID が必要な場合は `const auto id = body.addSensor(Circle{ 20 });` のように addShape() や addSensor() を使います。
	/// 所有者が失われるのを防ぐため、`P2Body` の右辺値からは ID を返す追加関数を呼べません。
	///
	/// @par 動かし方
	/// 横移動には `player.approachVelocityX(240, 1'500)`、上昇気流には `body.applyAcceleration({ 0, -2'000 })` を物理更新ごとに使えます。
	/// 一度だけ速度を加えるには applyVelocityChange()、質量に応じて速度の変化を小さくするには applyLinearImpulse() を使います。
	/// 動く床には運動学的物体と setTargetTransform()、瞬間移動には setTransform() を使います。
	///
	/// @par 設定のチェーン
	/// 形状名付きの部品追加、`set` や `approachVelocity` で始まる関数、stopTarget()、力・力積の操作は、左辺値には同じオブジェクトへの参照を、右辺値には同じ型の値を返します。
	/// `P2Body` の右辺値は所有権を結果に移します。`P2BodyRef` からは常に非所有の参照を得ます。
	/// 途中で例外が発生しても、それまでに完了した操作は取り消されません。
	class P2BodyRef
	{
	public:

		////////////////////////////////////////////////////////////////
		//
		//	参照と識別
		//
		////////////////////////////////////////////////////////////////

		/// @brief 同じ物体を指す参照を作成します。
		P2BodyRef(const P2BodyRef&) noexcept = default;

		/// @brief 物体の ID を返します。
		/// @return 失効後も元の ID を返します。空のハンドルでは `P2BodyID{}` です。
		[[nodiscard]]
		P2BodyID id() const noexcept;

		/// @brief ワールド内での物体の生成番号を返します。
		/// @return `id().localID()` と同じ値。失効後も元の番号を返します。空のハンドルでは 0 です。
		/// @remark 物体の比較や検索には `id()` を使います。
		[[nodiscard]]
		uint64 localID() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return 参照先の物体がワールドに存在する場合は true
		[[nodiscard]]
		bool isValid() const noexcept;

		/// @brief 参照が有効かを調べます。
		/// @return isValid() と同じ結果
		[[nodiscard]]
		explicit operator bool() const noexcept;

		/// @brief 物体の種類を返します。
		[[nodiscard]]
		P2BodyType getType() const;

		////////////////////////////////////////////////////////////////
		//
		//	位置・回転・目標追従
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物体の原点の世界座標（cm）を返します。
		/// @remark 重心の位置は getWorldCenter() で取得できます。
		[[nodiscard]]
		Vec2 getPos() const;

		/// @brief 回転を保って物体の原点を指定した位置へ瞬間移動します。
		/// @param pos 移動先の世界座標（cm）
		/// @see setTransform()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setPos(this Self& self SIV3D_LIFETIMEBOUND, Vec2 pos);

		/// @brief 回転を保って物体の原点を指定した位置へ瞬間移動します。
		/// @param pos 移動先の世界座標（cm）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setPos(this Self&& self, Vec2 pos);

		/// @brief 回転を保って物体の原点を指定した位置へ瞬間移動します。
		/// @param x 移動先の X 座標（cm）
		/// @param y 移動先の Y 座標（cm）
		/// @see setTransform()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setPos(this Self& self SIV3D_LIFETIMEBOUND, double x, double y);

		/// @brief 回転を保って物体の原点を指定した位置へ瞬間移動します。
		/// @param x 移動先の X 座標（cm）
		/// @param y 移動先の Y 座標（cm）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setPos(this Self&& self, double x, double y);

		/// @brief 時計回りを正とする回転角（rad）を [−π, π] の範囲で返します。
		[[nodiscard]]
		double getAngle() const;

		/// @brief 物体の原点を動かさずに回転角を変更します。
		/// @param angle 時計回りを正とする回転角（rad）
		/// @see setTransform()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setAngle(this Self& self SIV3D_LIFETIMEBOUND, double angle);

		/// @brief 物体の原点を動かさずに回転角を変更します。
		/// @param angle 時計回りを正とする回転角（rad）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setAngle(this Self&& self, double angle);

		/// @brief 物体の原点と回転角を変更します。移動経路上の衝突は判定しません。
		/// @param pos 物体の原点の世界座標（cm）
		/// @param angle 時計回りを正とする回転角（rad）
		/// @remark 目標追従中は追従を解除して速度と角速度を 0 にします。それ以外では両方を保ちます。
		/// @remark 移動前の接触相手を起こします。静的物体の移動時は移動先で接触する可能性のある動的物体も起こします。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setTransform(this Self& self SIV3D_LIFETIMEBOUND, Vec2 pos, double angle);

		/// @brief 物体の原点と回転角を変更します。
		/// @param pos 物体の原点の世界座標（cm）
		/// @param angle 時計回りを正とする回転角（rad）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setTransform(this Self&& self, Vec2 pos, double angle);

		/// @brief 物体の原点と回転角を変更します。
		/// @param x 物体の原点の X 座標（cm）
		/// @param y 物体の原点の Y 座標（cm）
		/// @param angle 時計回りを正とする回転角（rad）
		/// @see setTransform(Vec2, double)
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setTransform(this Self& self SIV3D_LIFETIMEBOUND, double x, double y, double angle);

		/// @brief 物体の原点と回転角を変更します。
		/// @param x 物体の原点の X 座標（cm）
		/// @param y 物体の原点の Y 座標（cm）
		/// @param angle 時計回りを正とする回転角（rad）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setTransform(this Self&& self, double x, double y, double angle);

		/// @brief 運動学的物体が物理更新ごとに追従する目標を設定します。
		/// @param pos 物体原点の目標位置（世界座標、cm）
		/// @param angle 目標の回転角（rad）
		/// @remark 目標の変更時に物体を起こします。速度制限や移動のロックなどで、1 回の更新では到達しないことがあります。
		/// @remark 目標は到着後も保持します。停止、瞬間移動、無効化、速度や角速度の設定で追従を解除します。
		/// @throws Error 有効な運動学的物体でない場合
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setTargetTransform(this Self& self SIV3D_LIFETIMEBOUND, Vec2 pos, double angle);

		/// @brief 運動学的物体が物理更新ごとに追従する目標を設定します。
		/// @param pos 物体原点の目標位置（世界座標、cm）
		/// @param angle 目標の回転角（rad）
		/// @throws Error 有効な運動学的物体でない場合
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setTargetTransform(this Self&& self, Vec2 pos, double angle);

		/// @brief 目標追従を解除し、速度と角速度を 0 にします。追従中でなければ何もしません。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& stopTarget(this Self& self SIV3D_LIFETIMEBOUND);

		/// @brief 目標追従を解除し、速度と角速度を 0 にします。追従中でなければ何もしません。
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self stopTarget(this Self&& self);

		/// @brief 追従する目標が設定されているかを返します。
		[[nodiscard]]
		bool hasTarget() const;

		////////////////////////////////////////////////////////////////
		//
		//	重心と座標変換
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物体の重心の世界座標（cm）を返します。静的物体と運動学的物体では原点の位置を返します。
		[[nodiscard]]
		Vec2 getWorldCenter() const;

		/// @brief 物体の重心の局所座標（cm）を返します。静的物体と運動学的物体では (0, 0) を返します。
		[[nodiscard]]
		Vec2 getLocalCenter() const;

		/// @brief 局所座標を世界座標に変換します。
		/// @param localPoint 物体の原点を基準にした点（cm）
		/// @return 現在の位置と回転を反映した世界座標（cm）
		[[nodiscard]]
		Vec2 getWorldPoint(Vec2 localPoint) const;

		/// @brief 世界座標を局所座標に変換します。
		/// @param worldPoint 世界座標の点（cm）
		/// @return 物体の原点と向きを基準にした局所座標（cm）
		[[nodiscard]]
		Vec2 getLocalPoint(Vec2 worldPoint) const;

		////////////////////////////////////////////////////////////////
		//
		//	速度と角速度
		//
		////////////////////////////////////////////////////////////////

		/// @brief 重心の速度（cm/s）を返します。
		[[nodiscard]]
		Vec2 getVelocity() const;

		/// @brief 重心の速度を設定します。目標追従中は追従を解除して角速度も 0 にします。
		/// @param velocity 世界座標での速度（cm/s）
		/// @remark 静的物体と無効化中の物体では指定値を無視します。0 でない速度を指定すると物体を起こします。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setVelocity(this Self& self SIV3D_LIFETIMEBOUND, Vec2 velocity);

		/// @brief 重心の速度を設定します。
		/// @param velocity 世界座標での速度（cm/s）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setVelocity(this Self&& self, Vec2 velocity);

		/// @brief 重心の速度の Y 成分を保って X 成分を設定します。
		/// @param x 世界座標での X 方向の速度（cm/s）
		/// @return `*this`
		/// @remark `setVelocity({ x, getVelocity().y })` と同じです。目標追従中は追従を解除して角速度を 0 にします。
		/// @see setVelocity()
		template <detail::P2MutableBody Self>
		Self& setVelocityX(this Self& self SIV3D_LIFETIMEBOUND, double x);

		/// @brief 重心の速度の Y 成分を保って X 成分を設定します。
		/// @param x 世界座標での X 方向の速度（cm/s）
		/// @return 操作後の物体または非所有参照
		/// @see setVelocity()
		template <detail::P2MutableBody Self>
		Self setVelocityX(this Self&& self, double x);

		/// @brief 重心の速度の X 成分を保って Y 成分を設定します。
		/// @param y 世界座標での Y 方向の速度（cm/s）
		/// @return `*this`
		/// @remark `player.setVelocityY(-500)` で横移動を保ってジャンプできます。目標追従中は追従を解除して角速度を 0 にします。
		/// @see setVelocity()
		template <detail::P2MutableBody Self>
		Self& setVelocityY(this Self& self SIV3D_LIFETIMEBOUND, double y);

		/// @brief 重心の速度の X 成分を保って Y 成分を設定します。
		/// @param y 世界座標での Y 方向の速度（cm/s）
		/// @return 操作後の物体または非所有参照
		/// @see setVelocity()
		template <detail::P2MutableBody Self>
		Self setVelocityY(this Self&& self, double y);

		/// @brief 重心の速度を目標速度に近づけます。
		/// @param target 世界座標での目標速度（cm/s）
		/// @param maxAcceleration 加速度の上限（cm/s²）
		/// @return `*this`
		/// @remark `world.step()` の前に毎回呼びます。1 回で変更する速度ベクトルの差の長さは `maxAcceleration / 更新周波数` 以下です。
		/// 目標を通り過ぎないように直ちに速度を設定します。重力や衝突による速度変化は別に加わります。
		/// 上限が 0 以下なら何もしません。正の場合、目標追従の解除や休眠中の扱いは setVelocity() と同じです。
		/// @see approachVelocityX(), approachVelocityY(), Math::MoveTowards()
		template <detail::P2MutableBody Self>
		Self& approachVelocity(this Self& self SIV3D_LIFETIMEBOUND, Vec2 target, double maxAcceleration);

		/// @brief 重心の速度を目標速度に近づけます。
		/// @param target 世界座標での目標速度（cm/s）
		/// @param maxAcceleration 加速度の上限（cm/s²）
		/// @return 操作後の物体または非所有参照
		/// @see approachVelocity()
		template <detail::P2MutableBody Self>
		Self approachVelocity(this Self&& self, Vec2 target, double maxAcceleration);

		/// @brief 重心の速度の Y 成分を保ち、X 成分を目標速度に近づけます。
		/// @param target X 方向の目標速度（cm/s）
		/// @param maxAcceleration 加速度の上限（cm/s²）
		/// @return `*this`
		/// @remark 物理更新ごとに `player.approachVelocityX(240, 1'200)` で右へ加速し、`player.approachVelocityX(0, 1'200)` で減速できます。
		/// @see approachVelocity()
		template <detail::P2MutableBody Self>
		Self& approachVelocityX(this Self& self SIV3D_LIFETIMEBOUND, double target, double maxAcceleration);

		/// @brief 重心の速度の Y 成分を保ち、X 成分を目標速度に近づけます。
		/// @param target X 方向の目標速度（cm/s）
		/// @param maxAcceleration 加速度の上限（cm/s²）
		/// @return 操作後の物体または非所有参照
		/// @see approachVelocity()
		template <detail::P2MutableBody Self>
		Self approachVelocityX(this Self&& self, double target, double maxAcceleration);

		/// @brief 重心の速度の X 成分を保ち、Y 成分を目標速度に近づけます。
		/// @param target Y 方向の目標速度（cm/s）
		/// @param maxAcceleration 加速度の上限（cm/s²）
		/// @return `*this`
		/// @see approachVelocity()
		template <detail::P2MutableBody Self>
		Self& approachVelocityY(this Self& self SIV3D_LIFETIMEBOUND, double target, double maxAcceleration);

		/// @brief 重心の速度の X 成分を保ち、Y 成分を目標速度に近づけます。
		/// @param target Y 方向の目標速度（cm/s）
		/// @param maxAcceleration 加速度の上限（cm/s²）
		/// @return 操作後の物体または非所有参照
		/// @see approachVelocity()
		template <detail::P2MutableBody Self>
		Self approachVelocityY(this Self&& self, double target, double maxAcceleration);

		/// @brief 物体とともに移動・回転する点の速度を返します。
		/// @param worldPoint 速度を調べる点の世界座標（cm）
		/// @return 重心の移動と回転を合わせた速度（cm/s）
		[[nodiscard]]
		Vec2 getVelocityAt(Vec2 worldPoint) const;

		/// @brief 時計回りを正とする角速度（rad/s）を返します。
		[[nodiscard]]
		double getAngularVelocity() const;

		/// @brief 角速度を設定します。目標追従中は追従を解除して重心の速度も 0 にします。
		/// @param angularVelocity 時計回りを正とする角速度（rad/s）
		/// @remark 静的物体、無効化中の物体、回転をロックした物体では指定値を無視します。0 でない角速度を設定すると物体を起こします。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setAngularVelocity(this Self& self SIV3D_LIFETIMEBOUND, double angularVelocity);

		/// @brief 角速度を設定します。
		/// @param angularVelocity 時計回りを正とする角速度（rad/s）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setAngularVelocity(this Self&& self, double angularVelocity);

		/// @brief 並進速度の減衰係数を返します。
		[[nodiscard]]
		double getLinearDamping() const;

		/// @brief 並進速度の減衰係数を設定します。休眠中の物体は起こしません。
		/// @param damping 0 以上の係数。0 で減衰しません。
		/// @throws Error 係数が負の場合
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setLinearDamping(this Self& self SIV3D_LIFETIMEBOUND, double damping);

		/// @brief 並進速度の減衰係数を設定します。
		/// @param damping 0 以上の係数。0 で減衰しません。
		/// @throws Error 係数が負の場合
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setLinearDamping(this Self&& self, double damping);

		/// @brief 角速度の減衰係数を返します。
		[[nodiscard]]
		double getAngularDamping() const;

		/// @brief 角速度の減衰係数を設定します。休眠中の物体は起こしません。
		/// @param damping 0 以上の係数。0 で減衰しません。
		/// @throws Error 係数が負の場合
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setAngularDamping(this Self& self SIV3D_LIFETIMEBOUND, double damping);

		/// @brief 角速度の減衰係数を設定します。
		/// @param damping 0 以上の係数。0 で減衰しません。
		/// @throws Error 係数が負の場合
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setAngularDamping(this Self&& self, double damping);

		/// @brief 回転が固定されているかを返します。
		[[nodiscard]]
		bool isFixedRotation() const;

		/// @brief X・Y 方向の移動制限を保ったまま回転の固定を切り替えます。
		/// @param fixed 回転を固定する場合は true
		/// @remark 固定すると角速度は 0 になります。切り替え時に物体を起こし、設定済みの追従目標は保持します。
		/// @remark 動的物体の回転を固定し、ジョイントの両端がともにトルクで回転できなくなると、直前の反トルクを 0 に戻します。モーターの設定は保持します。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setFixedRotation(this Self& self SIV3D_LIFETIMEBOUND, bool fixed);

		/// @brief X・Y 方向の移動制限を保ったまま回転の固定を切り替えます。
		/// @param fixed 回転を固定する場合は true
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setFixedRotation(this Self&& self, bool fixed);

		////////////////////////////////////////////////////////////////
		//
		//	質量・力・力積
		//
		////////////////////////////////////////////////////////////////

		/// @brief 質量（kg）を返します。
		/// @return 動的物体では各部品の質量の合計、それ以外では 0
		[[nodiscard]]
		double getMass() const;

		/// @brief 重心回りの慣性モーメント（kg·cm²）を返します。
		/// @remark 静的物体、運動学的物体、回転をロックした物体では 0 を返します。
		[[nodiscard]]
		double getInertia() const;

		/// @brief 次の物理更新の間だけ物体の重心に力を加えます。
		/// @param force 世界座標での力（kg·cm/s²）
		/// @remark 力、トルク、力積、角力積は物理演算に参加している動的物体にだけ作用し、休眠中なら起こします。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& applyForce(this Self& self SIV3D_LIFETIMEBOUND, Vec2 force);

		/// @brief 次の物理更新の間だけ物体の重心に力を加えます。
		/// @param force 世界座標での力（kg·cm/s²）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self applyForce(this Self&& self, Vec2 force);

		/// @brief 次の物理更新の間だけ、動的物体の重心に加速度を加えます。
		/// @param acceleration 世界座標での加速度（cm/s²）
		/// @return `*this`
		/// @remark 呼び出し時の質量を掛けた力を加えます。ゼロベクトルを指定した場合は休眠を保ちます。
		/// `body.applyAcceleration((target - body.getWorldCenter()).withLength(980))` で目標に引き寄せられます。
		/// @see applyForce(), applyVelocityChange()
		template <detail::P2MutableBody Self>
		Self& applyAcceleration(this Self& self SIV3D_LIFETIMEBOUND, Vec2 acceleration);

		/// @brief 次の物理更新の間だけ、動的物体の重心に加速度を加えます。
		/// @param acceleration 世界座標での加速度（cm/s²）
		/// @return 操作後の物体または非所有参照
		/// @see applyAcceleration()
		template <detail::P2MutableBody Self>
		Self applyAcceleration(this Self&& self, Vec2 acceleration);

		/// @brief 次の物理更新の間だけ指定した点に力を加えます。
		/// @param force 世界座標での力（kg·cm/s²）
		/// @param point 作用点の世界座標（cm）
		/// @see applyForce()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& applyForceAt(this Self& self SIV3D_LIFETIMEBOUND, Vec2 force, Vec2 point);

		/// @brief 次の物理更新の間だけ指定した点に力を加えます。
		/// @param force 世界座標での力（kg·cm/s²）
		/// @param point 作用点の世界座標（cm）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self applyForceAt(this Self&& self, Vec2 force, Vec2 point);

		/// @brief 次の物理更新の間だけトルクを加えます。
		/// @param torque 時計回りを正とするトルク（kg·cm²/s²）
		/// @see applyForce()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& applyTorque(this Self& self SIV3D_LIFETIMEBOUND, double torque);

		/// @brief 次の物理更新の間だけトルクを加えます。
		/// @param torque 時計回りを正とするトルク（kg·cm²/s²）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self applyTorque(this Self&& self, double torque);

		/// @brief 物体の重心に力積を加え、速度を直ちに変化させます。
		/// @param impulse 世界座標での力積（kg·cm/s）
		/// @see applyForce()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& applyLinearImpulse(this Self& self SIV3D_LIFETIMEBOUND, Vec2 impulse);

		/// @brief 物体の重心に力積を加え、速度を直ちに変化させます。
		/// @param impulse 世界座標での力積（kg·cm/s）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self applyLinearImpulse(this Self&& self, Vec2 impulse);

		/// @brief 動的物体の重心の速度に指定した変化量を直ちに加えます。
		/// @param deltaVelocity 世界座標での速度の変化量（cm/s）
		/// @return `*this`
		/// @remark 質量を掛けた力積を重心に加えます。速度には上限があります。ゼロベクトルを指定した場合は休眠を保ちます。
		/// `body.applyVelocityChange((body.getWorldCenter() - center).withLength(500))` で中心から外へ吹き飛ばせます。
		/// @see applyLinearImpulse(), applyAcceleration()
		template <detail::P2MutableBody Self>
		Self& applyVelocityChange(this Self& self SIV3D_LIFETIMEBOUND, Vec2 deltaVelocity);

		/// @brief 動的物体の重心の速度に指定した変化量を直ちに加えます。
		/// @param deltaVelocity 世界座標での速度の変化量（cm/s）
		/// @return 操作後の物体または非所有参照
		/// @see applyVelocityChange()
		template <detail::P2MutableBody Self>
		Self applyVelocityChange(this Self&& self, Vec2 deltaVelocity);

		/// @brief 指定した点に力積を加えます。作用点によっては角速度も変わります。
		/// @param impulse 世界座標での力積（kg·cm/s）
		/// @param point 作用点の世界座標（cm）
		/// @see applyForce()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& applyLinearImpulseAt(this Self& self SIV3D_LIFETIMEBOUND, Vec2 impulse, Vec2 point);

		/// @brief 指定した点に力積を加えます。
		/// @param impulse 世界座標での力積（kg·cm/s）
		/// @param point 作用点の世界座標（cm）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self applyLinearImpulseAt(this Self&& self, Vec2 impulse, Vec2 point);

		/// @brief 物体に角力積を加えます。
		/// @param impulse 時計回りを正とする角力積（kg·cm²/s）
		/// @see applyForce()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& applyAngularImpulse(this Self& self SIV3D_LIFETIMEBOUND, double impulse);

		/// @brief 物体に角力積を加えます。
		/// @param impulse 時計回りを正とする角力積（kg·cm²/s）
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self applyAngularImpulse(this Self&& self, double impulse);

		////////////////////////////////////////////////////////////////
		//
		//	休眠と物理演算への参加
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物体が起きているかを返します。
		[[nodiscard]]
		bool isAwake() const;

		/// @brief 物体を起こすか、休眠させます。接触やジョイントでつながった物体にも影響します。
		/// @param awake 起こす場合は true、休眠させる場合は false
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setAwake(this Self& self SIV3D_LIFETIMEBOUND, bool awake);

		/// @brief 物体を起こすか、休眠させます。
		/// @param awake 起こす場合は true、休眠させる場合は false
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setAwake(this Self&& self, bool awake);

		/// @brief 物理演算に参加しているかを返します。
		[[nodiscard]]
		bool isEnabled() const;

		/// @brief 物理演算への参加を切り替えます。
		/// @param enabled 参加させる場合は true
		/// @remark false にすると目標追従を解除し、衝突判定と空間検索の対象から外します。物体や部品の ID は変わりません。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& setEnabled(this Self& self SIV3D_LIFETIMEBOUND, bool enabled);

		/// @brief 物理演算への参加を切り替えます。
		/// @param enabled 参加させる場合は true
		/// @return 操作後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self setEnabled(this Self&& self, bool enabled);

		////////////////////////////////////////////////////////////////
		//
		//	部品の取得
		//
		////////////////////////////////////////////////////////////////

		/// @brief 取り付けた部品の数を返します。1 つの部品に属する子形状はまとめて数えます。
		[[nodiscard]]
		size_t numShapes() const;

		/// @brief 物体に取り付けた部品を追加順に列挙します。
		/// @return センサーを含む部品の範囲。1 つの部品を構成する子形状はまとめて扱います。
		/// @remark `for (auto part : body.shapes()) { part.setSurface(rubber); }` のように使えます。
		/// 範囲を取得した後に追加した部品は含まれません。物体が破棄されると列挙は終了します。
		[[nodiscard]]
		P2ShapeRange shapes() const;

		/// @brief 追加順の番号で部品を取得します。
		/// @param index 部品の番号（0 から）
		/// @return 指定した部品への参照
		/// @throws Error 部品の番号が範囲外の場合
		/// @remark 先頭から順にたどります。全件の列挙には shapes() を、同じ部品の繰り返し操作には返された P2ShapeRef または ID を使えます。
		[[nodiscard]]
		P2ShapeRef shape(size_t index) const;

		/// @brief 最初に取り付けた部品を返します。
		/// @throws Error 部品がない場合
		[[nodiscard]]
		P2ShapeRef shape() const;

		/// @brief ID で部品を取得します。
		/// @param id 部品の ID
		/// @return 指定した部品への参照
		/// @throws Error この物体の部品ではない場合
		[[nodiscard]]
		P2ShapeRef shape(P2ShapeID id) const;

		////////////////////////////////////////////////////////////////
		//
		//	円の追加
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物体の原点を中心とする円を部品として追加します。
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCircle(this Self& self SIV3D_LIFETIMEBOUND, double r, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする円を部品として追加します。
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCircle(this Self&& self, double r, const P2ShapeDef& def = {});

		/// @brief 円を部品として追加します。
		/// @param center 中心の局所座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCircle(this Self& self SIV3D_LIFETIMEBOUND, Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円を部品として追加します。
		/// @param center 中心の局所座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCircle(this Self&& self, Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円を部品として追加します。
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCircle(this Self& self SIV3D_LIFETIMEBOUND, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円を部品として追加します。
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCircle(this Self&& self, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする円をセンサーとして追加します。
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCircleSensor(this Self& self SIV3D_LIFETIMEBOUND, double r, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする円をセンサーとして追加します。
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCircleSensor(this Self&& self, double r, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとして追加します。
		/// @param center 中心の局所座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCircleSensor(this Self& self SIV3D_LIFETIMEBOUND, Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとして追加します。
		/// @param center 中心の局所座標（cm）
		/// @param r 半径（cm、正の値）
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCircleSensor(this Self&& self, Vec2 center, double r, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとして追加します。
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCircleSensor(this Self& self SIV3D_LIFETIMEBOUND, const Circle& circle, const P2ShapeDef& def = {});

		/// @brief 円をセンサーとして追加します。
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCircleSensor(this Self&& self, const Circle& circle, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	正方形・長方形の追加
		//
		////////////////////////////////////////////////////////////////

		/// @brief 物体の原点を中心とする正方形を部品として追加します。
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRect(this Self& self SIV3D_LIFETIMEBOUND, Concept::Number auto side, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする正方形を部品として追加します。
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRect(this Self&& self, Concept::Number auto side, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする長方形を部品として追加します。
		/// @param w 幅（cm、正の値）
		/// @param h 高さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRect(this Self& self SIV3D_LIFETIMEBOUND, Concept::Number auto w, Concept::Number auto h, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする長方形を部品として追加します。
		/// @param w 幅（cm、正の値）
		/// @param h 高さ（cm、正の値）
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRect(this Self&& self, Concept::Number auto w, Concept::Number auto h, const P2ShapeDef& def = {});

		/// @brief 正方形を部品として追加します。
		/// @param center 中心の局所座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRect(this Self& self SIV3D_LIFETIMEBOUND, Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 正方形を部品として追加します。
		/// @param center 中心の局所座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRect(this Self&& self, Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形を部品として追加します。
		/// @param center 中心の局所座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRect(this Self& self SIV3D_LIFETIMEBOUND, Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形を部品として追加します。
		/// @param center 中心の局所座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRect(this Self&& self, Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形を部品として追加します。
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRect(this Self& self SIV3D_LIFETIMEBOUND, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形を部品として追加します。
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRect(this Self&& self, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする正方形をセンサーとして追加します。
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRectSensor(this Self& self SIV3D_LIFETIMEBOUND, Concept::Number auto side, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする正方形をセンサーとして追加します。
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRectSensor(this Self&& self, Concept::Number auto side, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする長方形をセンサーとして追加します。
		/// @param w 幅（cm、正の値）
		/// @param h 高さ（cm、正の値）
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRectSensor(this Self& self SIV3D_LIFETIMEBOUND, Concept::Number auto w, Concept::Number auto h, const P2ShapeDef& def = {});

		/// @brief 物体の原点を中心とする長方形をセンサーとして追加します。
		/// @param w 幅（cm、正の値）
		/// @param h 高さ（cm、正の値）
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRectSensor(this Self&& self, Concept::Number auto w, Concept::Number auto h, const P2ShapeDef& def = {});

		/// @brief 正方形をセンサーとして追加します。
		/// @param center 中心の局所座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRectSensor(this Self& self SIV3D_LIFETIMEBOUND, Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 正方形をセンサーとして追加します。
		/// @param center 中心の局所座標（cm）
		/// @param side 一辺の長さ（cm、正の値）
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRectSensor(this Self&& self, Vec2 center, double side, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとして追加します。
		/// @param center 中心の局所座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRectSensor(this Self& self SIV3D_LIFETIMEBOUND, Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとして追加します。
		/// @param center 中心の局所座標（cm）
		/// @param size 幅と高さ（cm、どちらも正の値）
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRectSensor(this Self&& self, Vec2 center, SizeF size, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとして追加します。
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRectSensor(this Self& self SIV3D_LIFETIMEBOUND, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		/// @brief 長方形をセンサーとして追加します。
		/// @param rect 局所座標の長方形（`Rect` または `RectF`）。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRectSensor(this Self&& self, const detail::P2Rectangle auto& rect, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	カプセル・角丸長方形・三角形・四角形・線の追加
		//
		////////////////////////////////////////////////////////////////

		/// @brief カプセルを部品として追加します。
		/// @param capsule 局所座標のカプセル。中心線の長さが 0 の場合は円になります。
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCapsule(this Self& self SIV3D_LIFETIMEBOUND, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルを部品として追加します。
		/// @param capsule 局所座標のカプセル。中心線の長さが 0 の場合は円になります。
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCapsule(this Self&& self, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとして追加します。
		/// @param capsule 局所座標のカプセル。中心線の長さが 0 の場合は円になります。
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addCapsuleSensor(this Self& self SIV3D_LIFETIMEBOUND, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief カプセルをセンサーとして追加します。
		/// @param capsule 局所座標のカプセル。中心線の長さが 0 の場合は円になります。
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addCapsuleSensor(this Self&& self, const P2Capsule& capsule, const P2ShapeDef& def = {});

		/// @brief 角丸長方形を部品として追加します。
		/// @param rect 局所座標の角丸長方形。角の半径が短辺の半分を超える場合はその値に切り詰めます。
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRoundRect(this Self& self SIV3D_LIFETIMEBOUND, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形を部品として追加します。
		/// @param rect 局所座標の角丸長方形。角の半径が短辺の半分を超える場合はその値に切り詰めます。
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRoundRect(this Self&& self, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとして追加します。
		/// @param rect 局所座標の角丸長方形。角の半径が短辺の半分を超える場合はその値に切り詰めます。
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addRoundRectSensor(this Self& self SIV3D_LIFETIMEBOUND, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 角丸長方形をセンサーとして追加します。
		/// @param rect 局所座標の角丸長方形。角の半径が短辺の半分を超える場合はその値に切り詰めます。
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addRoundRectSensor(this Self&& self, const RoundRect& rect, const P2ShapeDef& def = {});

		/// @brief 三角形を部品として追加します。
		/// @param triangle 局所座標で指定した三角形の 3 頂点
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addTriangle(this Self& self SIV3D_LIFETIMEBOUND, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形を部品として追加します。
		/// @param triangle 局所座標で指定した三角形の 3 頂点
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addTriangle(this Self&& self, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとして追加します。
		/// @param triangle 局所座標で指定した三角形の 3 頂点
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addTriangleSensor(this Self& self SIV3D_LIFETIMEBOUND, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 三角形をセンサーとして追加します。
		/// @param triangle 局所座標で指定した三角形の 3 頂点
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addTriangleSensor(this Self&& self, const Triangle& triangle, const P2ShapeDef& def = {});

		/// @brief 四角形を部品として追加します。
		/// @param quad 局所座標で輪郭順に指定した四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addQuad(this Self& self SIV3D_LIFETIMEBOUND, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形を部品として追加します。
		/// @param quad 局所座標で輪郭順に指定した四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addQuad(this Self&& self, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとして追加します。
		/// @param quad 局所座標で輪郭順に指定した四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addQuadSensor(this Self& self SIV3D_LIFETIMEBOUND, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 四角形をセンサーとして追加します。
		/// @param quad 局所座標で輪郭順に指定した四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addQuadSensor(this Self&& self, const Quad& quad, const P2ShapeDef& def = {});

		/// @brief 両面の線分を部品として追加します。
		/// @param line 局所座標の線分。長さは 0.5 cm を超える必要があります。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addLine(this Self& self SIV3D_LIFETIMEBOUND, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分を部品として追加します。
		/// @param line 局所座標の線分。長さは 0.5 cm を超える必要があります。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addLine(this Self&& self, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとして追加します。
		/// @param line 局所座標の線分。長さは 0.5 cm を超える必要があります。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addLineSensor(this Self& self SIV3D_LIFETIMEBOUND, const Line& line, const P2ShapeDef& def = {});

		/// @brief 両面の線分をセンサーとして追加します。
		/// @param line 局所座標の線分。長さは 0.5 cm を超える必要があります。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addLineSensor(this Self&& self, const Line& line, const P2ShapeDef& def = {});

		/// @brief 折れ線を 1 つの部品として追加します。
		/// @param chain 局所座標で指定した折れ線
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @throws Error 片面の折れ線を静的物体以外に追加する場合、またはセンサーにする場合
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addChain(this Self& self SIV3D_LIFETIMEBOUND, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 折れ線を 1 つの部品として追加します。
		/// @param chain 局所座標で指定した折れ線
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @throws Error 片面の折れ線を静的物体以外に追加する場合、またはセンサーにする場合
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addChain(this Self&& self, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 両面の折れ線を 1 つのセンサーとして追加します。
		/// @param chain 局所座標で指定した折れ線
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @throws Error 片面の折れ線を指定した場合
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addChainSensor(this Self& self SIV3D_LIFETIMEBOUND, const P2Chain& chain, const P2ShapeDef& def = {});

		/// @brief 両面の折れ線を 1 つのセンサーとして追加します。
		/// @param chain 局所座標で指定した折れ線
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @throws Error 片面の折れ線を指定した場合
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addChainSensor(this Self&& self, const P2Chain& chain, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	多角形と準備済み形状の追加
		//
		////////////////////////////////////////////////////////////////

		/// @brief 多角形を 1 つの部品として追加します。
		/// @param polygon 局所座標の多角形。穴のある形状も使えます。
		/// @param def 部品の設定
		/// @see P2PreparedShape::Prepare()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addPolygon(this Self& self SIV3D_LIFETIMEBOUND, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形を 1 つの部品として追加します。
		/// @param polygon 局所座標の多角形。穴のある形状も使えます。
		/// @param def 部品の設定
		/// @see P2PreparedShape::Prepare()
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addPolygon(this Self&& self, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形を 1 つのセンサーとして追加します。
		/// @param polygon 局所座標の多角形。穴のある形状も使えます。
		/// @param def センサーの設定
		/// @see P2PreparedShape::Prepare()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addPolygonSensor(this Self& self SIV3D_LIFETIMEBOUND, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 多角形を 1 つのセンサーとして追加します。
		/// @param polygon 局所座標の多角形。穴のある形状も使えます。
		/// @param def センサーの設定
		/// @see P2PreparedShape::Prepare()
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addPolygonSensor(this Self&& self, const Polygon& polygon, const P2ShapeDef& def = {});

		/// @brief 複数の多角形を 1 つの部品として追加します。
		/// @param polygons 局所座標で指定した多角形の集合。各多角形の面積が重ならないようにします。
		/// @param def 部品の設定
		/// @see P2PreparedShape::Prepare()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addMultiPolygon(this Self& self SIV3D_LIFETIMEBOUND, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形を 1 つの部品として追加します。
		/// @param polygons 局所座標で指定した多角形の集合。各多角形の面積が重ならないようにします。
		/// @param def 部品の設定
		/// @see P2PreparedShape::Prepare()
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addMultiPolygon(this Self&& self, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形を 1 つのセンサーとして追加します。
		/// @param polygons 局所座標で指定した多角形の集合。各多角形の面積が重ならないようにします。
		/// @param def センサーの設定
		/// @see P2PreparedShape::Prepare()
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addMultiPolygonSensor(this Self& self SIV3D_LIFETIMEBOUND, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 複数の多角形を 1 つのセンサーとして追加します。
		/// @param polygons 局所座標で指定した多角形の集合。各多角形の面積が重ならないようにします。
		/// @param def センサーの設定
		/// @see P2PreparedShape::Prepare()
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addMultiPolygonSensor(this Self&& self, const MultiPolygon& polygons, const P2ShapeDef& def = {});

		/// @brief 準備済みの形状を 1 つの部品として追加します。
		/// @param prepared 準備時の原点を物体の原点に合わせて配置する形状
		/// @param def 部品の設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addPreparedShape(this Self& self SIV3D_LIFETIMEBOUND, const P2PreparedShape& prepared, const P2ShapeDef& def = {});

		/// @brief 準備済みの形状を 1 つの部品として追加します。
		/// @param prepared 準備時の原点を物体の原点に合わせて配置する形状
		/// @param def 部品の設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addPreparedShape(this Self&& self, const P2PreparedShape& prepared, const P2ShapeDef& def = {});

		/// @brief 準備済みの形状を 1 つのセンサーとして追加します。
		/// @param prepared 準備時の原点を物体の原点に合わせて配置する形状
		/// @param def センサーの設定
		/// @return `*this`
		template <detail::P2MutableBody Self>
		Self& addPreparedShapeSensor(this Self& self SIV3D_LIFETIMEBOUND, const P2PreparedShape& prepared, const P2ShapeDef& def = {});

		/// @brief 準備済みの形状を 1 つのセンサーとして追加します。
		/// @param prepared 準備時の原点を物体の原点に合わせて配置する形状
		/// @param def センサーの設定
		/// @return 追加後の物体または非所有参照
		template <detail::P2MutableBody Self>
		Self addPreparedShapeSensor(this Self&& self, const P2PreparedShape& prepared, const P2ShapeDef& def = {});

		////////////////////////////////////////////////////////////////
		//
		//	部品の追加（ID を取得）
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円を部品として追加します。
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const Circle& circle, const P2ShapeDef& def = {}) &;

		/// @brief 長方形を部品として追加します。
		/// @param rect 局所座標の長方形。幅と高さは正の値を指定します。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const RectF& rect, const P2ShapeDef& def = {}) &;

		/// @brief カプセルを部品として追加します。
		/// @param capsule 局所座標のカプセル。中心線の長さが 0 の場合は円になります。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const P2Capsule& capsule, const P2ShapeDef& def = {}) &;

		/// @brief 角丸長方形を部品として追加します。
		/// @param rect 局所座標の角丸長方形。角の半径が短辺の半分を超える場合はその値に切り詰めます。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const RoundRect& rect, const P2ShapeDef& def = {}) &;

		/// @brief 三角形を部品として追加します。
		/// @param triangle 局所座標で指定した三角形の 3 頂点
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const Triangle& triangle, const P2ShapeDef& def = {}) &;

		/// @brief 四角形を部品として追加します。
		/// @param quad 局所座標で輪郭順に指定した四角形。凹四角形も使えます。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const Quad& quad, const P2ShapeDef& def = {}) &;

		/// @brief 両面の線分を部品として追加します。
		/// @param line 局所座標の線分。長さは 0.5 cm を超える必要があります。
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 追加した部品の ID
		P2ShapeID addShape(const Line& line, const P2ShapeDef& def = {}) &;

		/// @brief 折れ線を 1 つの部品として追加します。
		/// @param chain 局所座標で指定した折れ線
		/// @param def 部品の設定。密度は省略するか 0 を指定します。
		/// @return 追加した部品の ID
		/// @throws Error 片面の折れ線を静的物体以外に追加する場合、またはセンサーにする場合
		P2ShapeID addShape(const P2Chain& chain, const P2ShapeDef& def = {}) &;

		/// @brief 多角形を 1 つの部品として追加します。
		/// @param polygon 局所座標の多角形。穴のある形状も使えます。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		/// @see P2PreparedShape::Prepare()
		P2ShapeID addShape(const Polygon& polygon, const P2ShapeDef& def = {}) &;

		/// @brief 複数の多角形を 1 つの部品として追加します。
		/// @param polygons 局所座標で指定した多角形の集合。各多角形の面積が重ならないようにします。
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		/// @see P2PreparedShape::Prepare()
		P2ShapeID addShape(const MultiPolygon& polygons, const P2ShapeDef& def = {}) &;

		/// @brief 準備済みの形状を 1 つの部品として追加します。
		/// @param prepared 準備時の原点を物体の原点に合わせて配置する形状
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		P2ShapeID addShape(const P2PreparedShape& prepared, const P2ShapeDef& def = {}) &;

		/// @brief 一時的な非所有参照から部品を追加します。
		/// @param shape 局所座標の図形または準備済みの形状
		/// @param def 部品の設定
		/// @return 追加した部品の ID
		template <std::same_as<P2BodyRef> Self, class Shape>
		P2ShapeID addShape(this Self&& self, const Shape& shape, const P2ShapeDef& def = {})
			requires requires { self.addShape(shape, def); };

		////////////////////////////////////////////////////////////////
		//
		//	センサーの追加（ID を取得）
		//
		////////////////////////////////////////////////////////////////

		/// @brief 円をセンサーとして追加します。
		/// @param circle 局所座標の円。半径は正の値を指定します。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const Circle& circle, P2ShapeDef def = {}) &;

		/// @brief 長方形をセンサーとして追加します。
		/// @param rect 局所座標の長方形。幅と高さは正の値を指定します。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const RectF& rect, P2ShapeDef def = {}) &;

		/// @brief カプセルをセンサーとして追加します。
		/// @param capsule 局所座標のカプセル。中心線の長さが 0 の場合は円になります。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const P2Capsule& capsule, P2ShapeDef def = {}) &;

		/// @brief 角丸長方形をセンサーとして追加します。
		/// @param rect 局所座標の角丸長方形。角の半径が短辺の半分を超える場合はその値に切り詰めます。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const RoundRect& rect, P2ShapeDef def = {}) &;

		/// @brief 三角形をセンサーとして追加します。
		/// @param triangle 局所座標で指定した三角形の 3 頂点
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const Triangle& triangle, P2ShapeDef def = {}) &;

		/// @brief 四角形をセンサーとして追加します。
		/// @param quad 局所座標で輪郭順に指定した四角形。凹四角形も使えます。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const Quad& quad, P2ShapeDef def = {}) &;

		/// @brief 両面の線分をセンサーとして追加します。
		/// @param line 局所座標の線分。長さは 0.5 cm を超える必要があります。
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const Line& line, P2ShapeDef def = {}) &;

		/// @brief 両面の折れ線を 1 つのセンサーとして追加します。
		/// @param chain 局所座標で指定した折れ線
		/// @param def センサーの設定。密度は省略するか 0 を指定します。
		/// @return 追加したセンサーの ID
		/// @throws Error 片面の折れ線を指定した場合
		P2ShapeID addSensor(const P2Chain& chain, P2ShapeDef def = {}) &;

		/// @brief 多角形を 1 つのセンサーとして追加します。
		/// @param polygon 局所座標の多角形。穴のある形状も使えます。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		/// @see P2PreparedShape::Prepare()
		P2ShapeID addSensor(const Polygon& polygon, P2ShapeDef def = {}) &;

		/// @brief 複数の多角形を 1 つのセンサーとして追加します。
		/// @param polygons 局所座標で指定した多角形の集合。各多角形の面積が重ならないようにします。
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		/// @see P2PreparedShape::Prepare()
		P2ShapeID addSensor(const MultiPolygon& polygons, P2ShapeDef def = {}) &;

		/// @brief 準備済みの形状を 1 つのセンサーとして追加します。
		/// @param prepared 準備時の原点を物体の原点に合わせて配置する形状
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		P2ShapeID addSensor(const P2PreparedShape& prepared, P2ShapeDef def = {}) &;

		/// @brief 一時的な非所有参照からセンサーを追加します。
		/// @param shape 局所座標の図形または準備済みの形状
		/// @param def センサーの設定
		/// @return 追加したセンサーの ID
		template <std::same_as<P2BodyRef> Self, class Shape>
		P2ShapeID addSensor(this Self&& self, const Shape& shape, const P2ShapeDef& def = {})
			requires requires { self.addSensor(shape, def); };

		////////////////////////////////////////////////////////////////
		//
		//	接触
		//
		////////////////////////////////////////////////////////////////

		/// @brief ほかの物体と接触しているかを調べます。
		/// @return 固体同士の接触が 1 つ以上あれば true
		/// @remark 接触の照会には通知の設定は不要です。休眠中の接触や、わずかな隙間のある予測接触も含みます。
		/// 瞬間移動直後は次の物理更新まで以前の接触が残ることがあります。センサーの検出結果は P2ShapeRef::getOverlaps() で取得します。
		/// @remark 壁や天井を除いて接地を判定するには isGrounded() を使います。
		[[nodiscard]]
		bool isTouching() const;

		/// @brief 指定した物体と接触しているかを調べます。
		/// @param other 相手の物体の ID
		/// @return 相手と接触していれば true。自身、別のワールドの ID、無効な ID では false
		/// @see isTouching()
		[[nodiscard]]
		bool isTouching(P2BodyID other) const;

		/// @brief `player.isTouching(ground)` のように物体同士の接触を調べます。
		/// @param other 相手の物体
		/// @return `isTouching(other.id())` と同じ結果
		[[nodiscard]]
		bool isTouching(const P2BodyRef& other) const;

		/// @brief 接地しているかを調べます。
		/// @param filter 足場とみなす接触の条件
		/// @return 条件に合う接触が 1 つでもあれば true
		/// @remark 既定では水平面から 45° までの斜面も足場とみなします。休眠中も判定できます。
		/// 直前の物理更新で得た接触と現在の姿勢・速度を使います。瞬間移動や部品の変更後は次の物理更新を待ってください。
		/// @throws Error 上方向がゼロ、傾きの上限が範囲外、または間隔や速さの上限が負の場合
		/// @see P2GroundFilter, getGroundContact()
		[[nodiscard]]
		bool isGrounded(const P2GroundFilter& filter = {}) const;

		/// @brief 物体を支えている足場との接触を取得します。
		/// @param filter 足場とみなす接触の条件
		/// @return 条件に合う接触のうち最も上向きの面の 1 点。該当する接触がなければ `none`
		/// @remark `if (const auto floor = player.getGroundContact()) { player.setVelocityY(floor->velocity.y - 500); }`
		/// のように、移動する足場の速度を引き継いでジャンプできます。判定条件と例外は isGrounded() と共通です。
		[[nodiscard]]
		Optional<P2GroundContact> getGroundContact(const P2GroundFilter& filter = {}) const;

		/// @brief 接触している相手の物体 ID を取得します。
		/// @return 重複のない物体 ID の配列。順序は未規定です。
		/// @remark `for (const auto id : ground.getContactBodyIDs())` のように、複数の部品で接触している物体も 1 回ずつ処理できます。
		/// @see isTouching()
		[[nodiscard]]
		Array<P2BodyID> getContactBodyIDs() const;

		/// @brief 接触している相手の物体 ID を出力します。
		/// @param dst getContactBodyIDs() と同じ結果で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		std::span<const P2BodyID> getContactBodyIDs(Array<P2BodyID>& dst SIV3D_LIFETIMEBOUND) const;

		/// @brief 物体の接触を取得します。
		/// @return 子形状の組ごとの接触情報。通知を有効にしていない部品も含みます。
		/// @remark `for (const auto& contact : player.getContacts())` で接触を 1 件ずつ調べられます。
		/// @see isTouching(), P2Contact::getPoints()
		[[nodiscard]]
		Array<P2Contact> getContacts() const;

		/// @brief 物体の接触を出力します。
		/// @param dst getContacts() と同じ結果で上書きする配列
		/// @return 書き込み後の `dst` を参照する範囲。`dst` の変更・破棄まで有効です。
		/// @remark `for (const auto& contact : player.getContacts(buffer))` で配列を再利用できます。
		std::span<const P2Contact> getContacts(Array<P2Contact>& dst SIV3D_LIFETIMEBOUND) const;

		////////////////////////////////////////////////////////////////
		//
		//	描画
		//
		////////////////////////////////////////////////////////////////

		/// @brief センサーを除く部品を現在の姿勢で描画します。
		/// @param color 部品の色
		/// @remark 線分と折れ線は画面上で約 1 ピクセルの幅になります。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		const Self& draw(this const Self& self SIV3D_LIFETIMEBOUND, const ColorF& color = Palette::White);

		/// @brief 現在の姿勢で描画します。
		/// @param color 部品の色
		/// @return 描画した物体または非所有参照
		template <detail::P2MutableBody Self>
		Self draw(this Self&& self, const ColorF& color = Palette::White);

		/// @brief センサーを除く部品の輪郭を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @return `*this`
		template <detail::P2MutableBody Self>
		const Self& drawFrame(this const Self& self SIV3D_LIFETIMEBOUND, double thickness = 1.0, const ColorF& color = Palette::White);

		/// @brief 輪郭を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @return 描画した物体または非所有参照
		template <detail::P2MutableBody Self>
		Self drawFrame(this Self&& self, double thickness = 1.0, const ColorF& color = Palette::White);

		/// @brief センサーを除く部品の輪郭と、円の回転を示す半径線を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭と半径線の色
		/// @remark 半径線は円の中心から物体の局所 X 軸の正方向に引きます。多角形の分割線は描きません。
		/// @return `*this`
		template <detail::P2MutableBody Self>
		const Self& drawWireframe(this const Self& self SIV3D_LIFETIMEBOUND, double thickness = 1.0, const ColorF& color = Palette::White);

		/// @brief 輪郭と円の半径線を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭と半径線の色
		/// @return 描画した物体または非所有参照
		template <detail::P2MutableBody Self>
		Self drawWireframe(this Self&& self, double thickness = 1.0, const ColorF& color = Palette::White);

		/// @brief 円の半径線に別の色を指定して輪郭を描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @param radiusColor 円の中心から物体の局所 X 軸の正方向に引く線の色
		/// @return `*this`
		template <detail::P2MutableBody Self>
		const Self& drawWireframe(this const Self& self SIV3D_LIFETIMEBOUND, double thickness, const ColorF& color, const ColorF& radiusColor);

		/// @brief 輪郭と円の半径線を別の色で描画します。
		/// @param thickness 線幅（cm）。0 以下では何も描画しません。
		/// @param color 輪郭の色
		/// @param radiusColor 半径線の色
		/// @return 描画した物体または非所有参照
		template <detail::P2MutableBody Self>
		Self drawWireframe(this Self&& self, double thickness, const ColorF& color, const ColorF& radiusColor);

	private:

		friend class P2Body;
		friend class P2World;

		P2BodyRef() noexcept = default;
		P2BodyRef(const std::shared_ptr<detail::P2WorldState>& state, P2BodyID id) noexcept;
		P2BodyRef& operator =(const P2BodyRef&) = delete;
		[[nodiscard]]
		detail::P2WorldDetail& world() const;

		void setPosImpl(Vec2 pos);
		void setAngleImpl(double angle);
		void setTransformImpl(Vec2 pos, double angle);
		void setTargetTransformImpl(Vec2 pos, double angle);
		void stopTargetImpl();
		void setVelocityImpl(Vec2 velocity);
		void setVelocityXImpl(double x);
		void setVelocityYImpl(double y);
		void approachVelocityImpl(Vec2 target, double maxAcceleration);
		void approachVelocityXImpl(double target, double maxAcceleration);
		void approachVelocityYImpl(double target, double maxAcceleration);
		void setAngularVelocityImpl(double angularVelocity);
		void setLinearDampingImpl(double damping);
		void setAngularDampingImpl(double damping);
		void setFixedRotationImpl(bool fixed);
		void applyForceImpl(Vec2 force);
		void applyAccelerationImpl(Vec2 acceleration);
		void applyForceAtImpl(Vec2 force, Vec2 point);
		void applyTorqueImpl(double torque);
		void applyLinearImpulseImpl(Vec2 impulse);
		void applyVelocityChangeImpl(Vec2 deltaVelocity);
		void applyLinearImpulseAtImpl(Vec2 impulse, Vec2 point);
		void applyAngularImpulseImpl(double impulse);
		void setAwakeImpl(bool awake);
		void setEnabledImpl(bool enabled);

		void drawShapes(double thickness, const ColorF& color, const ColorF* radiusColor) const;

		std::shared_ptr<detail::P2WorldState> m_state;
		P2BodyID m_id;
	};
}

# include "detail/P2BodyRef.ipp"
# include "detail/P2BodyRefAdd.ipp"
