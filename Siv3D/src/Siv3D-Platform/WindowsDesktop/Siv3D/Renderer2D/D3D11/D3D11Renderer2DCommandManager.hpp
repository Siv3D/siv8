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
# include <Siv3D/Array.hpp>
# include <Siv3D/HashMap.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/Vertex2D.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/BlendState.hpp>
# include <Siv3D/RasterizerState.hpp>
# include <Siv3D/SamplerState.hpp>
# include <Siv3D/VertexShader.hpp>
# include <Siv3D/PixelShader.hpp>
# include <Siv3D/Mat3x3.hpp>
# include <Siv3D/Graphics.hpp>
# include <Siv3D/Texture.hpp>
# include <Siv3D/Renderer/D3D11/D3D11.hpp>
# include "D3D11Renderer2DCommand.hpp"
# include <Siv3D/Renderer2D/BatchStateTracker.hpp>
# include <Siv3D/Renderer2D/Renderer2DTransformState.hpp>
# include <Siv3D/Renderer2D/ConstantBuffer2DCommands.hpp>

namespace s3d
{
	class D3D11Renderer2DCommandManager
	{
	public:

		D3D11Renderer2DCommandManager();

		void pushConstantBuffer(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0);
		uint32 beginConstantBufferScope(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0);
		void endConstantBufferScope(ShaderStage stage, uint32 slot, uint32 previous);
		const ConstantBuffer2DCommands& getConstantBuffers() const noexcept { return m_constantBuffers; }

		void reset();

		void flush();

		void setSceneScale(Float2 scale);
		Float2 getSceneScale() const noexcept { return m_current.transform.sceneScale; }
		float getCurrentRasterScaling() const noexcept { return m_current.transform.rasterScaling; }
		float getShadowMinScaling(const Float2& center, const Float2& halfSize) noexcept { return m_current.transform.shadowMinScaling(center, halfSize); }

		const Array<D3D11Renderer2DCommand>& getCommands() const noexcept;

		void deferUpdateBuffers(uint32 batchIndex);

		void pushProceduralDraw(uint32 vertexCount);
		uint32 getProceduralDraw(uint32 index) const noexcept;

		void pushDraw(uint32 indexCount);
		const D3D11DrawCommand& getDraw(uint32 index) const noexcept;

		void pushColorMul(const Float4& color);
		const Float4& getColorMul(uint32 index) const;
		const Float4& getCurrentColorMul() const;

		void pushColorAdd(const Float3& color);
		const Float3& getColorAdd(uint32 index) const;
		const Float3& getCurrentColorAdd() const;

		void pushPatternParameter(const std::array<Float4, 4>& patternParameter);
		const std::array<Float4, 4>& getPatternParameter(uint32 index) const;
		const std::array<Float4, 4>& getPatternParameter() const;

		void pushBlendState(const BlendState& state);
		const BlendState& getBlendState(uint32 index) const;
		const BlendState& getCurrentBlendState() const;

		void pushRasterizerState(const RasterizerState& state);
		const RasterizerState& getRasterizerState(uint32 index) const;
		const RasterizerState& getCurrentRasterizerState() const;

		void pushVSSamplerState(const SamplerState& state, uint32 slot);
		const SamplerState& getVSSamplerState(uint32 slot, uint32 index) const;
		const SamplerState& getCurrentVSSamplerState(uint32 slot) const;

		void pushPSSamplerState(const SamplerState& state, uint32 slot);
		const SamplerState& getPSSamplerState(uint32 slot, uint32 index) const;
		const SamplerState& getCurrentPSSamplerState(uint32 slot) const;

		void pushScissorRect(const Optional<Rect>& state);
		const Optional<Rect>& getScissorRect(uint32 index) const;
		const Optional<Rect>& getCurrentScissorRect() const;

		void pushViewport(const Optional<Rect>& state);
		const Optional<Rect>& getViewport(uint32 index) const;
		const Optional<Rect>& getCurrentViewport() const;

		void pushSDFParameters(const std::array<Float4, 3>& state);
		const std::array<Float4, 3>& getSDFParameters(uint32 index) const;
		const std::array<Float4, 3>& getCurrentSDFParameters() const;

		void pushEngineVS(VertexShader::IDType id);
		void pushCustomVS(const VertexShader& vs);
		VertexShader::IDType getVS(uint32 index) const;

		void pushEnginePS(PixelShader::IDType id);
		void pushCustomPS(const PixelShader& ps);
		PixelShader::IDType getPS(uint32 index) const;

		void pushLocalTransform(const Mat3x2& local);
		const Mat3x2& getCurrentLocalTransform() const;

		void pushCameraTransform(const Mat3x2& camera);
		const Mat3x2& getCurrentCameraTransform() const;

		const Mat3x3& getCombinedTransform(uint32 index) const;
		const Mat3x3& getCurrentCombinedTransform() const;
		void pushQuadWarpTransform(const Mat3x3& warp);
		const Mat3x3& getCurrentQuadWarpTransform() const;

		float getCurrentRMSScaling() const noexcept;

		void pushVSTextureUnbind(uint32 slot);
		void pushVSTexture(uint32 slot, const Texture& texture);
		const Texture::IDType& getVSTexture(uint32 slot, uint32 index) const;
		const std::array<Texture::IDType, Graphics::TextureSlotCount>& getCurrentVSTextures() const;

		void pushPSTextureUnbind(uint32 slot);
		void pushPSTexture(uint32 slot, const Texture& texture);
		const Texture::IDType& getPSTexture(uint32 slot, uint32 index) const;
		const std::array<Texture::IDType, Graphics::TextureSlotCount>& getCurrentPSTextures() const;

	private:

		void updateAffineTransform();
		void updateTransform();
		void updateRasterScaling();

		ConstantBuffer2DCommands m_constantBuffers;

		// 次の Draw が使うバッチ。描画を伴わない確保が続いても、最後の切り替え先だけ保持する。
		Optional<uint32> m_pendingBatchIndex;

		Array<D3D11Renderer2DCommand> m_commands;

		BatchStateTracker<D3D11Renderer2DCommandType> m_stateTracker;

		struct Buffer
		{
			Array<D3D11DrawCommand> draws;

			Array<uint32> proceduralDraws;

			Array<Float4> colorMuls					= { Float4{ 1.0f, 1.0f, 1.0f, 1.0f } };
			
			Array<Float3> colorAdds					= { Float3{ 0.0f, 0.0f, 0.0f } };

			Array<std::array<Float4, 4>> patternParameters	= { std::array<Float4, 4>{} };

			Array<BlendState> blendStates			= { BlendState::Default2D };

			Array<RasterizerState> rasterizerStates	= { RasterizerState::Default2D };

			std::array<Array<SamplerState>, Graphics::TextureSlotCount> vsSamplerStates = MakeDefaultSamplerStates();

			std::array<Array<SamplerState>, Graphics::TextureSlotCount> psSamplerStates = MakeDefaultSamplerStates();

			Array<Optional<Rect>> scissorRects		= { none };

			Array<Optional<Rect>> viewports			= { none };

			Array<std::array<Float4, 3>> sdfParameters	= { { Float4{ 0.5f, 0.5f, 0.0f, 0.0f }, Float4{ 0.0f, 0.0f, 0.0f, 1.0f }, Float4{ 0.0f, 0.0f, 0.0f, 0.5f } } };

			Array<VertexShader::IDType> vertexShaders;

			Array<PixelShader::IDType> pixelShaders;

			Array<Mat3x3> combinedTransforms		= { Mat3x3::Identity() };

			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> vsTextures = MakeDefaultTextures();

			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> psTextures = MakeDefaultTextures();

		} m_buffer;

		struct Current
		{
			D3D11DrawCommand draw;

			Float4 colorMul						= Float4{ 1.0f, 1.0f, 1.0f, 1.0f };
			
			Float3 colorAdd						= Float3{ 0.0f, 0.0f, 0.0f };

			std::array<Float4, 4> patternParameter{};
		
			BlendState blendState				= BlendState::Default2D;

			RasterizerState rasterizerState		= RasterizerState::Default2D;
			
			std::array<SamplerState, Graphics::TextureSlotCount> vsSamplerStates = MakeDefaultSamplerState();
			
			std::array<SamplerState, Graphics::TextureSlotCount> psSamplerStates = MakeDefaultSamplerState();

			Optional<Rect> scissorRect			= none;

			Optional<Rect> viewport				= none;

			std::array<Float4, 3> sdfParameter	= { Float4{ 0.5f, 0.5f, 0.0f, 0.0f }, Float4{ 0.0f, 0.0f, 0.0f, 1.0f }, Float4{ 0.0f, 0.0f, 0.0f, 0.5f } };

			VertexShader::IDType vertexShader	= VertexShader::IDType::Invalid();
			
			PixelShader::IDType pixelShader		= PixelShader::IDType::Invalid();

			Renderer2DTransformState transform;

			std::array<Texture::IDType, Graphics::TextureSlotCount> vsTextures;

			std::array<Texture::IDType, Graphics::TextureSlotCount> psTextures;

		} m_current;

		struct Reserved
		{
			HashMap<Texture::IDType, Texture> textures;
			
			HashMap<VertexShader::IDType, VertexShader> vertexShaders;

			HashMap<PixelShader::IDType, PixelShader> pixelShaders;

		} m_reserved;

		static std::array<Array<SamplerState>, Graphics::TextureSlotCount> MakeDefaultSamplerStates();

		static std::array<SamplerState, Graphics::TextureSlotCount> MakeDefaultSamplerState();

		static std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> MakeDefaultTextures();
	};
}
