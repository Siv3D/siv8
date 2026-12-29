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

# include <Siv3D/Graphics2D.hpp>
# include <limits>
# include <Siv3D/Graphics.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/Mat3x3.hpp>
# include <Siv3D/TextStyle.hpp>
# include <Siv3D/Renderer2D/Culling2D.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace
	{
		static void ValidateConstantBufferSlot(const uint32 slot)
		{
			if ((slot < 2) || (Graphics::ConstantBufferSlotCount <= slot))
			{
				throw Error{ "Constant buffer slot must be in [2, 13]" };
			}
		}

		[[noreturn]]
		static void ThrowVSSamplerIndexOutOfRange()
		{
			throw Error{ "VSSampler index out of range" };
		}

		[[noreturn]]
		static void ThrowPSSamplerIndexOutOfRange()
		{
			throw Error{ "PSSampler index out of range" };
		}
	}

	detail::Culling2D detail::Culling2D::Current()
	{
		auto* const renderer = SIV3D_ENGINE(Renderer2D);
		const auto& rect = renderer->getCullingRect();
		if (not rect)
		{
			return {};
		}

		if ((rect->w <= 0.0) || (rect->h <= 0.0))
		{
			return Culling2D{ *rect };
		}

		if ((renderer->getQuadWarpTransform() != Mat3x3::Identity()) || renderer->getCustomVS())
		{
			return {};
		}

		// The viewport only affects the rounding allowance. Its origin is
		// outside the logical coordinate system used for culling.
		const Mat3x2 transform = (renderer->getLocalTransform() * renderer->getCameraTransform());
		return Culling2D{ *rect, transform, LogicalViewportSize() };
	}

	SizeF detail::Culling2D::LogicalViewportSize()
	{
		auto* const renderer = SIV3D_ENGINE(Renderer2D);
		if (const auto viewport = renderer->getViewport())
		{
			const Float2 scale = renderer->getSceneScale();
			return{ (static_cast<double>(viewport->w) / scale.x), (static_cast<double>(viewport->h) / scale.y) };
		}

		return SizeF{ Graphics2D::GetDrawingSize() };
	}

	namespace Graphics2D
	{
		////////////////////////////////////////////////////////////////
		//
		//	Flush
		//
		////////////////////////////////////////////////////////////////

		void Flush()
		{
			SIV3D_ENGINE(Renderer2D)->flush();
		}
		////////////////////////////////////////////////////////////////
		//
		//	DrawTriangles
		//
		////////////////////////////////////////////////////////////////

		void DrawTriangles(const uint32 triangleCount)
		{
			if (triangleCount == 0)
			{
				return;
			}

			SIV3D_ASSERT(triangleCount <= (std::numeric_limits<uint32>::max() / 3));
			SIV3D_ENGINE(Renderer2D)->addProceduralVertices(triangleCount * 3);
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetColorMul
		//
		////////////////////////////////////////////////////////////////

		Float4 GetColorMul()
		{
			return SIV3D_ENGINE(Renderer2D)->getColorMul();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetColorAdd
		//
		////////////////////////////////////////////////////////////////

		Float3 GetColorAdd()
		{
			return SIV3D_ENGINE(Renderer2D)->getColorAdd();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetBlendState
		//
		////////////////////////////////////////////////////////////////

		BlendState GetBlendState()
		{
			return SIV3D_ENGINE(Renderer2D)->getBlendState();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetRasterizerState
		//
		////////////////////////////////////////////////////////////////

		RasterizerState GetRasterizerState()
		{
			return SIV3D_ENGINE(Renderer2D)->getRasterizerState();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetVSSamplerState
		//
		////////////////////////////////////////////////////////////////

		SamplerState GetVSSamplerState(const uint32 slot)
		{
			if (Graphics::TextureSlotCount <= slot)
			{
				ThrowVSSamplerIndexOutOfRange();
			}

			return SIV3D_ENGINE(Renderer2D)->getVSSamplerState(slot);
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetPSSamplerState
		//
		////////////////////////////////////////////////////////////////

		SamplerState GetPSSamplerState(const uint32 slot)
		{
			if (Graphics::TextureSlotCount <= slot)
			{
				ThrowPSSamplerIndexOutOfRange();
			}

			return SIV3D_ENGINE(Renderer2D)->getPSSamplerState(slot);
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetSamplerState
		//
		////////////////////////////////////////////////////////////////

		SamplerState GetSamplerState(const ShaderStage shaderStage, const uint32 slot)
		{
			if (shaderStage == ShaderStage::Vertex)
			{
				return GetVSSamplerState(slot);
			}
			else
			{
				return GetPSSamplerState(slot);
			}
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetScissorRect
		//
		////////////////////////////////////////////////////////////////

		Optional<Rect> GetScissorRect()
		{
			return SIV3D_ENGINE(Renderer2D)->getScissorRect();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetCullingRect, IsCulled
		//
		////////////////////////////////////////////////////////////////

		Optional<RectF> GetCullingRect()
		{
			return SIV3D_ENGINE(Renderer2D)->getCullingRect();
		}

		bool IsCulled(const RectF& bounds)
		{
			return detail::Culling2D::Current().isCulled(bounds.x, bounds.y, (bounds.x + bounds.w), (bounds.y + bounds.h));
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetViewport
		//
		////////////////////////////////////////////////////////////////

		Optional<Rect> GetViewport()
		{
			return SIV3D_ENGINE(Renderer2D)->getViewport();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetCustomVertexShader
		//
		////////////////////////////////////////////////////////////////

		Optional<VertexShader> GetCustomVertexShader()
		{
			return SIV3D_ENGINE(Renderer2D)->getCustomVS();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetCustomPixelShader
		//
		////////////////////////////////////////////////////////////////

		Optional<PixelShader> GetCustomPixelShader()
		{
			return SIV3D_ENGINE(Renderer2D)->getCustomPS();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetLocalTransform
		//
		////////////////////////////////////////////////////////////////

		const Mat3x2& GetLocalTransform()
		{
			return SIV3D_ENGINE(Renderer2D)->getLocalTransform();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetCameraTransform
		//
		////////////////////////////////////////////////////////////////

		const Mat3x2& GetCameraTransform()
		{
			return SIV3D_ENGINE(Renderer2D)->getCameraTransform();
		}

		const Mat3x3& GetQuadWarpTransform()
		{
			return SIV3D_ENGINE(Renderer2D)->getQuadWarpTransform();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetRMSScaling
		//
		////////////////////////////////////////////////////////////////

		float GetRMSScaling() noexcept
		{
			return SIV3D_ENGINE(Renderer2D)->getRMSScaling();
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetDrawingSize, GetRenderTargetSize
		//
		////////////////////////////////////////////////////////////////

		Size GetDrawingSize() noexcept
		{
			const auto& target = SIV3D_ENGINE(Renderer2D)->getRenderTarget();
			return target ? target->size() : Scene::Size();
		}

		Size GetRenderTargetSize() noexcept
		{
			const auto& target = SIV3D_ENGINE(Renderer2D)->getRenderTarget();
			return target ? target->size() : Scene::RenderResolution();
		}

		////////////////////////////////////////////////////////////////
		//
		//	SetMSDFParameters
		//
		////////////////////////////////////////////////////////////////

		void SetMSDFParameters(const TextStyle& textStyle, const int32 fontBaseSize)
		{
			Internal::SetSDFParameters({ textStyle.getShaderParams(fontBaseSize), textStyle.outlineColor, textStyle.shadowColor});
		}

		namespace Internal
		{
			void SwapTexture(const ShaderStage stage, const uint32 slot, Optional<Texture>& texture)
			{
				if ((Graphics::TextureSlotCount <= slot) || ((stage == ShaderStage::Pixel) && (slot == 0)))
				{
					throw Error{ "Texture slot must be in [0, 7] for VS or [1, 7] for PS" };
				}
				if (texture && texture->isEmpty())
				{
					throw Error{ "ScopedTexture2D requires a non-empty texture or none" };
				}
				SIV3D_ENGINE(Renderer2D)->swapScopedTexture(stage, slot, texture);
			}

			void SetConstantBuffer(const ShaderStage stage, const uint32 slot, const void* data, const size_t size)
			{
				ValidateConstantBufferSlot(slot);

				SIV3D_ENGINE(Renderer2D)->setConstantBuffer(stage, slot, data, size);
			}

			uint32 BeginConstantBufferScope(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity)
			{
				ValidateConstantBufferSlot(slot);
				return SIV3D_ENGINE(Renderer2D)->beginConstantBufferScope(stage, slot, data, size, capacity);
			}

			void EndConstantBufferScope(const ShaderStage stage, const uint32 slot, const uint32 previous)
			{
				SIV3D_ENGINE(Renderer2D)->endConstantBufferScope(stage, slot, previous);
			}

			void SetColorMul(const Float4& color)
			{
				SIV3D_ENGINE(Renderer2D)->setColorMul(color);
			}

			void SetColorAdd(const Float3& color)
			{
				SIV3D_ENGINE(Renderer2D)->setColorAdd(color);
			}

			void SetBlendState(const BlendState& blendState)
			{
				SIV3D_ENGINE(Renderer2D)->setBlendState(blendState);
			}

			void SetRasterizerState(const RasterizerState& rasterizerState)
			{
				SIV3D_ENGINE(Renderer2D)->setRasterizerState(rasterizerState);
			}

			void SetVSSamplerState(const uint32 slot, const SamplerState& samplerState)
			{
				if (Graphics::TextureSlotCount <= slot)
				{
					ThrowVSSamplerIndexOutOfRange();
				}

				SIV3D_ENGINE(Renderer2D)->setVSSamplerState(slot, samplerState);
			}

			void SetPSSamplerState(const uint32 slot, const SamplerState& samplerState)
			{
				if (Graphics::TextureSlotCount <= slot)
				{
					ThrowPSSamplerIndexOutOfRange();
				}

				SIV3D_ENGINE(Renderer2D)->setPSSamplerState(slot, samplerState);
			}

			void SetSamplerState(const ShaderStage shaderStage, const uint32 slot, const SamplerState& samplerState)
			{
				if (shaderStage == ShaderStage::Vertex)
				{
					SetVSSamplerState(slot, samplerState);
				}
				else
				{
					SetPSSamplerState(slot, samplerState);
				}
			}

			void SetScissorRect(const Optional<Rect>& rect)
			{
				SIV3D_ENGINE(Renderer2D)->setScissorRect(rect);
			}

			void SetViewport(const Optional<Rect>& viewport)
			{
				SIV3D_ENGINE(Renderer2D)->setViewport(viewport);
			}

			void SetSDFParameters(const std::array<Float4, 3>& params)
			{
				SIV3D_ENGINE(Renderer2D)->setSDFParameters(params);
			}

			void SetCustomVertexShader(const Optional<VertexShader>& vs)
			{
				SIV3D_ENGINE(Renderer2D)->setCustomVS(vs);
			}

			void SetCustomPixelShader(const Optional<PixelShader>& ps)
			{
				SIV3D_ENGINE(Renderer2D)->setCustomPS(ps);
			}

			void SetLocalTransform(const Mat3x2& transform)
			{
				SIV3D_ENGINE(Renderer2D)->setLocalTransform(transform);
			}

			void SetCameraTransform(const Mat3x2& transform)
			{
				SIV3D_ENGINE(Renderer2D)->setCameraTransform(transform);
			}

			void SetQuadWarpTransform(const Mat3x3& transform)
			{
				SIV3D_ENGINE(Renderer2D)->setQuadWarpTransform(transform);
			}
		}
	}
}
