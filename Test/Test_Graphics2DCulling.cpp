//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"
# include "../Siv3D/src/Siv3D/Engine/Siv3DEngine.hpp"
# include "../Siv3D/src/Siv3D/EngineShader/IEngineShader.hpp"
# include "../Siv3D/src/Siv3D/Renderer2D/Culling2D.hpp"
# include <type_traits>

namespace
{
	struct CullingState
	{
		ScopedRenderTarget2D target{ none };
		Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		Transformer2D camera{ Mat3x2::Identity(), Transformer2D::Target::SetCamera };
		ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		ScopedCustomShader2D shaders{ VertexShader{}, PixelShader{} };
	};
}

TEST_CASE("Graphics2DCulling.scope_move_flush_and_contact")
{
	STATIC_REQUIRE_FALSE(std::is_copy_constructible_v<ScopedCullingRect2D>);
	STATIC_REQUIRE(std::is_nothrow_move_constructible_v<ScopedCullingRect2D>);
	const CullingState state;
	const RectF outside{ 0, 1, 2, 3 };
	CHECK_FALSE(Graphics2D::GetCullingRect());
	CHECK_FALSE(Graphics2D::IsCulled(outside));
	{
		ScopedCullingRect2D scope{ Rect{ 10, 20, 30, 40 } };
		const ScopedCullingRect2D moved{ std::move(scope) };
		const ScopedCullingRect2D inert;
		CHECK(Graphics2D::GetCullingRect() == RectF{ 10, 20, 30, 40 });
		CHECK(Graphics2D::IsCulled(outside));
		CHECK_FALSE(Graphics2D::IsCulled(RectF{ 0, 10, 10, 10 }));
		CHECK_FALSE(Graphics2D::IsCulled(RectF{ 40, 60, 0, 0 }));
		CHECK_FALSE(Graphics2D::IsCulled(RectF{ 30, 60, 4, 0 }));
		CHECK(Graphics2D::IsCulled(RectF{ 41, 20, 0, 0 }));
		{
			const ScopedCullingRect2D replace{ outside };
			const ScopedScissorRect2D scissor{ Rect{ 30, 30, 4, 4 } };
			Graphics2D::Flush();
			CHECK(Graphics2D::GetCullingRect() == outside);
			CHECK_FALSE(Graphics2D::IsCulled(outside));
			const ScopedCullingRect2D disabled{ none };
			CHECK_FALSE(Graphics2D::GetCullingRect());
			CHECK_FALSE(Graphics2D::IsCulled(RectF{ 80, 90, 1, 1 }));
		}
		CHECK(Graphics2D::IsCulled(outside));
	}
	CHECK_FALSE(Graphics2D::GetCullingRect());
}

TEST_CASE("Graphics2DCulling.fixed_viewport_coordinates_use_current_local_then_camera")
{
	const CullingState state;
	const ScopedViewport2D viewport{ Rect{ 100, 200, 160, 120 } };
	const RectF view{ 42, 32, 6, 6 }, p{ 2, 2, 0, 0 };
	const ScopedCullingRect2D scope{ view };
	CHECK(Graphics2D::IsCulled(p));
	{
		const Transformer2D camera{ Mat3x2::Scale(2), Transformer2D::Target::SetCamera };
		CHECK(Graphics2D::IsCulled(p));
		{
			const Transformer2D local{ Mat3x2::Translate(20, 15) };
			CHECK_FALSE(Graphics2D::IsCulled(p));
			CHECK(Graphics2D::GetCullingRect() == view);
		}
		CHECK(Graphics2D::IsCulled(p));
	}
	CHECK_FALSE(Graphics2D::IsCulled(view));
}

TEST_CASE("Graphics2DCulling.reflection_shear_rotation_and_singular_transforms")
{
	const RectF local{ -3, -4, 10, 12 };
	for (const auto& transform : { Mat3x2::Scale(-2, 0.5), Mat3x2::Rotate(0.73),
		Mat3x2{ 1, 3, -2, 1, 55, -10 }, Mat3x2::Scale(0, -1), Mat3x2::Scale(0) })
	{
		for (const Vec2 point : { local.tl(), local.tr(), local.bl(), local.br(), local.center() })
		{
			const Vec2 projected = transform.transformPoint(point);
			for (const Vec2 side : { Vec2{ 0, 0 }, Vec2{ -1, -1 } })
			{
				const s3d::detail::Culling2D culling{ RectF{ (projected + side), 1 }, transform };
				CHECK_FALSE(culling.isCulled(-3, -4, 7, 8));
			}
		}
		const s3d::detail::Culling2D farAway{ RectF{ 200, 300, 1 }, transform };
		CHECK(farAway.isCulled(-3, -4, 7, 8));
	}
}

TEST_CASE("Graphics2DCulling.unsupported_transforms_and_explicit_empty")
{
	const CullingState state;
	const RectF view{ 0, 0, 30, 40 }, outside{ 100, 120, 10, 10 };
	const ScopedCullingRect2D scope{ view };
	{
		const ScopedQuadWarp2D warp{ Mat3x3{ Mat3x2::Translate(5, 6) }, ScopedQuadWarp2D::Target::Set };
		CHECK(Graphics2D::GetCullingRect() == view);
		CHECK_FALSE(Graphics2D::IsCulled(outside));
		const ScopedCullingRect2D empty{ RectF{ 0, 0, 0, 20 } };
		CHECK(Graphics2D::IsCulled(view));
	}
	CHECK(Graphics2D::IsCulled(outside));
	const auto& engine = *SIV3D_ENGINE(EngineShader);
	{
		const ScopedCustomShader2D shader{ engine.getVS(EngineVS::Shape2D) };
		CHECK_FALSE(Graphics2D::IsCulled(outside));
		CHECK(Graphics2D::GetCullingRect() == view);
		const ScopedCullingRect2D empty{ RectF{ 0, 0, 10, -1 } };
		CHECK(Graphics2D::IsCulled(view));
	}
	const ScopedCustomShader2D shader{ engine.getPS(EnginePS::Shape2D) };
	CHECK(Graphics2D::IsCulled(outside));
}

TEST_CASE("Graphics2DCulling.viewport_and_target_scope_reset_and_restore")
{
	const CullingState state;
	const RenderTexture a{ Size{ 40, 20 } }, b{ Size{ 40, 20 } };
	const ScopedRenderTarget2D outer{ a };
	const RectF view{ 1, 2, 20, 10 };
	const ScopedCullingRect2D culling{ view };
	{
		const ScopedViewport2D inertViewport;
		const ScopedRenderTarget2D inertTarget;
		CHECK(Graphics2D::GetCullingRect() == view);
		ScopedViewport2D replace{ none };
		const ScopedViewport2D moved{ std::move(replace) };
		CHECK_FALSE(Graphics2D::GetCullingRect());
		const ScopedCullingRect2D inner{ RectF{ 1, 2, 3, 4 } };
		const ScopedViewport2D viewport{ Rect{ 4, 4, 8, 8 } };
		CHECK_FALSE(Graphics2D::GetCullingRect());
	}
	CHECK(Graphics2D::GetCullingRect() == view);
	{
		ScopedRenderTarget2D same{ a };
		const ScopedRenderTarget2D moved{ std::move(same) };
		CHECK_FALSE(Graphics2D::GetCullingRect());
		const ScopedCullingRect2D inner{ view };
		const ScopedRenderTarget2D scene{ none };
		CHECK_FALSE(Graphics2D::GetCullingRect());
	}
	CHECK(Graphics2D::GetCullingRect() == view);
	{
		const ScopedRenderTarget2D other{ b };
		CHECK_FALSE(Graphics2D::GetCullingRect());
	}
	CHECK_THROWS_AS(ScopedRenderTarget2D{ RenderTexture{} }, Error);
	CHECK(Graphics2D::GetCullingRect() == view);
}

TEST_CASE("Graphics2DCulling.debug_frames_survive_rejection_and_preserve_scope")
{
	const CullingState state;
	const ScopedScissorRect2D scissor{ none };
	const RenderTexture texture{ Size{ 160, 120 }, Palette::Black };
	Trail trail{ 1s };
	trail.add({ 60, 60 }).add({ 98, 60 });
	const RectF view{ 0, 0, 8, 8 };
	{
		const ScopedRenderTarget2D target{ texture };
		const ScopedCullingRect2D culling{ view };
		CHECK(&trail.draw(10).drawBounds(10) == &trail);
		CHECK(Graphics2D::GetCullingRect() == view);
		CHECK(Graphics2D::IsCulled(RectF{ 40, 40, 78, 40 }));
	}
	Image image;
	REQUIRE(texture.readAsImage(image));
	// The frame includes the default maxScale of 2 even though no ribbon was drawn.
	CHECK(image[40][80] != Palette::Black);
	CHECK(image[50][80] == Palette::Black);
	CHECK(image[60][80] == Palette::Black);
}

TEST_CASE("Graphics2DCulling.logical_scene_and_batching_across_scope_changes")
{
	const CullingState state;
	const SceneConfig config = Scene::GetConfig();
	const ScopeExit restore{ [&] { Scene::Configure(config); } };
	Scene::Configure(SceneConfig::Fixed({ 160, 120 }, SceneResolutionMode::Display));
	REQUIRE(System::Update());
	const ScopedCullingRect2D scope{ Scene::Rect() };
	CHECK_FALSE(Graphics2D::IsCulled(RectF{ 159, 119, 2, 2 }));
	CHECK(Graphics2D::IsCulled(RectF{ 170, 120, 10, 10 }));
	Rect{ 0, 0, 8, 8 }.draw();
	{
		const ScopedCullingRect2D smaller{ RectF{ 8, 0, 8, 8 } };
		Rect{ 8, 0, 8, 8 }.draw();
	}
	Rect{ 16, 0, 8, 8 }.draw();
	REQUIRE(System::Update());
	CHECK(Profiler::GetFrameMetrics().drawCalls == 1);
	CHECK(Profiler::GetFrameMetrics().triangleCount == 6);
	CHECK(Graphics2D::GetCullingRect() == RectF{ 0, 0, 160, 120 });
}
