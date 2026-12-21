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

# include "MetalRenderer2DCommandManager.hpp"
# include <Siv3D/Renderer2D/Renderer2DStateUpdate.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	MetalRenderer2DCommandManager::MetalRenderer2DCommandManager()
	{
		reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushConstantBuffer
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushConstantBuffer(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity)
	{
		m_constantBuffers.push(stage, slot, data, size, capacity);
		if (m_constantBuffers.hasStateChange())
		{
			m_stateTracker.set(MetalRenderer2DCommandType::SetConstantBuffer);
		}
		else
		{
			m_stateTracker.clear(MetalRenderer2DCommandType::SetConstantBuffer);
		}
	}


	uint32 MetalRenderer2DCommandManager::beginConstantBufferScope(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity)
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

	void MetalRenderer2DCommandManager::endConstantBufferScope(const ShaderStage stage, const uint32 slot, const uint32 previous)
	{
		m_constantBuffers.restore(stage, slot, previous);
		if (m_constantBuffers.hasStateChange())
		{
			m_stateTracker.set(MetalRenderer2DCommandType::SetConstantBuffer);
		}
		else
		{
			m_stateTracker.clear(MetalRenderer2DCommandType::SetConstantBuffer);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	reset
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::reset()
	{
		m_constantBuffers.reset();
		// clear commands
		{
			m_commands.clear();
			m_stateTracker.clear();
			// 次のフレームに描画数と頂点区間の基準位置を持ち越さない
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
			resetStates(m_commands);

			m_commands.emplace_back(MetalRenderer2DCommandType::SetVS, 0);
			m_current.vertexShader = VertexShader::IDType::Invalid();

			m_commands.emplace_back(MetalRenderer2DCommandType::SetPS, 0);
			m_current.pixelShader = PixelShader::IDType::Invalid();

			resetTransform(m_commands);

			{
				for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
				{
					const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::VSTexture0) + i);
					m_buffer.vsTextures[i] = { Texture::IDType::Invalid() };
					m_commands.emplace_back(command, 0);
				}

				m_current.vsTextures.fill(Texture::IDType::Invalid());
			}

			{
				for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
				{
					const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::PSTexture0) + i);
					m_buffer.psTextures[i] = { Texture::IDType::Invalid() };
					m_commands.emplace_back(command, 0);
				}
				
				m_current.psTextures.fill(Texture::IDType::Invalid());
			}
		}

		for (uint32 index = 0; index < m_constantBuffers.size(); ++index)
		{
			m_commands.emplace_back(MetalRenderer2DCommandType::SetConstantBuffer, index);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::flush()
	{
		if (m_current.draw.indexCount)
		{
			m_commands.emplace_back(MetalRenderer2DCommandType::Draw, static_cast<uint32>(m_buffer.draws.size()));
			m_buffer.draws.push_back(m_current.draw);
			m_current.draw.indexCount = 0;
		}

		flushStates(m_commands);

		if (m_stateTracker.has(MetalRenderer2DCommandType::SetVS))
		{
			m_commands.emplace_back(MetalRenderer2DCommandType::SetVS, static_cast<uint32>(m_buffer.vertexShaders.size()));
			m_buffer.vertexShaders.push_back(m_current.vertexShader);
		}

		if (m_stateTracker.has(MetalRenderer2DCommandType::SetPS))
		{
			m_commands.emplace_back(MetalRenderer2DCommandType::SetPS, static_cast<uint32>(m_buffer.pixelShaders.size()));
			m_buffer.pixelShaders.push_back(m_current.pixelShader);
		}

		flushTransform(m_commands);

		for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
		{
			const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::VSTexture0) + i);

			if (m_stateTracker.has(command))
			{
				m_commands.emplace_back(command, static_cast<uint32>(m_buffer.vsTextures[i].size()));
				m_buffer.vsTextures[i].push_back(m_current.vsTextures[i]);
			}
		}

		for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
		{
			const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::PSTexture0) + i);
			
			if (m_stateTracker.has(command))
			{
				m_commands.emplace_back(command, static_cast<uint32>(m_buffer.psTextures[i].size()));
				m_buffer.psTextures[i].push_back(m_current.psTextures[i]);
			}
		}

		if (m_stateTracker.has(MetalRenderer2DCommandType::SetConstantBuffer))
		{
			const uint32 first = static_cast<uint32>(m_constantBuffers.size());
			m_constantBuffers.flush();
			for (uint32 index = first; index < m_constantBuffers.size(); ++index)
			{
				m_commands.emplace_back(MetalRenderer2DCommandType::SetConstantBuffer, index);
			}
		}

		m_stateTracker.clear();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCommands
	//
	////////////////////////////////////////////////////////////////

	const Array<MetalRenderer2DCommand>& MetalRenderer2DCommandManager::getCommands() const noexcept
	{
		return m_commands;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushProceduralDraw, getProceduralDraw
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushProceduralDraw(const uint32 vertexCount)
	{
		// 通常の保留 Draw も確定し、同じ状態でも専用 Draw の前後で結合しない。
		if (m_current.draw.indexCount || m_stateTracker.hasStateChange())
		{
			flush();
		}

		m_commands.emplace_back(MetalRenderer2DCommandType::DrawProcedural, static_cast<uint32>(m_buffer.proceduralDraws.size()));
		m_buffer.proceduralDraws.push_back(vertexCount);
	}

	uint32 MetalRenderer2DCommandManager::getProceduralDraw(const uint32 index) const noexcept
	{
		return m_buffer.proceduralDraws[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushDraw, getDraw
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushDraw(const uint32 indexCount)
	{
		if (m_stateTracker.hasStateChange())
		{
			flush();
		}

		m_current.draw.indexCount += indexCount;
	}

	const MetalDrawCommand& MetalRenderer2DCommandManager::getDraw(const uint32 index) const noexcept
	{
		return m_buffer.draws[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushBaseVertex
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushBaseVertex(const uint32 baseVertex)
	{
		if (m_current.draw.baseVertex == baseVertex)
		{
			return;
		}

		// 描画状態が同じでも、異なる頂点区間のインデックスを一つの Draw にまとめない。
		if (m_current.draw.indexCount)
		{
			flush();
		}

		// 頂点だけの図形は Draw を登録しないため、基準位置は確保時に更新する。
		m_current.draw.baseVertex = baseVertex;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushEngineVS, pushCustomVS, getVS
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushEngineVS(const VertexShader::IDType id)
	{
		UpdateRenderer2DState(m_stateTracker, MetalRenderer2DCommandType::SetVS, id,
			m_current.vertexShader, m_buffer.vertexShaders);
	}

	void MetalRenderer2DCommandManager::pushCustomVS(const VertexShader& vs)
	{
		UpdateRenderer2DCustomShaderState(m_stateTracker, MetalRenderer2DCommandType::SetVS, vs,
			m_current.vertexShader, m_buffer.vertexShaders, m_reserved.vertexShaders);
	}

	VertexShader::IDType MetalRenderer2DCommandManager::getVS(const uint32 index) const
	{
		return m_buffer.vertexShaders[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushEnginePS, pushCustomPS, getPS
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushEnginePS(const PixelShader::IDType id)
	{
		UpdateRenderer2DState(m_stateTracker, MetalRenderer2DCommandType::SetPS, id,
			m_current.pixelShader, m_buffer.pixelShaders);
	}

	void MetalRenderer2DCommandManager::pushCustomPS(const PixelShader& ps)
	{
		UpdateRenderer2DCustomShaderState(m_stateTracker, MetalRenderer2DCommandType::SetPS, ps,
			m_current.pixelShader, m_buffer.pixelShaders, m_reserved.pixelShaders);
	}

	PixelShader::IDType MetalRenderer2DCommandManager::getPS(const uint32 index) const
	{
		return m_buffer.pixelShaders[index];
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushVSTextureUnbind, pushVSTexture, getVSTexture, getCurrentVSTextures
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushVSTextureUnbind(const uint32 slot)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		static constexpr auto InvalidID = Texture::IDType::Invalid();
		const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::VSTexture0) + slot);
		UpdateRenderer2DState(m_stateTracker, command, InvalidID,
			m_current.vsTextures[slot], m_buffer.vsTextures[slot]);
	}

	void MetalRenderer2DCommandManager::pushVSTexture(const uint32 slot, const Texture& texture)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::VSTexture0) + slot);
		UpdateRenderer2DTextureState(m_stateTracker, command, texture,
			m_current.vsTextures[slot], m_buffer.vsTextures[slot], m_reserved.textures);
	}
	
	const Texture::IDType& MetalRenderer2DCommandManager::getVSTexture(const uint32 slot, const uint32 index) const
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		return m_buffer.vsTextures[slot][index];
	}

	const std::array<Texture::IDType, Graphics::TextureSlotCount>& MetalRenderer2DCommandManager::getCurrentVSTextures() const
	{
		return m_current.vsTextures;
	}

	////////////////////////////////////////////////////////////////
	//
	//	pushPSTextureUnbind, pushPSTexture, getPSTexture, getCurrentPSTextures
	//
	////////////////////////////////////////////////////////////////

	void MetalRenderer2DCommandManager::pushPSTextureUnbind(const uint32 slot)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		static constexpr auto InvalidID = Texture::IDType::Invalid();
		const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::PSTexture0) + slot);
		UpdateRenderer2DState(m_stateTracker, command, InvalidID,
			m_current.psTextures[slot], m_buffer.psTextures[slot]);
	}

	void MetalRenderer2DCommandManager::pushPSTexture(const uint32 slot, const Texture& texture)
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		const auto command = ToEnum<MetalRenderer2DCommandType>(FromEnum(MetalRenderer2DCommandType::PSTexture0) + slot);
		UpdateRenderer2DTextureState(m_stateTracker, command, texture,
			m_current.psTextures[slot], m_buffer.psTextures[slot], m_reserved.textures);
	}

	const Texture::IDType& MetalRenderer2DCommandManager::getPSTexture(const uint32 slot, const uint32 index) const
	{
		SIV3D_ASSERT(slot < Graphics::TextureSlotCount);

		return m_buffer.psTextures[slot][index];
	}

	const std::array<Texture::IDType, Graphics::TextureSlotCount>& MetalRenderer2DCommandManager::getCurrentPSTextures() const
	{
		return m_current.psTextures;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> MetalRenderer2DCommandManager::MakeDefaultTextures()
	{
		std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> result;
		
		result.fill(Array<Texture::IDType>{ Texture::IDType::Invalid() });
		
		return result;
	}
}
