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
# include <Siv3D/Common.hpp>
# include <cmath>
# include <Siv3D/GradientRamp.hpp>
# include <Siv3D/LineStyle.hpp>
# include <Siv3D/SamplerState.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Pattern/PatternParameters.hpp>
# include "Vertex2DBuilder.hpp"

namespace s3d
{
	class Texture;

	namespace Renderer2DDrawSubmission
	{
		// Vertex IDs start at zero for each call. No engine VS or geometry buffers are used.
		template <class CommandManager, class EngineShader, class CustomShader>
		inline void SubmitProcedural(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom, const uint32 vertexCount)
		{
			SIV3D_ASSERT(custom.vs && vertexCount && ((vertexCount % 3) == 0));
			if (not custom.ps)
			{
				commands.pushEnginePS(shaders.psShape);
			}

			commands.pushProceduralDraw(vertexCount);
		}

		// Call after a successful build with a nonzero index count.
		template <class CommandManager, class EngineShader, class CustomShader>
		inline void SubmitShape(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom, const uint32 indexCount)
		{
			if (not custom.vs)
			{
				commands.pushEngineVS(shaders.vsShape);
			}

			if (not custom.ps)
			{
				commands.pushEnginePS(shaders.psShape);
			}

			commands.pushDraw(indexCount);
		}

		template <bool UseUV = false, class CommandManager, class EngineShader, class CustomShader>
		inline void SubmitPattern(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom, const uint32 indexCount, const PatternParameters& pattern)
		{
			if (not custom.vs)
			{
				commands.pushEngineVS(UseUV ? shaders.vsShape : shaders.vsPattern);
			}

			if (not custom.ps)
			{
				commands.pushEnginePS(shaders.getPatternShader(pattern.type));
			}

			commands.pushPatternParameter(pattern.toFloat4Array());
			commands.pushDraw(indexCount);
		}

		// 配置係数を格納した頂点は専用の VS と PS でのみ描く。呼び出し側のシェーダーと PS b2 は復元する。
		template <class CommandManager, class EngineShader, class CustomShader>
		inline void SubmitGradientRamp(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom,
			const uint32 indexCount, const auto& gradient, const auto vs)
		{
			const uint32 previous = commands.beginGradientRamp(gradient.data);
			const ScopeExit restore{ [&]
			{
				commands.endGradientRamp(previous);
				if (custom.vs)
				{
					commands.pushCustomVS(*custom.vs);
				}
				if (custom.ps)
				{
					commands.pushCustomPS(*custom.ps);
				}
			} };

			commands.pushEngineVS(vs);
			commands.pushEnginePS((gradient.interpolation == ColorInterpolation::OKLab) ? shaders.psGradientRampOKLab : shaders.psGradientRamp);
			commands.pushDraw(indexCount);
		}

		// Resolve an owned texture after shader selection, without extending its live range.
		template <class CommandManager, class EngineShader, class CustomShader, class TextureGetter>
		inline void SubmitTextureFrom(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom, const uint32 indexCount, TextureGetter&& getTexture)
		{
			if (not custom.vs)
			{
				commands.pushEngineVS(shaders.vsShape);
			}

			if (not custom.ps)
			{
				commands.pushEnginePS(shaders.psTexture);
			}

			commands.pushPSTexture(0, getTexture());
			commands.pushDraw(indexCount);
		}

		template <class CommandManager, class EngineShader, class CustomShader>
		inline void SubmitTexture(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom, const uint32 indexCount, const Texture& texture)
		{
			SubmitTextureFrom(commands, shaders, custom, indexCount, [&texture]() -> const Texture& { return texture; });
		}

		template <class CommandManager, class EngineShader, class CustomShader>
		inline void SubmitShadow(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom,
			const uint32 indexCount, const Texture& texture)
		{
			if (not indexCount)
			{
				return;
			}

			// The atlas extends the inner fan past V = 1. The built-in PS needs
			// clamped linear sampling, while a custom PS owns its sampler.
			constexpr SamplerState clamp = SamplerState::ClampLinear;
			const SamplerState previous = commands.getCurrentPSSamplerState(0);
			if (custom.ps || (previous == clamp))
			{
				SubmitTexture(commands, shaders, custom, indexCount, texture);
				return;
			}

			// The next shadow can cancel the pending restore before it is recorded.
			commands.pushPSSamplerState(clamp, 0);
			const ScopeExit restore{ [&] { commands.pushPSSamplerState(previous, 0); } };
			SubmitTexture(commands, shaders, custom, indexCount, texture);
		}

		template <class CommandManager, class EngineShader, class CustomShader>
		inline void AddShadow(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom,
			const BufferCreatorFunc& allocate, const Texture& texture, const MSAASampleCount samples,
			const Float2& center, const Float2& halfSize, const float radius, const float blur, const Float4& color, const bool fill)
		{
			const auto indexCount = Vertex2DBuilder::BuildShadow(allocate, center, halfSize, radius, blur, color, fill,
				commands.getCurrentRasterScaling(), commands.getShadowMinScaling(center, halfSize), samples);
			SubmitShadow(commands, shaders, custom, indexCount, texture);
		}

		template <class CommandManager, class EngineShader, class CustomShader>
		inline void AddRotatedShadow(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom,
			const BufferCreatorFunc& allocate, Array<Vertex2D>& scratch, const Texture& texture, const MSAASampleCount samples,
			const Float2& center, const Float2& halfSize, const Float2& axis, const float radius, const float blur, const Float4& color, const bool fill)
		{
			// Bound the unblurred, rotated shape for the perspective scale estimate.
			const Float2 a{ std::abs(axis.x), std::abs(axis.y) };
			const Float2 bounds{ a.x * halfSize.x + a.y * halfSize.y, a.y * halfSize.x + a.x * halfSize.y };
			const auto indexCount = Vertex2DBuilder::BuildRotatedShadow(allocate, scratch, center, halfSize, axis,
				radius, blur, color, fill, commands.getCurrentRasterScaling(), commands.getShadowMinScaling(center, bounds), samples);
			SubmitShadow(commands, shaders, custom, indexCount, texture);
		}

		template <class CommandManager, class EngineShader, class CustomShader>
		// Keep shader-field address calculations folded into the caller's switch table.
		SIV3D_ALWAYS_INLINE
		inline void SubmitStyledLine(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom, const uint32 indexCount, const LineStyle& style)
		{
			if (not custom.vs)
			{
				commands.pushEngineVS(shaders.vsShape);
			}

			if (not custom.ps)
			{
				switch (style.type)
				{
				case LinePattern::Solid:
					commands.pushEnginePS(shaders.psShape);
					break;
				case LinePattern::Dotted:
					commands.pushEnginePS(shaders.psLineDot);
					break;
				case LinePattern::Dashed:
					commands.pushEnginePS(shaders.psLineDash);
					break;
				case LinePattern::LongDash:
					commands.pushEnginePS(shaders.psLineLongDash);
					break;
				case LinePattern::DashDot:
					commands.pushEnginePS(shaders.psLineDashDot);
					break;
				case LinePattern::RoundDot:
					commands.pushEnginePS(shaders.psLineRoundDot);
					break;
				}
			}

			commands.pushDraw(indexCount);
		}

		// The fitted UV encoding and its shader pair must be selected together.
		template <class CommandManager, class EngineShader, class CustomShader>
		inline void AddStyledLine(CommandManager& commands, const EngineShader& shaders, const CustomShader& custom,
			const BufferCreatorFunc& allocate, const LineStyle& style, const Float2& start, const Float2& end,
			const float thickness, const Float4(&colors)[2])
		{
			const bool fitted = ((style.type == LinePattern::RoundDot) && (style.cap != LineCap::Flat) && !custom.vs && !custom.ps);
			const auto indexCount = Vertex2DBuilder::BuildLine(allocate, style, start, end, thickness, colors, commands.getCurrentRasterScaling(), fitted);
			if (not indexCount)
			{
				return;
			}

			if (fitted)
			{
				commands.pushEngineVS(shaders.vsFittedRoundDot);
				commands.pushEnginePS(shaders.psFittedRoundDot);
				commands.pushDraw(indexCount);
			}
			else
			{
				SubmitStyledLine(commands, shaders, custom, indexCount, style);
			}
		}
	}
}
