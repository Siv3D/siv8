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

# include "CRenderer_Metal.hpp"
# include "MetalFramePacingPolicy.hpp"
# include <Siv3D/EngineOption/EngineOptions.hpp>
# if defined(SIV3D_METAL_PACING_BENCHMARK)
# include <MetalPacingBenchmark.hpp>
# endif
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/Window.hpp>
# include <Siv3D/WindowState.hpp>
# include <Siv3D/Image.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Shader/IShader.hpp>
# include <Siv3D/EngineShader/IEngineShader.hpp>
# include <Siv3D/Texture/Metal/CTexture_Metal.hpp>
# include <Siv3D/Shader/Metal/CShader_Metal.hpp>
# include <Siv3D/Renderer2D/Metal/CRenderer2D_Metal.hpp>
# include <Siv3D/Scene/SceneUtility.hpp>
# include <Siv3D/Cursor/ICursor.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>
# include <cstdio>

namespace s3d
{
	void CRenderer_Metal::configureScene(const SceneConfig& config)
	{
		auto state = m_sceneState;
		state.configure(config, Window::GetState());
		applySceneState(state, m_sceneBuffers.sampleCount);
	}

	SceneConfig CRenderer_Metal::getSceneConfig() const noexcept
	{
		return m_sceneState.config;
	}

	void CRenderer_Metal::setSceneSampleCount(const uint32 sampleCount)
	{
		applySceneState(m_sceneState, sampleCount);
	}

	struct VertexData
	{
		simd::float4 position;
		simd::float2 textureCoordinate;
	};

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CRenderer_Metal::~CRenderer_Metal()
	{
		LOG_SCOPED_DEBUG("CRenderer_Metal::~CRenderer_Metal()");

		// Logger が生存している間に、送信済みフレームのエラーを最後に回収する。
		m_frameContext.drain();
		try
		{
			m_frameContext.reportErrors();
		}
		catch (...)
		{
			// ログ出力に失敗しても、残りの破棄処理を継続する。
			std::fputs("Failed to report Metal shutdown errors\n", stderr);
		}

		m_sceneBuffers = {};

		if (m_device)
		{
			m_device->release();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	getName
	//
	////////////////////////////////////////////////////////////////

	StringView CRenderer_Metal::getName() const
	{
		static constexpr StringView name{ U"Metal" };
		return name;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGPUMemoryInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<GPUMemoryInfo> CRenderer_Metal::getGPUMemoryInfo() const noexcept
	{
		if (not m_device)
		{
			return none;
		}

		return GPUMemoryInfo{ m_device->currentAllocatedSize(), m_device->recommendedMaxWorkingSetSize() };
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::init()
	{
		LOG_SCOPED_DEBUG("CRenderer_Metal::init()");
		
		m_pTexture		= static_cast<CTexture_Metal*>(SIV3D_ENGINE(Texture));
		m_pShader		= static_cast<CShader_Metal*>(SIV3D_ENGINE(Shader));
		m_pRenderer2D	= static_cast<CRenderer2D_Metal*>(SIV3D_ENGINE(Renderer2D));

		GLFWwindow* glfwWindow = static_cast<GLFWwindow*>(SIV3D_ENGINE(Window)->getHandle());
		m_metalWindow = ::glfwGetCocoaWindow(glfwWindow);

		if (Internal::GetEngineOptions().framePacing == EngineOption::FramePacing::Smooth)
		{
			m_fixedLimit = MetalFramePacingPolicy::RelaxedLimit;
		}
		# if defined(SIV3D_METAL_PACING_BENCHMARK)
			if (PacingBenchmark::IsFixedTwo())
			{
				m_fixedLimit = MetalFramePacingPolicy::LowLatencyLimit;
			}
		# endif

		m_device = MTL::CreateSystemDefaultDevice();

		const Size& frameBufferSize = Window::GetState().frameBufferSize;
		m_metalLayer = [CAMetalLayer layer];
		m_metalLayer.device = (__bridge id<MTLDevice>)m_device;
		m_metalLayer.pixelFormat = MTLPixelFormatBGRA8Unorm;
		m_metalLayer.drawableSize = CGSizeMake(frameBufferSize.x, frameBufferSize.y);
		
		m_metalWindow.contentView.layer = m_metalLayer;
		m_metalWindow.contentView.wantsLayer = YES;

		m_commandQueue = NS::TransferPtr(m_device->newCommandQueue());
		
		{
			m_sceneState.configure(SceneConfig{}, Window::GetState());
			m_sceneBuffers = createSceneBuffers(m_sceneState.renderResolution(), m_sceneBuffers.sampleCount);
		}
		
		m_renderPipelineState.init(m_device, m_pShader);
		m_samplerState.init(m_device);
		
		SIV3D_ENGINE(Texture)->init();
		SIV3D_ENGINE(Shader)->init();
		SIV3D_ENGINE(EngineShader)->init();

		{
			const PipelineStateDesc pipelineStateDesc
			{
				.vs = SIV3D_ENGINE(EngineShader)->getVS(EngineVS::FullScreenTriangle).id(),
				.ps = SIV3D_ENGINE(EngineShader)->getPS(EnginePS::FullScreenTriangle).id(),
				.pixelFormats = { static_cast<uint16>((MTL::PixelFormat)m_metalLayer.pixelFormat) },
				.sampleCount = 1,
				.blendState = BlendState::Opaque,
			};
			
			m_fullscreenTriangleRenderPipelineState = getRenderPipelineState().get(pipelineStateDesc);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	waitForFrame
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::waitForFrame()
	{
		// 入力の取得後に drawable の空きを待つ時間を減らす。
		# if defined(SIV3D_METAL_PACING_BENCHMARK)
			PacingBenchmark::BeginWait();
		# endif

		if (m_vSyncEnabled)
		{
			updatePresentationDisplay();
		}

		[[maybe_unused]] const size_t limit = (m_displayID ? m_presentations.waitForFrame() : 0);
		# if defined(SIV3D_METAL_PACING_BENCHMARK)
			PacingBenchmark::EndPresentationWait(limit);
		# endif

		const size_t frameIndex = m_frameContext.waitForFrame();
		# if defined(SIV3D_METAL_PACING_BENCHMARK)
			PacingBenchmark::EndWait();
		# endif

		if (m_measureWork)
		{
			m_frameBegin = MetalPresentationTracker::Clock::now();
		}
		m_frameContext.reportErrors();
		m_pRenderer2D->prepareFrame(frameIndex);
	}

	////////////////////////////////////////////////////////////////
	//
	//	beginFrame
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::beginFrame()
	{
		m_sceneStyle.beginFrame();

		if (const Size windowFrameBufferSize = SIV3D_ENGINE(Window)->getState().frameBufferSize;
			(0 < windowFrameBufferSize.x) && (0 < windowFrameBufferSize.y)
			&& (windowFrameBufferSize != getBackBufferSize()))
		{
			resizeBackBuffer(windowFrameBufferSize);
		}
		
		updateSceneBufferSize();
		m_frameContext.beginFrame(m_commandQueue.get());
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::flush()
	{
		m_pRenderer2D->flush(true);
	}

	////////////////////////////////////////////////////////////////
	//
	//	present
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_Metal::present()
	{
		// SceneToBackBuffer
		@autoreleasepool
		{
			MTL::CommandBuffer* commandBuffer = m_frameContext.getCommandBuffer();

			using Clock = MetalPresentationTracker::Clock;
			const bool measure = (m_measureWork && not m_frameContext.hasIntermediateSubmission());
			const auto before = (measure ? Clock::now() : Clock::time_point{});
			# if defined(SIV3D_METAL_PACING_BENCHMARK)
				const bool visible = (m_metalWindow.occlusionState & NSWindowOcclusionStateVisible);
				PacingBenchmark::BeginAcquisition();
			# endif
			CA::MetalDrawable* drawable = (__bridge CA::MetalDrawable*)[m_metalLayer nextDrawable];
			const auto after = (measure ? Clock::now() : Clock::time_point{});
			# if defined(SIV3D_METAL_PACING_BENCHMARK)
				PacingBenchmark::EndAcquisition(drawable, commandBuffer, visible, m_vSyncEnabled);
			# endif

			if (drawable)
			{
				renderSceneToBackBuffer(commandBuffer, drawable->texture());
				if (m_displayID)
				{
					const auto now = Clock::now();
					const double cpuTime = (measure ? std::chrono::duration<double>((before - m_frameBegin) + (now - after)).count() : 0.0);
					m_presentations.track(drawable, (measure ? commandBuffer : nullptr), cpuTime, now);
				}
				commandBuffer->presentDrawable(drawable);
			}
			
			// 表示先がなくてもシーン描画は送信し、スクリーンショットと GPU 完了時の枠の返却を維持する。
			m_frameContext.submit();
			# if defined(SIV3D_METAL_PACING_BENCHMARK)
				PacingBenchmark::Submitted();
			# endif
		}

		return true;
	}

	void CRenderer_Metal::renderSceneToBackBuffer(MTL::CommandBuffer* commandBuffer, MTL::Texture* target)
	{
		NS::SharedPtr<MTL::RenderPassDescriptor> renderPassDescriptor = NS::TransferPtr(MTL::RenderPassDescriptor::alloc()->init());

		MTL::RenderPassColorAttachmentDescriptor* cd = renderPassDescriptor->colorAttachments()->object(0);
		cd->setTexture(target);
		cd->setLoadAction(MTL::LoadActionClear);
		cd->setClearColor(MTL::ClearColor{ m_sceneStyle.letterboxColor.r, m_sceneStyle.letterboxColor.g, m_sceneStyle.letterboxColor.b, 1.0 });
		cd->setStoreAction(MTL::StoreActionStore);

		MTL::RenderCommandEncoder* renderCommandEncoder = commandBuffer->renderCommandEncoder(renderPassDescriptor.get());
		renderCommandEncoder->setRenderPipelineState(m_fullscreenTriangleRenderPipelineState);
		const RectF viewRect = getLetterboxComposition().viewRect;
		const MTL::Viewport viewport = {
			.originX = viewRect.x,
			.originY = viewRect.y,
			.width = viewRect.w,
			.height = viewRect.h,
			.znear = 0.0,
			.zfar = 1.0
		};
		renderCommandEncoder->setViewport(viewport);
		m_samplerState.resetStates();
		m_samplerState.setPS(renderCommandEncoder, 0,
			(m_sceneState.config.scalingFilter == TextureFilter::Nearest) ? SamplerState::ClampNearest : SamplerState::ClampLinear);
		renderCommandEncoder->setFragmentTexture(m_sceneBuffers.nonMSAA.getTexture(), 0);
		renderCommandEncoder->drawPrimitives(MTL::PrimitiveTypeTriangle, NS::UInteger{ 0 }, 3);
		renderCommandEncoder->endEncoding();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneStyle
	//
	////////////////////////////////////////////////////////////////

	SceneStyle& CRenderer_Metal::getSceneStyle() noexcept
	{
		return m_sceneStyle;
	}

	const Size& CRenderer_Metal::getSceneSize() const noexcept
	{
		return m_sceneState.sceneSize;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneBufferSize
	//
	////////////////////////////////////////////////////////////////

	const Size& CRenderer_Metal::getSceneBufferSize() const noexcept
	{
		return m_sceneBuffers.getSceneTexture().size();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLetterboxComposition
	//
	////////////////////////////////////////////////////////////////

	LetterboxComposition CRenderer_Metal::getLetterboxComposition() const noexcept
	{
		return m_sceneState.composition();
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateSceneSize
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::updateSceneSize()
	{
		updateSceneBufferSize();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVSyncEnabled
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::setVSyncEnabled(const bool enabled)
	{
		if (m_vSyncEnabled == enabled)
		{
			return;
		}
		
		m_vSyncEnabled = enabled;
		m_metalLayer.displaySyncEnabled = enabled;

		m_displayID = 0;
		m_measureWork = false;
		m_presentations.reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isVSyncEnabled
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_Metal::isVSyncEnabled() const
	{
		return m_vSyncEnabled;
	}

	////////////////////////////////////////////////////////////////
	//
	//	captureScreenshot
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_Metal::captureScreenshot()
	{
		return captureScreenshot(m_screenCapture);
	}

	bool CRenderer_Metal::captureScreenshot(Image& destination)
	{
		if (not m_frameContext.waitForLastSubmittedFrame())
		{
			return false;
		}

		const Size sceneSize = m_sceneBuffers.nonMSAA.size();
		if (destination.size() != sceneSize)
		{
			destination.resize(sceneSize);
		}

		m_sceneBuffers.nonMSAA.getTexture()->getBytes(destination.data(), destination.bytesPerRow(),
			MTL::Region(0, 0, sceneSize.x, sceneSize.y), 0);

		return (not destination.isEmpty());
	}

	////////////////////////////////////////////////////////////////
	//
	//	getScreenCapture
	//
	////////////////////////////////////////////////////////////////
	
	const Image& CRenderer_Metal::getScreenCapture() const
	{
		return m_screenCapture;
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateSceneBufferSize
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::updateSceneBufferSize()
	{
		auto state = m_sceneState;
		state.updateWindow(Window::GetState());
		applySceneState(state, m_sceneBuffers.sampleCount);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getDevice
	//
	////////////////////////////////////////////////////////////////

	MTL::Device* CRenderer_Metal::getDevice() const noexcept
	{
		return m_device;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCommandQueue
	//
	////////////////////////////////////////////////////////////////

	MTL::CommandQueue* CRenderer_Metal::getCommandQueue() const noexcept
	{
		return m_commandQueue.get();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getFrameContext
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_Metal::finishTextureReadback()
	{
		return m_frameContext.flushAndWait(m_commandQueue.get());
	}

	const MetalFrameContext& CRenderer_Metal::getFrameContext() const noexcept
	{
		return m_frameContext;
	}

	MetalFrameContext& CRenderer_Metal::getFrameContext() noexcept
	{
		return m_frameContext;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneSampleCount
	//
	////////////////////////////////////////////////////////////////

	uint32 CRenderer_Metal::getSceneSampleCount() const noexcept
	{
		return m_sceneBuffers.sampleCount;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneTextureMSAA
	//
	////////////////////////////////////////////////////////////////

	const MetalInternalTexture2D& CRenderer_Metal::getSceneTextureMSAA() const noexcept
	{
		return m_sceneBuffers.msaa;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneTextureNonMSAA
	//
	////////////////////////////////////////////////////////////////

	const MetalInternalTexture2D& CRenderer_Metal::getSceneTextureNonMSAA() const noexcept
	{
		return m_sceneBuffers.nonMSAA;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getRenderPipelineState
	//
	////////////////////////////////////////////////////////////////

	MetalRenderPipelineState& CRenderer_Metal::getRenderPipelineState() noexcept
	{
		return m_renderPipelineState;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSamplerState
	//
	////////////////////////////////////////////////////////////////

	MetalSamplerState& CRenderer_Metal::getSamplerState() noexcept
	{
		return m_samplerState;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(private function)
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_Metal::resizeBackBuffer(const Size backBufferSize)
	{
		SIV3D_ASSERT((0 < backBufferSize.x) && (0 < backBufferSize.y));
	
		LOG_DEBUG(fmt::format("CRenderer_Metal::resizeBackBuffer({})", backBufferSize));

		m_metalLayer.drawableSize = CGSizeMake(backBufferSize.x, backBufferSize.y);

	}

	Size CRenderer_Metal::getBackBufferSize() const
	{
		const CGSize backBufferSizeCGSize = m_metalLayer.drawableSize;
		return{
			static_cast<int32>(backBufferSizeCGSize.width),
			static_cast<int32>(backBufferSizeCGSize.height) };
	}

	void CRenderer_Metal::updatePresentationDisplay()
	{
		@autoreleasepool
		{
			const bool visible = (m_metalWindow.occlusionState & NSWindowOcclusionStateVisible);
			NSScreen* screen = ((visible && !m_metalWindow.miniaturized) ? m_metalWindow.screen : nil);
			# if defined(SIV3D_METAL_PACING_BENCHMARK)
				if (PacingBenchmark::IsBaseline())
				{
					screen = nil;
				}
			# endif

			const uint32 displayID = [screen.deviceDescription[@"NSScreenNumber"] unsignedIntValue];
			double interval = 0.0;
			if (displayID && not m_fixedLimit)
			{
				const double minimum = screen.minimumRefreshInterval;
				if (minimum == screen.maximumRefreshInterval)
				{
					interval = minimum;
				}
			}
			if ((displayID == m_displayID) && (interval == m_fixedInterval))
			{
				return;
			}

			m_displayID = displayID;
			m_fixedInterval = interval;
			m_measureWork = (displayID && not m_fixedLimit);
			# if defined(SIV3D_METAL_PACING_BENCHMARK)
				m_measureWork = (m_measureWork && not PacingBenchmark::IsIntervalOnly());
			# endif
			m_presentations.reset(interval, m_fixedLimit);
		}
	}

	CRenderer_Metal::SceneBuffer CRenderer_Metal::createSceneBuffers(const Size size, const uint32 sampleCount) const
	{
		if (not m_device->supportsTextureSampleCount(sampleCount))
		{
			throw Error{ fmt::format("Scene MSAA sample count {} is not supported by the GPU", sampleCount) };
		}
		SceneBuffer buffers;
		buffers.sampleCount = sampleCount;
		if (sampleCount > 1)
		{
			buffers.msaa = MetalInternalTexture2D::CreateMSRenderTexture(m_device, size, sampleCount);
		}
		buffers.nonMSAA = ((m_sceneBuffers.nonMSAA.size() == size)
			? m_sceneBuffers.nonMSAA : MetalInternalTexture2D::CreateRenderTexture(m_device, size));
		return buffers;
	}

	void CRenderer_Metal::applySceneState(const SceneMisc::RenderState& state, const uint32 sampleCount)
	{
		const bool stateChanged = (state != m_sceneState);
		const bool samplesChanged = (sampleCount != m_sceneBuffers.sampleCount);
		if (not stateChanged && not samplesChanged)
		{
			return;
		}
		SceneMisc::ValidateSceneSize(state.sceneSize);
		const Size renderResolution = state.renderResolution();
		SceneMisc::ValidateSceneSize(renderResolution);
		const bool dimensionsChanged = ((renderResolution != getSceneBufferSize()) || (state.sceneSize != m_sceneState.sceneSize));
		const bool replaceBuffer = ((renderResolution != getSceneBufferSize()) || samplesChanged);
		SceneBuffer buffers;
		if (replaceBuffer)
		{
			buffers = createSceneBuffers(renderResolution, sampleCount);
		}
		if (dimensionsChanged || samplesChanged)
		{
			if (replaceBuffer)
			{
				m_sceneBuffers = std::move(buffers);
			}
			m_pRenderer2D->resetScenePass();
		}
		if (dimensionsChanged)
		{
			m_pRenderer2D->setSceneScale(Float2{ (float(renderResolution.x) / state.sceneSize.x), (float(renderResolution.y) / state.sceneSize.y) });
		}
		if (stateChanged)
		{
			m_sceneState = state;
			SIV3D_ENGINE(Cursor)->updateBaseWindowTransform();
		}
	}

}
 
