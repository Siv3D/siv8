//-----------------------------------------------
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//-----------------------------------------------

# include "Siv3DTest.hpp"

namespace
{
	using SamplerInfo = ScopedRenderStates2D::SamplerStateInfo;
	constexpr uint32 LastSlot = (Graphics::TextureSlotCount - 1);
}

TEST_CASE("ScopedRenderStates2D.invalid_slot_preserves_state")
{
	const Array<SamplerInfo> initial{
		{ ShaderStage::Vertex, LastSlot, SamplerState::RepeatLinear },
		{ ShaderStage::Pixel, 0, SamplerState::ClampLinear },
	};
	const auto checkFailure = [&](const auto&... states)
	{
		const ScopedRenderStates2D outer{ BlendState::Opaque, RasterizerState::SolidCullBack, initial };
		CHECK_THROWS_AS((void)ScopedRenderStates2D{ states... }, Error);
		CHECK(Graphics2D::GetBlendState() == BlendState::Opaque);
		CHECK(Graphics2D::GetRasterizerState() == RasterizerState::SolidCullBack);
		CHECK(Graphics2D::GetVSSamplerState(LastSlot) == SamplerState::RepeatLinear);
		CHECK(Graphics2D::GetPSSamplerState(0) == SamplerState::ClampLinear);
	};

	for (const auto stage : { ShaderStage::Vertex, ShaderStage::Pixel })
	{
		CAPTURE(stage);
		const SamplerInfo invalid{ stage, Graphics::TextureSlotCount, SamplerState::ClampNearest };
		const Array<SamplerInfo> batch{
			{ ShaderStage::Vertex, LastSlot, SamplerState::MirrorNearest },
			{ ShaderStage::Pixel, 0, SamplerState::RepeatNearest },
			invalid,
		};

		checkFailure(invalid);
		checkFailure(BlendState::Additive, invalid);
		checkFailure(invalid, RasterizerState::WireframeCullNone);
		checkFailure(RasterizerState::WireframeCullNone, invalid, BlendState::Additive);
		checkFailure(batch);
		checkFailure(batch, BlendState::Additive);
		checkFailure(RasterizerState::WireframeCullNone, batch);
		checkFailure(BlendState::Additive, RasterizerState::WireframeCullNone, batch);
	}
}

TEST_CASE("ScopedRenderStates2D.nested_samplers_restore_each_stage")
{
	const BlendState blend = Graphics2D::GetBlendState();
	const RasterizerState rasterizer = Graphics2D::GetRasterizerState();
	const SamplerState vs = Graphics2D::GetVSSamplerState(LastSlot);
	const SamplerState ps = Graphics2D::GetPSSamplerState(LastSlot);
	{
		const ScopedRenderStates2D outer{ SamplerInfo{ ShaderStage::Pixel, LastSlot, SamplerState::RepeatLinear } };
		CHECK(Graphics2D::GetPSSamplerState(LastSlot) == SamplerState::RepeatLinear);
		{
			const Array<SamplerInfo> samplers{
				{ ShaderStage::Vertex, LastSlot, SamplerState::RepeatNearest },
				{ ShaderStage::Pixel, LastSlot, SamplerState::ClampNearest },
			};
			const ScopedRenderStates2D inner{ samplers, RasterizerState::WireframeCullNone, BlendState::Additive };
			CHECK(Graphics2D::GetBlendState() == BlendState::Additive);
			CHECK(Graphics2D::GetRasterizerState() == RasterizerState::WireframeCullNone);
			CHECK(Graphics2D::GetVSSamplerState(LastSlot) == SamplerState::RepeatNearest);
			CHECK(Graphics2D::GetPSSamplerState(LastSlot) == SamplerState::ClampNearest);
		}
		CHECK(Graphics2D::GetBlendState() == blend);
		CHECK(Graphics2D::GetRasterizerState() == rasterizer);
		CHECK(Graphics2D::GetVSSamplerState(LastSlot) == vs);
		CHECK(Graphics2D::GetPSSamplerState(LastSlot) == SamplerState::RepeatLinear);
	}
	CHECK(Graphics2D::GetPSSamplerState(LastSlot) == ps);
}
