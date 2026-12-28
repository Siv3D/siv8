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
# include <Siv3D/Graphics2D.hpp>
# include <Siv3D/ScopedColorAdd2D.hpp>
# include <Siv3D/ScopedColorMul2D.hpp>
# include <Siv3D/ScopedQuadWarp2D.hpp>
# include <Siv3D/ScopedRenderStates2D.hpp>
# include <Siv3D/ScopedScissorRect2D.hpp>
# include <Siv3D/Transformer2D.hpp>

namespace s3d::detail
{
	// Default2D retains destination alpha. Color layers and shadow masks also need source-over alpha.
	inline constexpr BlendState LayerCaptureBlend = BlendState::Default2D
		.sourceAlpha(BlendFactor::One).destinationAlpha(BlendFactor::OneMinusSourceAlpha);

	struct ScopedLayerShaders
	{
		const Optional<VertexShader> vs = Graphics2D::GetCustomVertexShader();
		const Optional<PixelShader> ps = Graphics2D::GetCustomPixelShader();

		ScopedLayerShaders()
		{
			if (vs) { Graphics2D::Internal::SetCustomVertexShader(none); }
			if (ps) { Graphics2D::Internal::SetCustomPixelShader(none); }
		}

		~ScopedLayerShaders()
		{
			if (ps) { Graphics2D::Internal::SetCustomPixelShader(ps); }
			if (vs) { Graphics2D::Internal::SetCustomVertexShader(vs); }
		}
	};

	// Keep slot 0 and the optional shaders on the stack, without constructing empty shader assets.
	struct ScopedLayerState
	{
		const ScopedColorAdd2D colorAdd;
		const ScopedRenderStates2D states;
		const SamplerState sampler = Graphics2D::GetPSSamplerState();
		const ScopedLayerShaders shaders{};

		explicit ScopedLayerState(const BlendState& blend, const Float3& add = Float3::Zero(),
			const SamplerState& sampling = SamplerState::ClampLinear)
			: colorAdd{ add, ScopedColorAdd2D::Target::Set }
			, states{ blend, RasterizerState::Default2D }
		{
			Graphics2D::Internal::SetPSSamplerState(0, sampling);
		}

		~ScopedLayerState()
		{
			Graphics2D::Internal::SetPSSamplerState(0, sampler);
		}
	};

	// Apply the caller's transforms, colors and clipping only when compositing the layer.
	struct ScopedLayerCapture
	{
		const ScopedLayerState state;
		const Transformer2D local{ Mat3x2::Identity(), Transformer2D::Target::SetLocal };
		const Transformer2D camera;
		const ScopedQuadWarp2D warp{ Mat3x3::Identity(), ScopedQuadWarp2D::Target::Set };
		const ScopedColorMul2D mul{ 1.0, ScopedColorMul2D::Target::Set };
		const ScopedScissorRect2D scissor{ none };

		ScopedLayerCapture(const BlendState& blend, const Mat3x2& transform,
			const SamplerState& sampling = SamplerState::ClampLinear)
			: state{ blend, Float3::Zero(), sampling }
			, camera{ transform, Transformer2D::Target::SetCamera } {}
	};
}
