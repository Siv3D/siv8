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

# include "D3D11Renderer2DCommandManager.hpp"
# include <Siv3D/Renderer2D/Renderer2DStateUpdate.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	D3D11Renderer2DCommandManager::D3D11Renderer2DCommandManager()
	{
		reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushConstantBuffer
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushConstantBuffer(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity)
	{
		m_constantBuffers.push(stage, slot, data, size, capacity);
		if (m_constantBuffers.hasStateChange())
		{
			m_stateTracker.set(D3D11Renderer2DCommandType::SetConstantBuffer);
		}
		else
		{
			m_stateTracker.clear(D3D11Renderer2DCommandType::SetConstantBuffer);
		}
	}


	uint32 D3D11Renderer2DCommandManager::beginConstantBufferScope(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity)
	{
		const uint32 previous = m_constantBuffers.save(stage, slot);
		try
		{
			pushConstantBuffer(stage, slot, data, size, capacity);
		}
		catch (...)
		{
			m_constantBuffers.release(previous);
			throw;
		}
		return previous;
	}

	void D3D11Renderer2DCommandManager::endConstantBufferScope(const ShaderStage stage, const uint32 slot, const uint32 previous)
	{
		m_constantBuffers.restore(stage, slot, previous);
		if (m_constantBuffers.hasStateChange())
		{
			m_stateTracker.set(D3D11Renderer2DCommandType::SetConstantBuffer);
		}
		else
		{
			m_stateTracker.clear(D3D11Renderer2DCommandType::SetConstantBuffer);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	reset
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::reset()
	{
		m_constantBuffers.reset();
		// clear commands
		{
			m_commands.clear();
			m_stateTracker.clear();
			m_pendingBatchIndex.reset();
			m_current.draw = {};
		}

		// clear buffers
		{
			m_buffer.draws.clear();
			m_buffer.proceduralDraws.clear();

			m_buffer.vertexShaders		= { VertexShader::IDType::Invalid() };
			m_buffer.pixelShaders		= { PixelShader::IDType::Invalid() };
		}

		// clear reserves
		{
			m_reserved.textures.clear();
			m_reserved.vertexShaders.clear();
			m_reserved.pixelShaders.clear();
		}

		// Begin a new frame
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::SetBuffers, 0);
			m_commands.emplace_back(D3D11Renderer2DCommandType::UpdateBuffers, 0);

			resetStates(m_commands);

			m_commands.emplace_back(D3D11Renderer2DCommandType::SetVS, 0);
			m_current.vertexShader = VertexShader::IDType::Invalid();

			m_commands.emplace_back(D3D11Renderer2DCommandType::SetPS, 0);
			m_current.pixelShader = PixelShader::IDType::Invalid();

			resetTransform(m_commands);

			{
				for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
				{
					const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::VSTexture0) + i);
					m_buffer.vsTextures[i] = { Texture::IDType::Invalid() };
					m_commands.emplace_back(command, 0);
				}

				m_current.vsTextures.fill(Texture::IDType::Invalid());
			}

			{
				for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
				{
					const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::PSTexture0) + i);
					m_buffer.psTextures[i] = { Texture::IDType::Invalid() };
					m_commands.emplace_back(command, 0);
				}
				
				m_current.psTextures.fill(Texture::IDType::Invalid());
			}
		}

		for (uint32 index = 0; index < m_constantBuffers.size(); ++index)
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::SetConstantBuffer, index);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::flush()
	{
		if (m_current.draw.indexCount)
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::Draw, static_cast<uint32>(m_buffer.draws.size()));
			m_buffer.draws.push_back(m_current.draw);
			m_current.draw.startIndex += m_current.draw.indexCount;
			m_current.draw.indexCount = 0;
		}

		if (m_stateTracker.has(D3D11Renderer2DCommandType::SetBuffers))
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::SetBuffers, 0);
		}

		flushStates(m_commands);

		if (m_stateTracker.has(D3D11Renderer2DCommandType::SetVS))
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::SetVS, static_cast<uint32>(m_buffer.vertexShaders.size()));
			m_buffer.vertexShaders.push_back(m_current.vertexShader);
		}

		if (m_stateTracker.has(D3D11Renderer2DCommandType::SetPS))
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::SetPS, static_cast<uint32>(m_buffer.pixelShaders.size()));
			m_buffer.pixelShaders.push_back(m_current.pixelShader);
		}

		flushTransform(m_commands);

		for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
		{
			const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::VSTexture0) + i);

			if (m_stateTracker.has(command))
			{
				m_commands.emplace_back(command, static_cast<uint32>(m_buffer.vsTextures[i].size()));
				m_buffer.vsTextures[i].push_back(m_current.vsTextures[i]);
			}
		}

		for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
		{
			const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::PSTexture0) + i);
			
			if (m_stateTracker.has(command))
			{
				m_commands.emplace_back(command, static_cast<uint32>(m_buffer.psTextures[i].size()));
				m_buffer.psTextures[i].push_back(m_current.psTextures[i]);
			}
		}

		if (m_stateTracker.has(D3D11Renderer2DCommandType::SetConstantBuffer))
		{
			const uint32 first = static_cast<uint32>(m_constantBuffers.size());
			m_constantBuffers.flush();
			for (uint32 index = first; index < m_constantBuffers.size(); ++index)
			{
				m_commands.emplace_back(D3D11Renderer2DCommandType::SetConstantBuffer, index);
			}
		}

		m_stateTracker.clear();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCommands
	//
	////////////////////////////////////////////////////////////////

	const Array<D3D11Renderer2DCommand>& D3D11Renderer2DCommandManager::getCommands() const noexcept
	{
		return m_commands;
	}

	////////////////////////////////////////////////////////////////
	//
	//	deferUpdateBuffers
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::deferUpdateBuffers(const uint32 batchIndex)
	{
		// 確保だけでは描画されるとは限らないため、切り替えは次の pushDraw() まで保留する。
		// その間に別のバッチへ進んだ場合、中間のバッチには Draw がないので転送を省略できる。
		m_pendingBatchIndex = batchIndex;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushProceduralDraw, getProceduralDraw
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushProceduralDraw(const uint32 vertexCount)
	{
		// 通常の保留 Draw も確定し、同じ状態でも専用 Draw の前後で結合しない。
		if (m_current.draw.indexCount || m_stateTracker.hasStateChange())
		{
			flush();
		}

		m_commands.emplace_back(D3D11Renderer2DCommandType::DrawProcedural, static_cast<uint32>(m_buffer.proceduralDraws.size()));
		m_buffer.proceduralDraws.push_back(vertexCount);
	}

	uint32 D3D11Renderer2DCommandManager::getProceduralDraw(const uint32 index) const noexcept
	{
		return m_buffer.proceduralDraws[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushDraw, getDraw
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushDraw(const uint32 indexCount)
	{
		// 描画状態またはバッチを切り替える前に、それまでの Draw を確定する。
		if (m_stateTracker.hasStateChange() || m_pendingBatchIndex)
		{
			flush();
		}

		if (m_pendingBatchIndex)
		{
			m_commands.emplace_back(D3D11Renderer2DCommandType::UpdateBuffers, *m_pendingBatchIndex);
			m_current.draw.startIndex = 0;
			m_pendingBatchIndex.reset();
		}

		// 各 Build は図形全体を一度に確保するため、今回のインデックスはすべて同じバッチに属する。
		m_current.draw.indexCount += indexCount;
	}

	const D3D11DrawCommand& D3D11Renderer2DCommandManager::getDraw(const uint32 index) const noexcept
	{
		return m_buffer.draws[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushEngineVS, pushCustomVS, getVS
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushEngineVS(const VertexShader::IDType id)
	{
		UpdateRenderer2DState(m_stateTracker, D3D11Renderer2DCommandType::SetVS, id,
			m_current.vertexShader, m_buffer.vertexShaders);
	}

	void D3D11Renderer2DCommandManager::pushCustomVS(const VertexShader& vs)
	{
		UpdateRenderer2DCustomShaderState(m_stateTracker, D3D11Renderer2DCommandType::SetVS, vs,
			m_current.vertexShader, m_buffer.vertexShaders, m_reserved.vertexShaders);
	}

	VertexShader::IDType D3D11Renderer2DCommandManager::getVS(const uint32 index) const
	{
		return m_buffer.vertexShaders[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushEnginePS, pushCustomPS, getPS
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushEnginePS(const PixelShader::IDType id)
	{
		UpdateRenderer2DState(m_stateTracker, D3D11Renderer2DCommandType::SetPS, id,
			m_current.pixelShader, m_buffer.pixelShaders);
	}

	void D3D11Renderer2DCommandManager::pushCustomPS(const PixelShader& ps)
	{
		UpdateRenderer2DCustomShaderState(m_stateTracker, D3D11Renderer2DCommandType::SetPS, ps,
			m_current.pixelShader, m_buffer.pixelShaders, m_reserved.pixelShaders);
	}

	PixelShader::IDType D3D11Renderer2DCommandManager::getPS(const uint32 index) const
	{
		return m_buffer.pixelShaders[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushVSTextureUnbind, pushVSTexture, getVSTexture, getCurrentVSTextures
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushVSTextureUnbind(const uint32 slot)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		static constexpr auto InvalidID = Texture::IDType::Invalid();
		const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::VSTexture0) + slot);
		UpdateRenderer2DState(m_stateTracker, command, InvalidID,
			m_current.vsTextures[slot], m_buffer.vsTextures[slot]);
	}

	void D3D11Renderer2DCommandManager::pushVSTexture(const uint32 slot, const Texture& texture)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::VSTexture0) + slot);
		UpdateRenderer2DTextureState(m_stateTracker, command, texture,
			m_current.vsTextures[slot], m_buffer.vsTextures[slot], m_reserved.textures);
	}
	
	const Texture::IDType& D3D11Renderer2DCommandManager::getVSTexture(const uint32 slot, const uint32 index) const
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		return m_buffer.vsTextures[slot][index];
	}

	const std::array<Texture::IDType, Graphics::TextureSlotCount>& D3D11Renderer2DCommandManager::getCurrentVSTextures() const
	{
		return m_current.vsTextures;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushPSTextureUnbind, pushPSTexture, getPSTexture, getCurrentPSTextures
	//
	////////////////////////////////////////////////////////////////

	void D3D11Renderer2DCommandManager::pushPSTextureUnbind(const uint32 slot)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		static constexpr auto InvalidID = Texture::IDType::Invalid();
		const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::PSTexture0) + slot);
		UpdateRenderer2DState(m_stateTracker, command, InvalidID,
			m_current.psTextures[slot], m_buffer.psTextures[slot]);
	}

	void D3D11Renderer2DCommandManager::pushPSTexture(const uint32 slot, const Texture& texture)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		const auto command = ToEnum<D3D11Renderer2DCommandType>(FromEnum(D3D11Renderer2DCommandType::PSTexture0) + slot);
		UpdateRenderer2DTextureState(m_stateTracker, command, texture,
			m_current.psTextures[slot], m_buffer.psTextures[slot], m_reserved.textures);
	}

	const Texture::IDType& D3D11Renderer2DCommandManager::getPSTexture(const uint32 slot, const uint32 index) const
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		return m_buffer.psTextures[slot][index];
	}

	const std::array<Texture::IDType, Graphics::TextureSlotCount>& D3D11Renderer2DCommandManager::getCurrentPSTextures() const
	{
		return m_current.psTextures;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> D3D11Renderer2DCommandManager::MakeDefaultTextures()
	{
		std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> result;
		
		result.fill(Array<Texture::IDType>{ Texture::IDType::Invalid() });
		
		return result;
	}
}
