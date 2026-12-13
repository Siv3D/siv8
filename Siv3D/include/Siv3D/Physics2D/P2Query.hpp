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
# include "P2Geometry.hpp"
# include "../Ray2D.hpp"

namespace s3d
{
	/// @brief 空間検索に含める形状の種類
	enum class P2QueryTarget : uint8
	{
		/// @brief 固体とセンサー
		All,

		/// @brief 固体のみ
		Solids,

		/// @brief センサーのみ
		Sensors,
	};

	/// @brief 空間検索とキャストで使用する検索条件
	/// @remark 互いの category と相手の mask に共通のビットがある形状を対象にします。衝突グループや衝突判定関数は適用しません。
	/// @remark `excludeShape` は部品のすべての子形状を除外します。`overlapBodies()` は条件に合う子形状を持つ物体を 1 回ずつ返します。
	/// @par 自分以外の固体を吹き飛ばす
	/// @code
	/// P2World world;
	/// const auto player = world.createDynamicCircle({ 400, 300 }, 20);
	/// const auto box = world.createDynamicRect({ 450, 300 }, 30);
	/// const Circle area{ player.getPos(), 120 };
	/// const P2QueryFilter filter{ .target = P2QueryTarget::Solids, .excludeBody = player.id() };
	/// for (auto& body : world.overlapBodies(area, filter))
	/// {
	///     body.applyVelocityChange((body.getWorldCenter() - area.center).withLength(450));
	/// }
	/// @endcode
	/// @remark 検索を繰り返すときは `Array<P2BodyRef> buffer;` を用意し、`world.overlapBodies(area, buffer, filter)` で配列を再利用できます。
	/// @see P2World::overlapBodies(), P2World::findNearest(), P2World::shapeCast()
	struct P2QueryFilter
	{
		/// @brief 検索側のカテゴリ
		uint64 category = ~uint64{ 0 };

		/// @brief 検索対象のカテゴリ
		uint64 mask = ~uint64{ 0 };

		/// @brief 検索対象の種類
		P2QueryTarget target = P2QueryTarget::All;

		/// @brief 検索から除く物体の ID。既定では除外しません。
		P2BodyID excludeBody{};

		/// @brief 検索から除く部品の ID。既定では除外しません。
		P2ShapeID excludeShape{};
	};

	/// @brief 最も近い形状の検索結果。物体・部品の ID、子形状の番号とタグを含みます。
	/// @see P2World::findNearest()
	struct P2NearestHit : P2ShapeInfo
	{
		/// @brief 検索位置に最も近い形状上の点（世界座標、cm）。形状の内部から検索した場合は検索位置そのもの
		Vec2 point{ 0, 0 };

		/// @brief 検索位置から `point` までの距離（cm）
		double distance = 0;
	};

	/// @brief レイの衝突結果。物体・部品の ID、子形状の番号とタグを含みます。
	struct P2RaycastHit : P2ShapeInfo
	{
		/// @brief 衝突位置（世界座標、cm）
		Vec2 point{ 0, 0 };

		/// @brief 衝突面の法線
		Vec2 normal{ 0, 0 };

		/// @brief 最大距離に対する衝突距離の割合
		double fraction = 0;

		/// @brief 始点から衝突位置までの距離（cm）
		double distance = 0;
	};

	/// @brief 形状キャストの衝突結果。物体・部品の ID、子形状の番号とタグを含みます。
	struct P2ShapeCastHit : P2ShapeInfo
	{
		/// @brief 衝突位置の推定値（世界座標、cm）
		Vec2 point{ 0, 0 };

		/// @brief 相手の表面の外向き法線。開始時から重なっている場合はゼロベクトル
		Vec2 normal{ 0, 0 };

		/// @brief 指定した移動量のうち衝突までに進む割合
		double fraction = 0;

		/// @brief 衝突までの移動距離（cm）
		double distance = 0;
	};

	/// @brief キャストの結果を受け取った後の探索方法
	enum class P2CastAction : uint8
	{
		/// @brief 現在の範囲で探索を続けます。
		Continue,

		/// @brief 今回の衝突位置までに探索範囲を短縮します。距離が 0 の場合は終了します。
		Clip,

		/// @brief 探索を終了します。
		Stop,
	};
}
