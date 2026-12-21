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
# include <Siv3D/VertexShader.hpp>
# include <Siv3D/PixelShader.hpp>
# include <Siv3D/Graphics.hpp>
# include <Siv3D/Texture.hpp>
# include <Siv3D/Renderer/D3D11/D3D11.hpp>
# include "D3D11Renderer2DCommand.hpp"
# include <Siv3D/Renderer2D/ConstantBuffer2DCommands.hpp>
# include <Siv3D/Renderer2D/Renderer2DStateCommands.hpp>

namespace s3d
{
	class D3D11Renderer2DCommandManager : public Renderer2DStateCommands<D3D11Renderer2DCommand>
	{
	public:

		D3D11Renderer2DCommandManager();

		void pushConstantBuffer(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0);
		uint32 beginConstantBufferScope(ShaderStage stage, uint32 slot, const void* data, size_t size, size_t capacity = 0);
		void endConstantBufferScope(ShaderStage stage, uint32 slot, uint32 previous);
		const ConstantBuffer2DCommands& getConstantBuffers() const noexcept { return m_constantBuffers; }

		void reset();

		void flush();

		const Array<D3D11Renderer2DCommand>& getCommands() const noexcept;

		void deferUpdateBuffers(uint32 batchIndex);

		void pushProceduralDraw(uint32 vertexCount);
		uint32 getProceduralDraw(uint32 index) const noexcept;

		void pushDraw(uint32 indexCount);
		const D3D11DrawCommand& getDraw(uint32 index) const noexcept;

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

		// 次の Draw が使うバッチ。描画を伴わない確保が続いても、最後の切り替え先だけ保持する。
		Optional<uint32> m_pendingBatchIndex;

		Array<D3D11Renderer2DCommand> m_commands;

		struct Buffer
		{
			Array<D3D11DrawCommand> draws;

			Array<uint32> proceduralDraws;

			Array<VertexShader::IDType> vertexShaders;

			Array<PixelShader::IDType> pixelShaders;

			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> vsTextures = MakeDefaultTextures();

			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> psTextures = MakeDefaultTextures();

		} m_buffer;

		struct Current
		{
			D3D11DrawCommand draw;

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
