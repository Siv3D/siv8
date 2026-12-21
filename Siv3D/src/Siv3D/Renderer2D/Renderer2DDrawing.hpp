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
# include "IRenderer2D.hpp"
# include "Renderer2DDrawSubmission.hpp"

namespace s3d
{
	// 描画の入口を共通化し、バッファの確保とコマンドの記録先はバックエンドごとに静的に決める。
	template <class Renderer>
	class SIV3D_NOVTABLE Renderer2DDrawing : public ISiv3DRenderer2D
	{
		friend Renderer;

		Renderer2DDrawing() = default;

	public:

		void addProceduralVertices(const uint32 vertexCount) override
		{
			auto& renderer = backend();
			Renderer2DDrawSubmission::SubmitProcedural(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, vertexCount);
		}

		void addRect(const FloatRect& rect, const Float4& color) override
		{
			drawRect(rect, color);
		}

		void addRect(const FloatRect& rect, const Float4(&colors)[4]) override
		{
			drawRect(rect, colors);
		}

		void addRect(const FloatRect& rect, const PatternParameters& pattern) override
		{
			if (const auto indexCount = Vertex2DBuilder::BuildRect(bufferCreator(), rect, pattern.primaryColor))
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitPattern(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount, pattern);
			}
		}

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4& color) override
		{
			drawTexturedQuad(texture, quad, uv, color);
		}

		void addTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Float4(&colors)[4]) override
		{
			drawTexturedQuad(texture, quad, uv, colors);
		}

	private:

		[[nodiscard]]
		Renderer& backend() noexcept
		{
			return static_cast<Renderer&>(*this);
		}

		// BufferCreatorFunc は非所有なので、呼び出し式の終わりまで生きるラムダを返す。
		[[nodiscard]]
		auto bufferCreator() noexcept
		{
			return [this](const uint16 vertexCount, const uint32 indexCount)
			{
				return backend().createBuffer(vertexCount, indexCount);
			};
		}

		template <class Colors>
		void drawRect(const FloatRect& rect, const Colors& colors)
		{
			if (const auto indexCount = Vertex2DBuilder::BuildRect(bufferCreator(), rect, colors))
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitShape(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount);
			}
		}

		template <class Colors>
		void drawTexturedQuad(const Texture& texture, const FloatQuad& quad, const FloatRect& uv, const Colors& colors)
		{
			checkRenderTargetFeedback(texture);
			if (const auto indexCount = Vertex2DBuilder::BuildTexturedQuad(bufferCreator(), quad, uv, colors))
			{
				auto& renderer = backend();
				Renderer2DDrawSubmission::SubmitTexture(renderer.m_commandManager, renderer.m_engineShader, renderer.m_currentCustomShader, indexCount, texture);
			}
		}
	};
}
