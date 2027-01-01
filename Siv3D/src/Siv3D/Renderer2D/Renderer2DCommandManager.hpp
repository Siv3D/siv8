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
# include <array>
# include <initializer_list>
# include <memory>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/Array.hpp>
# include <Siv3D/Graphics.hpp>
# include <Siv3D/HashMap.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/PixelShader.hpp>
# include <Siv3D/Texture.hpp>
# include <Siv3D/VertexShader.hpp>
# include "ConstantBuffer2DCommands.hpp"
# include "Renderer2DCustomShaders.hpp"
# include "Renderer2DStateCommands.hpp"

namespace s3d
{
	// コマンドの記録順と再生までの参照を管理する。頂点バッチの切り替えは各バックエンドが行う。
	template <class Command, class Draw>
	class Renderer2DCommandManager : public Renderer2DStateCommands<Command>
	{
		using CommandType = decltype(Command::type);
		using TextureIDs = std::array<Texture::IDType, Graphics::TextureSlotCount>;
		static constexpr uint32 GradientRampSlot = 2;

		struct TextureSlots
		{
			TextureIDs current;
			std::array<Array<Texture::IDType>, Graphics::TextureSlotCount> recorded;
			std::array<Optional<Texture>, Graphics::TextureSlotCount> scoped;
		};

	public:

		const Array<Command>& getCommands() const noexcept { return m_commands; }
		const Draw& getDraw(const uint32 index) const noexcept { return m_draws[index]; }
		uint32 getProceduralDraw(const uint32 index) const noexcept { return m_proceduralDraws[index]; }

		bool hasDraws() const noexcept
		{
			return (m_currentDraw.indexCount || not m_draws.isEmpty() || not m_proceduralDraws.isEmpty());
		}

		// 直前の Draw を確定してから、次の描画に使う変更だけを記録する。再生用の参照は保持する。
		void flush()
		{
			if (m_currentDraw.indexCount)
			{
				m_commands.emplace_back(CommandType::Draw, static_cast<uint32>(m_draws.size()));
				m_draws.push_back(m_currentDraw);
				m_currentDraw.advance();
			}

			this->flushStates(m_commands);
			recordBindings<false>();

			if (m_stateTracker.has(CommandType::SetConstantBuffer))
			{
				const uint32 first = static_cast<uint32>(m_constantBuffers.size());
				m_constantBuffers.flush();
				recordConstantBuffers(first);
			}

			m_stateTracker.clear();
		}

		void pushProceduralDraw(const uint32 vertexCount)
		{
			// 頂点 ID は毎回 0 から始まるので、前後の描画と結合しない。
			if (m_currentDraw.indexCount || m_stateTracker.hasStateChange())
			{
				flush();
			}

			m_commands.emplace_back(CommandType::DrawProcedural, static_cast<uint32>(m_proceduralDraws.size()));
			m_proceduralDraws.push_back(vertexCount);
		}

		void pushConstantBuffer(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity = 0)
		{
			m_constantBuffers.push(stage, slot, data, size, capacity);
			updateConstantBufferState();
		}

		uint32 beginConstantBufferScope(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity = 0)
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

		void endConstantBufferScope(const ShaderStage stage, const uint32 slot, const uint32 previous)
		{
			m_constantBuffers.restore(stage, slot, previous);
			updateConstantBufferState();
		}

		// 配色は不変。直近の一件を保持し、同じ配色なら前の描画後に保留された PS b2 の復元を相殺する。
		[[nodiscard]]
		uint32 beginGradientRamp(const std::shared_ptr<const Array<Float4>>& data)
		{
			SIV3D_ASSERT(data && not data->isEmpty());
			if (m_gradientRamp == data)
			{
				const uint32 previous = m_constantBuffers.applySaved(ShaderStage::Pixel, GradientRampSlot, m_gradientSnapshot);
				updateConstantBufferState();
				return previous;
			}

			const uint32 previous = beginConstantBufferScope(ShaderStage::Pixel, GradientRampSlot, data->data(), data->size_bytes());
			m_constantBuffers.release(m_gradientSnapshot);
			m_gradientSnapshot = m_constantBuffers.save(ShaderStage::Pixel, GradientRampSlot);
			m_gradientRamp = data;
			return previous;
		}

		void endGradientRamp(const uint32 previous) noexcept
		{
			endConstantBufferScope(ShaderStage::Pixel, GradientRampSlot, previous);
		}

		const ConstantBuffer2DCommands& getConstantBuffers() const noexcept { return m_constantBuffers; }

		void pushEngineVS(const VertexShader::IDType id)
		{
			UpdateRenderer2DState(m_stateTracker, CommandType::SetVS, id, m_currentVS, m_vertexShaders);
		}

		void pushCustomVS(const VertexShader& vs)
		{
			UpdateRenderer2DCustomShaderState(m_stateTracker, CommandType::SetVS, vs, m_currentVS, m_vertexShaders, m_reservedVS);
		}

		VertexShader::IDType getVS(const uint32 index) const { return m_vertexShaders[index]; }

		void pushEnginePS(const PixelShader::IDType id)
		{
			UpdateRenderer2DState(m_stateTracker, CommandType::SetPS, id, m_currentPS, m_pixelShaders);
		}

		void pushCustomPS(const PixelShader& ps)
		{
			UpdateRenderer2DCustomShaderState(m_stateTracker, CommandType::SetPS, ps, m_currentPS, m_pixelShaders, m_reservedPS);
		}

		PixelShader::IDType getPS(const uint32 index) const { return m_pixelShaders[index]; }

		void pushVSTextureUnbind(const uint32 slot)
		{
			unbindTexture(CommandType::VSTexture0, m_vsTextures, slot);
		}

		void pushVSTexture(const uint32 slot, const Texture& texture)
		{
			pushTexture(CommandType::VSTexture0, m_vsTextures, slot, texture);
		}

		const Texture::IDType& getVSTexture(const uint32 slot, const uint32 index) const
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			return m_vsTextures.recorded[slot][index];
		}

		const TextureIDs& getCurrentVSTextures() const { return m_vsTextures.current; }

		void pushPSTextureUnbind(const uint32 slot)
		{
			unbindTexture(CommandType::PSTexture0, m_psTextures, slot);
		}

		void pushPSTexture(const uint32 slot, const Texture& texture)
		{
			pushTexture(CommandType::PSTexture0, m_psTextures, slot, texture);
		}

		const Texture::IDType& getPSTexture(const uint32 slot, const uint32 index) const
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			return m_psTextures.recorded[slot][index];
		}

		const TextureIDs& getCurrentPSTextures() const { return m_psTextures.current; }

		// Only explicit bindings survive replay. The scope takes ownership of the previous binding.
		void swapScopedTexture(const ShaderStage stage, const uint32 slot, Optional<Texture>& texture)
		{
			const bool vertex = (stage == ShaderStage::Vertex);
			SIV3D_ASSERT((slot < Graphics::TextureSlotCount) && (vertex || (slot != 0)));
			auto& slots = (vertex ? m_vsTextures : m_psTextures);
			const auto first = (vertex ? CommandType::VSTexture0 : CommandType::PSTexture0);
			if (texture)
			{
				pushTexture(first, slots, slot, *texture);
			}
			else
			{
				unbindTexture(first, slots, slot);
			}
			slots.scoped[slot].swap(texture);
		}

		bool hasScopedTexture(const Texture::IDType id) const noexcept
		{
			// PS 0 belongs to ordinary draws and expires when the target switch flushes them.
			for (uint32 slot = 0; slot < Graphics::TextureSlotCount; ++slot)
			{
				if ((m_vsTextures.current[slot] == id) || ((slot != 0) && (m_psTextures.current[slot] == id)))
				{
					return true;
				}
			}
			return false;
		}

	protected:

		using Renderer2DStateCommands<Command>::m_stateTracker;

		Renderer2DCommandManager() = default;

		Array<Command> m_commands;
		Draw m_currentDraw;

		// 再生済みの参照を解放し、継続中の定数スコープは同じスナップショットから再開する。
		void resetCommands(const Renderer2DCustomShaders& shaders, const std::initializer_list<Command> initialCommands = {})
		{
			if (m_gradientSnapshot)
			{
				m_constantBuffers.release(m_gradientSnapshot);
				m_gradientSnapshot = 0;
				m_gradientRamp.reset();
			}
			m_constantBuffers.reset();
			m_commands = initialCommands;
			m_stateTracker.clear();
			m_currentDraw = {};
			m_draws.clear();
			m_proceduralDraws.clear();
			m_reservedTextures.clear();
			m_reservedVS.clear();
			m_reservedPS.clear();

			this->resetStates(m_commands);
			recordBindings<true>();
			recordConstantBuffers(0);

			// 描画をまたいで有効なカスタムシェーダを、次のコマンド列でも保持する。
			if (shaders.vs)
			{
				pushCustomVS(*shaders.vs);
			}
			if (shaders.ps)
			{
				pushCustomPS(*shaders.ps);
			}
		}

	private:

		Array<Draw> m_draws;
		Array<uint32> m_proceduralDraws;
		ConstantBuffer2DCommands m_constantBuffers;
		std::shared_ptr<const Array<Float4>> m_gradientRamp;
		uint32 m_gradientSnapshot = 0;

		VertexShader::IDType m_currentVS;
		PixelShader::IDType m_currentPS;
		Array<VertexShader::IDType> m_vertexShaders;
		Array<PixelShader::IDType> m_pixelShaders;
		TextureSlots m_vsTextures;
		TextureSlots m_psTextures;

		HashMap<Texture::IDType, Texture> m_reservedTextures;
		HashMap<VertexShader::IDType, VertexShader> m_reservedVS;
		HashMap<PixelShader::IDType, PixelShader> m_reservedPS;

		void updateConstantBufferState()
		{
			if (m_constantBuffers.hasStateChange())
			{
				m_stateTracker.set(CommandType::SetConstantBuffer);
			}
			else
			{
				m_stateTracker.clear(CommandType::SetConstantBuffer);
			}
		}

		void recordConstantBuffers(const uint32 first)
		{
			for (uint32 index = first; index < m_constantBuffers.size(); ++index)
			{
				m_commands.emplace_back(CommandType::SetConstantBuffer, index);
			}
		}

		void unbindTexture(const CommandType first, TextureSlots& slots, const uint32 slot)
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			UpdateRenderer2DState(m_stateTracker, this->SlotCommand(first, slot), Texture::IDType::Invalid(),
				slots.current[slot], slots.recorded[slot]);
		}

		void pushTexture(const CommandType first, TextureSlots& slots, const uint32 slot, const Texture& texture)
		{
			SIV3D_ASSERT(slot < Graphics::TextureSlotCount);
			UpdateRenderer2DTextureState(m_stateTracker, this->SlotCommand(first, slot), texture,
				slots.current[slot], slots.recorded[slot], m_reservedTextures);
		}

		template <bool Reset>
		void recordBindings()
		{
			const auto record = [&]<class ID>(const CommandType type, ID& current, Array<ID>& values)
			{
				if constexpr (Reset)
				{
					current = ID::Invalid();
					values = { current };
					m_commands.emplace_back(type, 0);
				}
				else
				{
					this->flushState(m_commands, type, current, values);
				}
			};

			record(CommandType::SetVS, m_currentVS, m_vertexShaders);
			record(CommandType::SetPS, m_currentPS, m_pixelShaders);

			if constexpr (Reset)
			{
				this->resetTransform(m_commands);
			}
			else
			{
				this->flushTransform(m_commands);
			}

			const auto recordTextures = [&](const CommandType first, TextureSlots& slots)
			{
				for (uint32 i = 0; i < Graphics::TextureSlotCount; ++i)
				{
					record(this->SlotCommand(first, i), slots.current[i], slots.recorded[i]);
					if constexpr (Reset)
					{
						if (slots.scoped[i])
						{
							pushTexture(first, slots, i, *slots.scoped[i]);
						}
					}
				}
			};

			if (Reset || m_stateTracker.template hasAny<Graphics::TextureSlotCount>(CommandType::VSTexture0))
			{
				recordTextures(CommandType::VSTexture0, m_vsTextures);
			}
			if (Reset || m_stateTracker.template hasAny<Graphics::TextureSlotCount>(CommandType::PSTexture0))
			{
				recordTextures(CommandType::PSTexture0, m_psTextures);
			}
		}
	};
}
