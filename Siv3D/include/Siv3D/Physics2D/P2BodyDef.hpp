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
# include "../PointsAndVectors.hpp"

namespace s3d
{
	/// @brief 物体の種類
	enum class P2BodyType : uint8
	{
		/// @brief 動かない地形など
		Static,

		/// @brief 速度を指定して動かす床など
		Kinematic,

		/// @brief 力や衝突で動く物体
		Dynamic,
	};

	/// @brief 静的物体（`P2BodyType::Static`）
	inline constexpr P2BodyType P2Static = P2BodyType::Static;

	/// @brief 運動学的物体（`P2BodyType::Kinematic`）
	inline constexpr P2BodyType P2Kinematic = P2BodyType::Kinematic;

	/// @brief 動的物体（`P2BodyType::Dynamic`）
	inline constexpr P2BodyType P2Dynamic = P2BodyType::Dynamic;

	/// @brief 物体の生成設定。座標は右向きが +X、下向きが +Y、角度は時計回りが正です。
	/// @remark 静的物体、または `isAwake` や `isEnabled` が false の物体の初速度と初期角速度は 0 にしてください。
	/// @remark 移動や回転を固定する場合、対応する初速度の成分や角速度は 0 にしてください。
	struct P2BodyDef
	{
		/// @brief 物体の種類。動的物体には正の質量が必要です。
		P2BodyType type = P2Static;

		/// @brief 物体の原点の世界座標（cm）
		Vec2 pos{ 0, 0 };

		/// @brief 回転角（rad）
		double angle = 0.0;

		/// @brief 重心の初速度（cm/s）
		Vec2 velocity{ 0, 0 };

		/// @brief 初期角速度（rad/s）
		double angularVelocity = 0.0;

		/// @brief 並進速度の減衰係数（0 以上）。0 で減衰しません。
		double linearDamping = 0.0;

		/// @brief 角速度の減衰係数（0 以上）。0 で減衰しません。
		double angularDamping = 0.0;

		/// @brief 重力加速度に掛ける倍率。0 で重力を無効にします。
		double gravityScale = 1.0;

		/// @brief 休眠の判定に使う速度の閾値（cm/s、0 以上）
		double sleepThreshold = 5.0;

		/// @brief 連続衝突判定を開始する移動量の目安。物体の大きさに対する比率（0 以上）です。
		double safetyFactor = 0.5;

		/// @brief 世界座標の X 方向の移動を固定します。
		bool lockX = false;

		/// @brief 世界座標の Y 方向の移動を固定します。
		bool lockY = false;

		/// @brief 回転を固定します。
		bool lockRotation = false;

		/// @brief ワールドで休眠が有効な場合、この物体の休眠を許可します。
		bool enableSleep = true;

		/// @brief 物体を起きた状態で生成するか。`enableSleep` が false のときは休眠から開始できません。
		bool isAwake = true;

		/// @brief 物理演算と空間検索の対象にします。
		bool isEnabled = true;

		/// @brief ほかの動的物体や運動学的物体との高速な衝突も検査します。相手も `isBullet` が true の場合を除きます。
		bool isBullet = false;

		/// @brief 静止中などの接触面の再計算を省きます。
		bool enableContactRecycling = true;

		/// @brief すべての固体部品で `P2World::setContactRule()` の判定関数を使います。動的物体でのみ有効にできます。
		/// @remark 有効にすると `enableContactRecycling` の設定にかかわらず接触面を再計算します。
		bool useContactRule = false;
	};
}
