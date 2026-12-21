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
# include <Siv3D/Vertex2D.hpp>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/VertexShader.hpp>
# include <Siv3D/PixelShader.hpp>
# include <Siv3D/Graphics.hpp>
# include <Siv3D/Texture.hpp>
# include "MetalRenderer2DCommand.hpp"
# include <Siv3D/Renderer2D/ConstantBuffer2DCommands.hpp>
# include <Siv3D/Renderer2D/Renderer2DStateCommands.hpp>

namespace s3d
{
	class MetalRenderer2DCommandManager : public Renderer2DStateCommands<MetalRenderer2DCommand>
	{
	public:

		MetalRenderer2DCommandManager();

		void pushConstantBuffer(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0);
		uint32 beginConstantBufferScope(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0);
		void endConstantBufferScope(ShaderStage stage, uint32 slot, uint32 previous);
		const ConstantBuffer2DCommands& getConstantBuffers() const noexcept { return m_constantBuffers; }

		void reset();

		void flush();

		bool hasDraws() const noexcept { return (m_current.draw.indexCount || not m_buffer.draws.isEmpty() || not m_buffer.proceduralDraws.isEmpty()); }

		const Array<MetalRenderer2DCommand>& getCommands() const noexcept;

		void pushProceduralDraw(uint32 vertexCount);
		uint32 getProceduralDraw(uint32 index) const noexcept;

		void pushDraw(uint32 indexCount);
		const MetalDrawCommand& getDraw(uint32 index) const noexcept;

		void pushBaseVertex(uint32 baseVertex);

		void pushEngineVS(VertexShader::IDType id);
		void pushCustomVS(const VertexShader& vs);
		VertexShader::IDType getVS(uint32 index) const;

		void pushEnginePS(PixelShader::IDType id);
		void pushCustomPS(const PixelShader& ps);
		PixelShader::IDType getPS(uint32 index) const;

		void pushVSTextureUnbind(uint32 slot);
		void pushVSTexture(uint32 slot, const Texture& texture);
		const Texture::IDType& getVSTexture(uint32 slot, uint32 index) const;
		const std::array<Texture::IDType, Graphics::TextureSlotCount>& getCurrentVSTextures() const;

		void pushPSTextureUnbind(uint32 slot);
		void pushPSTexture(uint32 slot, const Texture& texture);
		const Texture::IDType& getPSTexture(uint32 slot, uint32 index) const;
		const std::array<Texture::IDType, Graphics::TextureSlotCount>& getCurrentPSTextures() const;

	private:

		ConstantBuffer2DCommands m_constantBuffers;

		Array<MetalRenderer2DCommand> m_commands;

		struct Buffer
		{
			Array<MetalDrawCommand> draws;

			Array<uint32> proceduralDraws;

			Array<VertexShader::IDType> vertexShaders;

			Array<PixelShader::IDType> pixelShaders;

			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> vsTextures = MakeDefaultTextures();

			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> psTextures = MakeDefaultTextures();

		} m_buffer;

		struct Current
		{
			MetalDrawCommand draw;

			VertexShader::IDType vertexShader	= VertexShader::IDType::Invalid();
			
			PixelShader::IDType pixelShader		= PixelShader::IDType::Invalid();

			std::array<Texture::IDType, Graphics::TextureSlotCount> vsTextures;

			std::array<Texture::IDType, Graphics::TextureSlotCount> psTextures;

		} m_current;

		struct Reserved
		{
			HashMap<Texture::IDType, Texture> textures;

			HashMap<VertexShader::IDType, VertexShader> vertexShaders;

			HashMap<PixelShader::IDType, PixelShader> pixelShaders;

		} m_reserved;

		static std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> MakeDefaultTextures();
	};
}
