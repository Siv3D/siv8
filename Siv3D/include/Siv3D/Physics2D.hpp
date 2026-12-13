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

/// @file
/// @brief 2D 物理演算。長さは cm、等倍表示では 1 cm がシーン上の 1 ピクセルです。
/// @details P2World で物体を作り、返された P2Body を保持します。物理更新の回数は描画フレームごとに 0 回以上です。
/// @par 床の上で Space キーを押すとジャンプする例
/// @code
/// # include <Siv3D.hpp>
///
/// void Main()
/// {
///     P2World world;
///     auto clock = world.makeClock();
///     const auto floor = world.createStaticRect(RectF{ 100, 500, 600, 20 });
///     auto ball = world.createDynamicCircle({ 400, 100 }, 24);
///     bool jump = false;
///
///     while (System::Update())
///     {
///         jump |= KeySpace.down();
///         const auto frame = clock.advance(Scene::DeltaTime());
///         for (int32 i = 0; i < frame.count; ++i)
///         {
///             if (jump && ball.isGrounded())
///             {
///                 ball.setVelocityY(-500);
///             }
///             jump = false;
///             world.step();
///         }
///
///         floor.draw();
///         ball.draw(Palette::Orange);
///     }
/// }
/// @endcode
/// @see s3d::P2World, s3d::P2BodyRef, s3d::P2ShapeDef, s3d::P2StepEvents, s3d::P2SensorTracker

# pragma once
# include "Physics2D/P2World.hpp"
