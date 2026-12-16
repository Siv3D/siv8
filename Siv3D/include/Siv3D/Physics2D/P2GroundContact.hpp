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
# include "P2ShapeInfo.hpp"
# include "../MathConstants.hpp"
# include "../PointsAndVectors.hpp"

namespace s3d
{
	/// @brief 足場とみなす接触の条件
	/// @remark 通知の設定にかかわらず、物理更新で得た固体同士の接触を調べます。センサーは対象外です。
	/// 接触面の傾き、面の間隔、離れる速さのすべてが指定した上限以下のときに接地と判定します。
	/// 隙間の上限を大きくしても、接触候補に含まれない床は検出できません。
	/// @see P2BodyRef::isGrounded(), P2BodyRef::getGroundContact()
	struct P2GroundFilter
	{
		/// @brief 上方向を示すゼロでないベクトル。長さは問いません。既定では画面の上方向です。
		Vec2 up{ 0, -1 };

		/// @brief 足場からの法線と上方向のなす角の上限（rad、0 以上 π/2 未満）。既定は 45° です。
		/// @remark 法線の丸め誤差を考慮し、境界で 0.001° までのずれを許容します。垂直な壁は除きます。
		double maxSlope = Math::QuarterPi;

		/// @brief 面の間に許容する隙間（cm、0 以上）。既定は 0.5 cm です。
		double maxSeparation = 0.5;

		/// @brief 接地点で足場から法線方向へ離れる速さの上限（cm/s、0 以上）
		/// @remark ジャンプ直後に前回の接触が残っていても、上限を超えて離れていれば接地と判定しません。
		double maxSeparatingSpeed = 1.0;
	};

	/// @brief 足場との接触。物体 ID、部品 ID、子形状の番号、タグはいずれも足場側の情報です。
	/// @see P2BodyRef::getGroundContact(), P2ShapeRef::getGroundContact()
	struct P2GroundContact : P2ShapeInfo
	{
		/// @brief 足場側の接触位置の推定値（世界座標、cm）
		Vec2 point{ 0, 0 };

		/// @brief 足場から調べた物体へ向かう単位法線
		Vec2 normal{ 0, 0 };

		/// @brief 接地点での足場の速度（世界座標、cm/s）
		/// @remark 足場の移動と回転を含みます。コンベアの表面速度 `P2Surface::tangentSpeed` は含みません。
		Vec2 velocity{ 0, 0 };

		/// @brief 同じ接地点での物体の速度から足場の速度を引いた値（世界座標、cm/s）
		Vec2 relativeVelocity{ 0, 0 };

		/// @brief 接触点での面の間隔の推定値（cm）。負の値はめり込みを表します。
		double separation = 0.0;
	};
}
