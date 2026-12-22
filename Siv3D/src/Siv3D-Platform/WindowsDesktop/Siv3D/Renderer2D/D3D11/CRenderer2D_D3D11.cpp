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

# include "CRenderer2D_D3D11.hpp"
# include <Siv3D/Blob.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/Mat3x2.hpp>
# include <Siv3D/Mat3x3.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineShader/IEngineShader.hpp>
# include <Siv3D/ConstantBuffer/D3D11/ConstantBuffer_D3D11.hpp>
# include <Siv3D/Renderer/D3D11/D3D11Diagnostics.hpp>
# include <Siv3D/Texture/D3D11/CTexture_D3D11.hpp>
# include <Siv3D/Profiler/IProfiler.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/FmtOptional.hpp>
# include <Siv3D/EngineLog.hpp>
# include <bit>
# include <cstring>
# include <span>

/*
#	define LOG_COMMAND(...) LOG_TRACE(__VA_ARGS__)
/*/
#	define LOG_COMMAND(...) ((void)0)
//*/

namespace s3d
{
	namespace
	{
		[[nodiscard]]
		static constexpr D3D11_VIEWPORT MakeViewport(const Point pos, const Size size) noexcept
		{
			return{
				.TopLeftX	= static_cast<float>(pos.x),
				.TopLeftY	= static_cast<float>(pos.y),
				.Width		= static_cast<float>(size.x),
				.Height		= static_cast<float>(size.y),
				.MinDepth	= D3D11_MIN_DEPTH,
				.MaxDepth	= D3D11_MAX_DEPTH,
			};
		}

		// One replay owns the bindings. The renderer keeps the native pages for subsequent flushes.
		struct CustomConstantBatch
		{
			static constexpr uint32 ConstantSize = 16;
			static constexpr uint32 Alignment = (16 * ConstantSize);
			static constexpr uint32 PageSize = (D3D11_REQ_CONSTANT_BUFFER_ELEMENT_COUNT * ConstantSize);

			ID3D11Device* device;
			ID3D11DeviceContext1* context;
			std::span<ComPtr<ID3D11Buffer>> pages;
			const ConstantBuffer2DCommands& commands;

			std::array<std::array<uint32, Graphics::ConstantBufferSlotCount>, 2> boundPages{};
			ID3D11Buffer* page = nullptr;
			uint32 pageBit = 0;
			uint32 offset = PageSize;

			[[nodiscard]]
			static constexpr uint32 AlignedSize(const size_t size) noexcept
			{
				return ((static_cast<uint32>(size) + Alignment - 1) & ~(Alignment - 1));
			}

			void uploadPage(const uint32 first)
			{
				// DISCARD invalidates the entire buffer, including values still used by other slots.
				static_assert((2 * Graphics::ConstantBufferSlotCount) < 32);
				uint32 used = 0;
				for (const auto& stage : boundPages)
				{
					for (const uint32 bit : stage)
					{
						used |= bit;
					}
				}

				const uint32 index = std::countr_one(used);
				auto& buffer = pages[index];
				if (not buffer)
				{
					const D3D11_BUFFER_DESC desc{
						.ByteWidth = PageSize,
						.Usage = D3D11_USAGE_DYNAMIC,
						.BindFlags = D3D11_BIND_CONSTANT_BUFFER,
						.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE,
					};
					if (const HRESULT hr = device->CreateBuffer(&desc, nullptr, &buffer); FAILED(hr))
					{
						throw InternalEngineError{ fmt::format("CreateBuffer() failed for custom 2D constants: HRESULT={}",
							D3D11Diagnostics::FormatHRESULT(hr)) };
					}
				}

				page = buffer.Get();
				pageBit = (1u << index);
				offset = 0;
				D3D11_MAPPED_SUBRESOURCE mapped{};
				if (const HRESULT hr = context->Map(page, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped); FAILED(hr))
				{
					throw InternalEngineError{ fmt::format("Map() failed for custom 2D constants: HRESULT={}",
						D3D11Diagnostics::FormatHRESULT(hr)) };
				}
				if (not mapped.pData)
				{
					context->Unmap(page, 0);
					throw InternalEngineError{ "Map() returned no storage for custom 2D constants" };
				}

				writePage(static_cast<std::byte*>(mapped.pData), first);
				context->Unmap(page, 0);
			}

			// SetConstantBuffer indices follow the finalized snapshots in order. A clear consumes no space.
			void writePage(std::byte* destination, const uint32 first) const noexcept
			{
				uint32 written = 0;
				for (uint32 i = first; i < commands.size(); ++i)
				{
					const auto& cb = commands.get(i);
					if (not cb.size)
					{
						continue;
					}
					const uint32 size = AlignedSize(cb.size);
					if (PageSize < (written + size))
					{
						break;
					}
					std::memcpy((destination + written), commands.data(cb), cb.size);
					written += size;
				}
			}

			void bind(const uint32 index)
			{
				const auto& cb = commands.get(index);
				auto& binding = boundPages[FromEnum(cb.stage)][cb.slot];
				ID3D11Buffer* buffer = nullptr;
				uint32 first = 0, count = 0;
				if (cb.size)
				{
					const uint32 size = AlignedSize(cb.size);
					if (PageSize < (offset + size))
					{
						uploadPage(index);
					}
					buffer = page;
					binding = pageBit;
					first = (offset / ConstantSize);
					count = (size / ConstantSize);
					offset += size;
				}
				else
				{
					binding = 0;
				}

				if (cb.stage == ShaderStage::Vertex)
				{
					context->VSSetConstantBuffers1(cb.slot, 1, &buffer, &first, &count);
				}
				else
				{
					context->PSSetConstantBuffers1(cb.slot, 1, &buffer, &first, &count);
				}
			}
		};
	}

	struct CommandState
	{
		BatchInfo2D batchInfo;
		
		RasterizerState rasterizerState = RasterizerState::Default2D;
		
		Optional<Rect> scissorRect;

		Mat3x3 transform = Mat3x3::Identity();

		Mat3x2 screenMat = Mat3x2::Identity();
	};

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	////////////////////////////////////////////////////////////////

	CRenderer2D_D3D11::~CRenderer2D_D3D11()
	{
		LOG_SCOPED_DEBUG("CRenderer2D_D3D11::~CRenderer2D_D3D11()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CRenderer2D_D3D11::init()
	{
		LOG_SCOPED_DEBUG("CRenderer2D_D3D11::init()");

		// 各種ポインタを保存
		{
			m_pRenderer	= static_cast<CRenderer_D3D11*>(SIV3D_ENGINE(Renderer));
			m_pShader	= static_cast<CShader_D3D11*>(SIV3D_ENGINE(Shader));
			m_pTexture	= static_cast<CTexture_D3D11*>(SIV3D_ENGINE(Texture));
			m_device	= m_pRenderer->getDevice().getDevice();
			m_context	= m_pRenderer->getDevice().getContext();
		}
		
		// 標準 InputLayout を作成
		{
			const D3D11_INPUT_ELEMENT_DESC layout[3] = {
				{ "POSITION", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  0, D3D11_INPUT_PER_VERTEX_DATA, 0 },
				{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,       0,  8, D3D11_INPUT_PER_VERTEX_DATA, 0 },
				{ "COLOR",    0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0 },
			};

			{
				const Blob& bytecode = SIV3D_ENGINE(EngineShader)->getVS(EngineVS::Shape2D).getBytecode();

				if (FAILED(m_device->CreateInputLayout(layout, 3, bytecode.data(), bytecode.size(), &m_inputLayout)))
				{
					throw InternalEngineError{ "ID3D11Device::CreateInputLayout() failed" };
				}
			}

			if (not m_vertexBufferManager2D.init(m_device, m_context))
			{
				throw InternalEngineError{ "D3D11VertexBufferManager2D::init() failed" };
			}
		}

		m_engineShader.init(*SIV3D_ENGINE(EngineShader));

		initShadowTexture();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setConstantBuffer
	//
	////////////////////////////////////////////////////////////////

	void CRenderer2D_D3D11::setConstantBuffer(const ShaderStage stage, const uint32 slot, const void* data, const size_t size)
	{
		m_commandManager.pushConstantBuffer(stage, slot, data, size);
	}

	////////////////////////////////////////////////////////////////
	//
	//	beginConstantBufferScope, endConstantBufferScope
	//
	////////////////////////////////////////////////////////////////

	uint32 CRenderer2D_D3D11::beginConstantBufferScope(const ShaderStage stage, const uint32 slot, const void* data, const size_t size, const size_t capacity)
	{
		return m_commandManager.beginConstantBufferScope(stage, slot, data, size, capacity);
	}

	void CRenderer2D_D3D11::endConstantBufferScope(const ShaderStage stage, const uint32 slot, const uint32 previous)
	{
		m_commandManager.endConstantBufferScope(stage, slot, previous);
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	void CRenderer2D_D3D11::flush()
	{
		ScopeExit cleanUp = [this]()
		{
			// End the native pass before clear/readback/mip generation or a new target.
			m_context->OMSetRenderTargets(0, nullptr, nullptr);
			const std::array<ID3D11ShaderResourceView*, Graphics::TextureSlotCount> empty{};
			m_context->VSSetShaderResources(0, Graphics::TextureSlotCount, empty.data());
			m_context->PSSetShaderResources(0, Graphics::TextureSlotCount, empty.data());
			m_vertexBufferManager2D.reset();
			m_commandManager.reset(m_currentCustomShader);
		};

		struct Stat
		{
			uint32 drawCalls = 0;
			uint32 triangleCount = 0;
		} stat;

		m_commandManager.flush();
		m_context->IASetInputLayout(m_inputLayout.Get());
		// 他のレンダラーによる変更を持ち込まないよう、未設定スロットも含めて確立する。
		// 独自定数は、この後に実行するコマンド列の先頭で保存値を再適用する。
		const auto getBuffer = [](IConstantBuffer* buffer) noexcept -> ID3D11Buffer*
		{
			return (buffer ? static_cast<ConstantBuffer_D3D11*>(buffer)->getBuffer() : nullptr);
		};
		const std::array<ID3D11Buffer*, Graphics::ConstantBufferSlotCount> vsBuffers{
			getBuffer(m_vsConstants._base())
		};
		const std::array<ID3D11Buffer*, Graphics::ConstantBufferSlotCount> psBuffers{
			getBuffer(m_psConstants._base()), getBuffer(m_psEffectConstants._base())
		};
		m_context->VSSetConstantBuffers(0, Graphics::ConstantBufferSlotCount, vsBuffers.data());
		m_context->PSSetConstantBuffers(0, Graphics::ConstantBufferSlotCount, psBuffers.data());

		const Size currentRenderTargetSize = m_renderTargets ? m_renderTargets.size() : m_pRenderer->getSceneBufferSize();
		const Float2 sceneScale = m_commandManager.getSceneScale();
		{
			const D3D11_VIEWPORT viewport = MakeViewport(Point{ 0, 0 }, currentRenderTargetSize);
			m_context->RSSetViewports(1, &viewport);
		}

		// A previous renderer may have left a shader view of this output bound.
		const std::array<ID3D11ShaderResourceView*, Graphics::TextureSlotCount> emptyTextures{};
		m_context->VSSetShaderResources(0, Graphics::TextureSlotCount, emptyTextures.data());
		m_context->PSSetShaderResources(0, Graphics::TextureSlotCount, emptyTextures.data());
		if (m_renderTargets)
		{
			// The RTV selects the MSAA image for MSRenderTexture; its SRV selects the resolve result.
			std::array<ID3D11RenderTargetView*, detail::RenderTargetState::MaxCount> targets{};
			for (uint32 i = 0; i < m_renderTargets.count; ++i)
			{
				targets[i] = m_pTexture->getRTV(m_renderTargets.colors[i]->id());
			}
			m_context->OMSetRenderTargets(m_renderTargets.count, targets.data(), nullptr);
		}
		else
		{
			m_pRenderer->getBackBuffer().bindSceneTextureAsRenderTarget();
		}
		m_pRenderer->getDepthStencilState().set(DepthStencilState::Default2D);

		LOG_COMMAND("----");

		CustomConstantBatch constants{ m_device, m_context, m_customConstantPages, m_commandManager.getConstantBuffers() };
		CommandState commandState;
		commandState.screenMat = Mat3x2::Screen(currentRenderTargetSize);
		BlendState currentBlend = BlendState::Default2D;
		uint8 colorWriteMask = 1;
		const uint32 colorCount = m_renderTargets ? m_renderTargets.count : 1;

		for (const auto& command : m_commandManager.getCommands())
		{
			switch (command.type)
			{
			case D3D11Renderer2DCommandType::Null:
				{
					LOG_COMMAND("Null");
					break;
				}
			case D3D11Renderer2DCommandType::SetBuffers:
				{
					m_vertexBufferManager2D.setBuffers();
					LOG_COMMAND(fmt::format("SetBuffers[{}]", command.index));
					break;
				}
			case D3D11Renderer2DCommandType::UpdateBuffers:
				{
					commandState.batchInfo = m_vertexBufferManager2D.commitBuffers(command.index);
					LOG_COMMAND(fmt::format("UpdateBuffers[{}] BatchInfo(indexCount = {}, startIndexLocation = {}, baseVertexLocation = {})",
						command.index, commandState.batchInfo.indexCount, commandState.batchInfo.startIndexLocation, commandState.batchInfo.baseVertexLocation));
					break;
				}
			case D3D11Renderer2DCommandType::Draw:
				{
					m_vsConstants._update_if_dirty();
					m_psConstants._update_if_dirty();
					m_psEffectConstants._update_if_dirty();

					const D3D11DrawCommand& draw = m_commandManager.getDraw(command.index);
					const uint32 indexCount = draw.indexCount;
					const uint32 startIndexLocation = (commandState.batchInfo.startIndexLocation + draw.startIndex);
					const uint32 baseVertexLocation = commandState.batchInfo.baseVertexLocation;

					m_context->DrawIndexed(indexCount, startIndexLocation, baseVertexLocation);
					
					++stat.drawCalls;
					stat.triangleCount += (indexCount / 3);
					LOG_COMMAND(fmt::format("Draw[{}] indexCount = {}, startIndexLocation = {}", command.index, indexCount, startIndexLocation));
					break;
				}
			case D3D11Renderer2DCommandType::DrawProcedural:
				{
					m_vsConstants._update_if_dirty();
					m_psConstants._update_if_dirty();
					m_psEffectConstants._update_if_dirty();

					const uint32 vertexCount = m_commandManager.getProceduralDraw(command.index);
					m_context->IASetInputLayout(nullptr);
					m_context->Draw(vertexCount, 0);
					m_context->IASetInputLayout(m_inputLayout.Get());

					++stat.drawCalls;
					stat.triangleCount += (vertexCount / 3);
					LOG_COMMAND(fmt::format("DrawProcedural[{}] vertexCount = {}", command.index, vertexCount));
					break;
				}
			case D3D11Renderer2DCommandType::SetConstantBuffer:
				{
					constants.bind(command.index);
					break;
				}
			case D3D11Renderer2DCommandType::ColorMul:
				{
					const Float4 colorMul = m_commandManager.getColorMul(command.index);
					m_vsConstants->colorMul = colorMul;
					m_psConstants->patternBackgroundColorMul = colorMul;
					LOG_COMMAND(fmt::format("ColorMul[{}] {}", command.index, colorMul));
					break;
				}
			case D3D11Renderer2DCommandType::ColorAdd:
				{
					const Float3 colorAdd = m_commandManager.getColorAdd(command.index);
					m_psConstants->colorAdd.set(colorAdd, 0.0f);
					LOG_COMMAND(fmt::format("ColorAdd[{}] {}", command.index, colorAdd));
					break;
				}
			case D3D11Renderer2DCommandType::PatternParameters:
				{
					const auto& patternParameter = m_commandManager.getPatternParameter(command.index);
					m_psEffectConstants->setPattern(patternParameter);
					LOG_COMMAND(fmt::format("PatternParameters[{}]", command.index));
					break;
				}
			case D3D11Renderer2DCommandType::BlendState:
				{
					currentBlend = m_commandManager.getBlendState(command.index);
					m_pRenderer->getBlendState().set(currentBlend, Float4{ 0, 0, 0, 0 }, colorWriteMask);
					LOG_COMMAND(fmt::format("BlendState[{}]", command.index));
					break;
				}
			case D3D11Renderer2DCommandType::RasterizerState:
				{
					const auto& rasterizerState = m_commandManager.getRasterizerState(command.index);
					commandState.rasterizerState = rasterizerState;

					if (commandState.scissorRect)
					{
						m_pRenderer->getRasterizerState().set(rasterizerState, true);
					}
					else
					{
						m_pRenderer->getRasterizerState().set(rasterizerState, false);
					}

					LOG_COMMAND(fmt::format("RasterizerState[{}]", command.index));
					break;
				}
			case D3D11Renderer2DCommandType::VSSamplerState0:
			case D3D11Renderer2DCommandType::VSSamplerState1:
			case D3D11Renderer2DCommandType::VSSamplerState2:
			case D3D11Renderer2DCommandType::VSSamplerState3:
			case D3D11Renderer2DCommandType::VSSamplerState4:
			case D3D11Renderer2DCommandType::VSSamplerState5:
			case D3D11Renderer2DCommandType::VSSamplerState6:
			case D3D11Renderer2DCommandType::VSSamplerState7:
				{
					const uint32 slot = FromEnum(command.type) - FromEnum(D3D11Renderer2DCommandType::VSSamplerState0);
					const auto& samplerState = m_commandManager.getVSSamplerState(slot, command.index);
					m_pRenderer->getSamplerState().setVS(slot, samplerState);
					LOG_COMMAND(fmt::format("VSSamplerState{}[{}] ", slot, command.index));
					break;
				}
			case D3D11Renderer2DCommandType::PSSamplerState0:
			case D3D11Renderer2DCommandType::PSSamplerState1:
			case D3D11Renderer2DCommandType::PSSamplerState2:
			case D3D11Renderer2DCommandType::PSSamplerState3:
			case D3D11Renderer2DCommandType::PSSamplerState4:
			case D3D11Renderer2DCommandType::PSSamplerState5:
			case D3D11Renderer2DCommandType::PSSamplerState6:
			case D3D11Renderer2DCommandType::PSSamplerState7:
				{
					const uint32 slot = FromEnum(command.type) - FromEnum(D3D11Renderer2DCommandType::PSSamplerState0);
					const auto& samplerState = m_commandManager.getPSSamplerState(slot, command.index);
					m_pRenderer->getSamplerState().setPS(slot, samplerState);
					LOG_COMMAND(fmt::format("PSSamplerState{}[{}] ", slot, command.index));
					break;
				}
			case D3D11Renderer2DCommandType::ScissorRect:
				{
					const auto& scissorRect = m_commandManager.getScissorRect(command.index);
					commandState.scissorRect = scissorRect;

					if (scissorRect)
					{
						m_pRenderer->getRasterizerState().set(commandState.rasterizerState, true);
						m_pRenderer->getRasterizerState().setScissorRect(*scissorRect);
					}
					else
					{
						m_pRenderer->getRasterizerState().set(commandState.rasterizerState, false);
					}

					LOG_COMMAND(fmt::format("ScissorRect[{}] {}", command.index, scissorRect));
					break;
				}
			case D3D11Renderer2DCommandType::Viewport:
				{
					const auto& viewport = m_commandManager.getViewport(command.index);
					
					const D3D11_VIEWPORT vp = (viewport ? MakeViewport(viewport->pos, viewport->size) : MakeViewport(Point{ 0, 0 }, currentRenderTargetSize));
					m_context->RSSetViewports(1, &vp);

					commandState.screenMat = Mat3x2::Screen(vp.Width, vp.Height);
					m_vsConstants->setTransform(commandState.transform * Mat3x3{ commandState.screenMat });

					LOG_COMMAND(fmt::format("Viewport[{}] ({}, {}, {}, {})", command.index, vp.TopLeftX, vp.TopLeftY, vp.Width, vp.Height));
					break;
				}
			case D3D11Renderer2DCommandType::SDFParams:
				{
					const auto& sdfParameter = m_commandManager.getSDFParameters(command.index);
					m_psConstants->setSDFParameters(sdfParameter);
					LOG_COMMAND(fmt::format("SDFParams[{}]", command.index));
					break;
				}
			case D3D11Renderer2DCommandType::SetVS:
				{
					const auto vsID = m_commandManager.getVS(command.index);

					if (vsID == VertexShader::IDType::Invalid())
					{
						m_pShader->setVSNull();
						LOG_COMMAND(fmt::format("SetVS[{}]: null", command.index));
					}
					else
					{
						m_pShader->setVS(vsID);
						LOG_COMMAND(fmt::format("SetVS[{}]: {}", command.index, vsID.value()));
					}

					break;
				}
			case D3D11Renderer2DCommandType::SetPS:
				{
					const auto psID = m_commandManager.getPS(command.index);

					if (psID == PixelShader::IDType::Invalid())
					{
						m_pShader->setPSNull();
						LOG_COMMAND(fmt::format("SetPS[{}]: null", command.index));
					}
					else
					{
						m_pShader->setPS(psID);
						if (colorCount > 1)
						{
							colorWriteMask = m_engineShader.isStandardPS(psID) ? uint8{ 1 } : static_cast<uint8>((1u << colorCount) - 1);
							m_pRenderer->getBlendState().set(currentBlend, Float4{ 0, 0, 0, 0 }, colorWriteMask);
						}
						LOG_COMMAND(fmt::format("SetPS[{}]: {}", command.index, psID.value()));
					}

					break;
				}
			case D3D11Renderer2DCommandType::Transform:
				{
					commandState.transform = m_commandManager.getCombinedTransform(command.index);
					// Resolve scene scaling with the target used by this execution, including pending draws.
					if (sceneScale != Float2{ 1.0f, 1.0f })
					{
						commandState.transform = (commandState.transform * Mat3x3{ Mat3x2::Scale(sceneScale) });
					}
					m_vsConstants->setTransform(commandState.transform * Mat3x3{ commandState.screenMat });

					LOG_COMMAND(fmt::format("Transform[{}] {}", command.index, commandState.transform));
					break;
				}
			case D3D11Renderer2DCommandType::VSTexture0:
			case D3D11Renderer2DCommandType::VSTexture1:
			case D3D11Renderer2DCommandType::VSTexture2:
			case D3D11Renderer2DCommandType::VSTexture3:
			case D3D11Renderer2DCommandType::VSTexture4:
			case D3D11Renderer2DCommandType::VSTexture5:
			case D3D11Renderer2DCommandType::VSTexture6:
			case D3D11Renderer2DCommandType::VSTexture7:
				{
					const uint32 slot = (FromEnum(command.type) - FromEnum(D3D11Renderer2DCommandType::VSTexture0));
					const auto& textureID = m_commandManager.getVSTexture(slot, command.index);

					if (textureID.isInvalid())
					{
						ID3D11ShaderResourceView* nullAttach[1] = { nullptr };
						m_context->VSSetShaderResources(slot, 1, nullAttach);
						LOG_COMMAND(fmt::format("VSTexture{}[{}]: null", slot, command.index));
					}
					else
					{
						m_context->VSSetShaderResources(slot, 1, m_pTexture->getSRVPtr(textureID));
						LOG_COMMAND(fmt::format("VSTexture{}[{}]: {}", slot, command.index, textureID.value()));
					}
					
					break;
				}
			case D3D11Renderer2DCommandType::PSTexture0:
			case D3D11Renderer2DCommandType::PSTexture1:
			case D3D11Renderer2DCommandType::PSTexture2:
			case D3D11Renderer2DCommandType::PSTexture3:
			case D3D11Renderer2DCommandType::PSTexture4:
			case D3D11Renderer2DCommandType::PSTexture5:
			case D3D11Renderer2DCommandType::PSTexture6:
			case D3D11Renderer2DCommandType::PSTexture7:
				{
					const uint32 slot = (FromEnum(command.type) - FromEnum(D3D11Renderer2DCommandType::PSTexture0));
					const auto& textureID = m_commandManager.getPSTexture(slot, command.index);

					if (textureID.isInvalid())
					{
						ID3D11ShaderResourceView* nullAttach[1] = { nullptr };
						m_context->PSSetShaderResources(slot, 1, nullAttach);
						LOG_COMMAND(fmt::format("PSTexture{}[{}]: null", slot, command.index));
					}
					else
					{
						m_context->PSSetShaderResources(slot, 1, m_pTexture->getSRVPtr(textureID));
						LOG_COMMAND(fmt::format("PSTexture{}[{}]: {}", slot, command.index, textureID.value()));
					}
					
					break;
				}
			}
		}

		SIV3D_ENGINE(Profiler)->reportStat(ProfilerStat::Renderer2D_DrawCalls, stat.drawCalls);
		SIV3D_ENGINE(Profiler)->reportStat(ProfilerStat::Renderer2D_TriangleCount, stat.triangleCount);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getColorMul, setColorMul
	//
	////////////////////////////////////////////////////////////////

	Float4 CRenderer2D_D3D11::getColorMul() const
	{
		return m_commandManager.getCurrentColorMul();
	}

	void CRenderer2D_D3D11::setColorMul(const Float4& color)
	{
		m_commandManager.pushColorMul(color);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getColorAdd, setColorAdd
	//
	////////////////////////////////////////////////////////////////

	Float3 CRenderer2D_D3D11::getColorAdd() const
	{
		return m_commandManager.getCurrentColorAdd();
	}

	void CRenderer2D_D3D11::setColorAdd(const Float3& color)
	{
		m_commandManager.pushColorAdd(color);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBlendState, setBlendState
	//
	////////////////////////////////////////////////////////////////

	BlendState CRenderer2D_D3D11::getBlendState() const
	{
		return m_commandManager.getCurrentBlendState();
	}

	void CRenderer2D_D3D11::setBlendState(const BlendState& state)
	{
		m_commandManager.pushBlendState(state);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getRasterizerState, setRasterizerState
	//
	////////////////////////////////////////////////////////////////

	RasterizerState CRenderer2D_D3D11::getRasterizerState() const
	{
		return m_commandManager.getCurrentRasterizerState();
	}

	void CRenderer2D_D3D11::setRasterizerState(const RasterizerState& state)
	{
		m_commandManager.pushRasterizerState(state);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getVSSamplerState, setVSSamplerState
	//
	////////////////////////////////////////////////////////////////

	SamplerState CRenderer2D_D3D11::getVSSamplerState(const uint32 slot) const
	{
		return m_commandManager.getCurrentVSSamplerState(slot);
	}

	void CRenderer2D_D3D11::setVSSamplerState(const uint32 slot, const SamplerState& state)
	{
		m_commandManager.pushVSSamplerState(state, slot);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getPSSamplerState, setPSSamplerState
	//
	////////////////////////////////////////////////////////////////

	SamplerState CRenderer2D_D3D11::getPSSamplerState(const uint32 slot) const
	{
		return m_commandManager.getCurrentPSSamplerState(slot);
	}

	void CRenderer2D_D3D11::setPSSamplerState(const uint32 slot, const SamplerState& state)
	{
		m_commandManager.pushPSSamplerState(state, slot);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getScissorRect, setScissorRect
	//
	////////////////////////////////////////////////////////////////

	Optional<Rect> CRenderer2D_D3D11::getScissorRect() const
	{
		return m_commandManager.getCurrentScissorRect();
	}

	void CRenderer2D_D3D11::setScissorRect(const Optional<Rect>& rect)
	{
		m_commandManager.pushScissorRect(rect);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getViewport, setViewport
	//
	////////////////////////////////////////////////////////////////

	Optional<Rect> CRenderer2D_D3D11::getViewport() const
	{
		return m_commandManager.getCurrentViewport();
	}

	void CRenderer2D_D3D11::setViewport(const Optional<Rect>& viewport)
	{
		m_commandManager.pushViewport(viewport);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setSDFParameters
	//
	////////////////////////////////////////////////////////////////

	void CRenderer2D_D3D11::setSDFParameters(const std::array<Float4, 3>& params)
	{
		m_commandManager.pushSDFParameters(params);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCustomVS, setCustomVS
	//
	////////////////////////////////////////////////////////////////

	Optional<VertexShader> CRenderer2D_D3D11::getCustomVS() const
	{
		return m_currentCustomShader.vs;
	}

	void CRenderer2D_D3D11::setCustomVS(const Optional<VertexShader>& vs)
	{
		if (vs && (not vs->isEmpty()))
		{
			m_currentCustomShader.vs = *vs;
			m_commandManager.pushCustomVS(*vs);
		}
		else
		{
			m_currentCustomShader.vs.reset();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCustomPS, setCustomPS
	//
	////////////////////////////////////////////////////////////////

	Optional<PixelShader> CRenderer2D_D3D11::getCustomPS() const
	{
		return m_currentCustomShader.ps;
	}

	void CRenderer2D_D3D11::setCustomPS(const Optional<PixelShader>& ps)
	{
		if (ps && (not ps->isEmpty()))
		{
			m_currentCustomShader.ps = *ps;
			m_commandManager.pushCustomPS(*ps);
		}
		else
		{
			m_currentCustomShader.ps.reset();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLocalTransform, setLocalTransform
	//
	////////////////////////////////////////////////////////////////

	const Mat3x2& CRenderer2D_D3D11::getLocalTransform() const
	{
		return m_commandManager.getCurrentLocalTransform();
	}

	void CRenderer2D_D3D11::setLocalTransform(const Mat3x2& matrix)
	{
		m_commandManager.pushLocalTransform(matrix);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCameraTransform, setCameraTransform
	//
	////////////////////////////////////////////////////////////////

	const Mat3x2& CRenderer2D_D3D11::getCameraTransform() const
	{
		return m_commandManager.getCurrentCameraTransform();
	}

	void CRenderer2D_D3D11::setCameraTransform(const Mat3x2& matrix)
	{
		m_commandManager.pushCameraTransform(matrix);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getQuadWarpTransform, setQuadWarpTransform
	//
	////////////////////////////////////////////////////////////////

	const Mat3x3& CRenderer2D_D3D11::getQuadWarpTransform() const
	{
		return m_commandManager.getCurrentQuadWarpTransform();
	}

	void CRenderer2D_D3D11::setQuadWarpTransform(const Mat3x3& matrix)
	{
		m_commandManager.pushQuadWarpTransform(matrix);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getRMSScaling
	//
	////////////////////////////////////////////////////////////////

	float CRenderer2D_D3D11::getRMSScaling() const noexcept
	{
		return m_commandManager.getCurrentRMSScaling();
	}

	////////////////////////////////////////////////////////////////
	//
	//	createBuffer
	//
	////////////////////////////////////////////////////////////////

	Vertex2DBufferPointer CRenderer2D_D3D11::createBuffer(const uint16 vertexCount, const uint32 indexCount)
	{
		return m_vertexBufferManager2D.requestBuffer(vertexCount, indexCount, m_commandManager);
	}
}
