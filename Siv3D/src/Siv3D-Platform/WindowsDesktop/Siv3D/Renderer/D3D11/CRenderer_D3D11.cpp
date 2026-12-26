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

# include "CRenderer_D3D11.hpp"
# include <Siv3D/EngineOption/EngineOptions.hpp>
# include <Siv3D/WindowState.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Texture/D3D11/CTexture_D3D11.hpp>
# include <Siv3D/Renderer2D/D3D11/CRenderer2D_D3D11.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	void CRenderer_D3D11::configureScene(const SceneConfig& config)
	{
		m_backBuffer.configureScene(config);
	}

	SceneConfig CRenderer_D3D11::getSceneConfig() const noexcept
	{
		return m_backBuffer.getSceneConfig();
	}

	void CRenderer_D3D11::setSceneSampleCount(const uint32 sampleCount)
	{
		m_backBuffer.setSceneSampleCount(sampleCount);
	}

	uint32 CRenderer_D3D11::getSceneSampleCount() const noexcept
	{
		return m_backBuffer.getSceneSampleCount();
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CRenderer_D3D11::~CRenderer_D3D11()
	{
		LOG_SCOPED_DEBUG("CRenderer_D3D11::~CRenderer_D3D11()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	getName
	//
	////////////////////////////////////////////////////////////////

	StringView CRenderer_D3D11::getName() const
	{
		static constexpr StringView name{ U"D3D11" };
		return name;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getGPUMemoryInfo
	//
	////////////////////////////////////////////////////////////////

	Optional<GPUMemoryInfo> CRenderer_D3D11::getGPUMemoryInfo() const noexcept
	{
		return m_device.getGPUMemoryInfo();
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_D3D11::init()
	{
		LOG_SCOPED_DEBUG("CRenderer_D3D11::init()");

		m_pTexture		= static_cast<CTexture_D3D11*>(SIV3D_ENGINE(Texture));
		m_pRenderer2D	= static_cast<CRenderer2D_D3D11*>(SIV3D_ENGINE(Renderer2D));

		const EngineOptions options = Internal::GetEngineOptions();
		m_device.init(options.d3d11Driver);

		const HWND hWnd = static_cast<HWND>(SIV3D_ENGINE(Window)->getHandle());
		const Size windowFrameBufferSize = SIV3D_ENGINE(Window)->getState().frameBufferSize;

		m_swapChain.init(hWnd, m_device.getDXGIFactory2(), m_device.getDevice(), windowFrameBufferSize, options.framePacing);
		m_backBuffer.init(m_device, m_swapChain.getSwapChain1(), this);
		m_blendState.init(m_device);
		m_rasterizerState.init(m_device);
		m_samplerState.init(m_device);
		m_depthStencilState.init(m_device);
		m_screenCapture.init(m_device);

		m_pTexture->init();

		m_device.getContext()->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
	}

	////////////////////////////////////////////////////////////////
	//
	//	waitForFrame
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_D3D11::waitForFrame()
	{
		const auto& state = SIV3D_ENGINE(Window)->getState();
		m_swapChain.waitForFrame(not (state.minimized || state.sizeMove));
	}

	////////////////////////////////////////////////////////////////
	//
	//	beginFrame
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_D3D11::beginFrame()
	{
		m_backBuffer.getSceneStyle().beginFrame();
		m_backBuffer.clear(D3D11ClearTarget::Scene | D3D11ClearTarget::BackBuffer);

		if (const Size windowFrameBufferSize = SIV3D_ENGINE(Window)->getState().frameBufferSize;
			(0 < windowFrameBufferSize.x) && (0 < windowFrameBufferSize.y)
			&& (windowFrameBufferSize != m_backBuffer.getBackBufferSize()))
		{
			m_backBuffer.resizeBackBuffer(windowFrameBufferSize);
		}
		m_backBuffer.updateSceneBufferSize();
	}

	////////////////////////////////////////////////////////////////
	//
	//	flush
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_D3D11::flush()
	{
		//pRenderer3D->flush();

		m_pRenderer2D->flush();

		m_backBuffer.renderSceneToBackBuffer();
	}

	////////////////////////////////////////////////////////////////
	//
	//	present
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_D3D11::present()
	{
		return m_swapChain.present();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneStyle
	//
	////////////////////////////////////////////////////////////////

	SceneStyle& CRenderer_D3D11::getSceneStyle() noexcept
	{
		return m_backBuffer.getSceneStyle();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSceneBufferSize
	//
	////////////////////////////////////////////////////////////////

	const Size& CRenderer_D3D11::getSceneSize() const noexcept
	{
		return m_backBuffer.getSceneSize();
	}

	const Size& CRenderer_D3D11::getSceneBufferSize() const noexcept
	{
		return m_backBuffer.getSceneBufferSize();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLetterboxComposition
	//
	////////////////////////////////////////////////////////////////

	std::pair<double, RectF> CRenderer_D3D11::getLetterboxComposition() const noexcept
	{
		return m_backBuffer.getLetterboxComposition();
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateSceneSize
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_D3D11::updateSceneSize()
	{
		m_backBuffer.updateSceneBufferSize();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVSyncEnabled
	//
	////////////////////////////////////////////////////////////////

	void CRenderer_D3D11::setVSyncEnabled(const bool enabled)
	{
		m_swapChain.setVSyncEnabled(enabled);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isVSyncEnabled
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_D3D11::isVSyncEnabled() const
	{
		return m_swapChain.isVSyncEnabled();
	}

	////////////////////////////////////////////////////////////////
	//
	//	captureScreenshot
	//
	////////////////////////////////////////////////////////////////

	bool CRenderer_D3D11::captureScreenshot()
	{
		auto [texture, size] = m_backBuffer.getCaptureTexture();
		return m_screenCapture.capture(texture, size);
	}

	bool CRenderer_D3D11::captureScreenshot(Image& destination)
	{
		auto [texture, size] = m_backBuffer.getCaptureTexture();
		return m_screenCapture.capture(texture, size, destination);
	}

	////////////////////////////////////////////////////////////////
	//
	//	getScreenCapture
	//
	////////////////////////////////////////////////////////////////

	const Image& CRenderer_D3D11::getScreenCapture() const
	{
		return m_screenCapture.getImage();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getDevice
	//
	////////////////////////////////////////////////////////////////

	const D3D11Device& CRenderer_D3D11::getDevice() const noexcept
	{
		return m_device;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBackBuffer
	//
	////////////////////////////////////////////////////////////////

	D3D11BackBuffer& CRenderer_D3D11::getBackBuffer() noexcept
	{
		return m_backBuffer;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBlendState
	//
	////////////////////////////////////////////////////////////////

	D3D11BlendState& CRenderer_D3D11::getBlendState() noexcept
	{
		return m_blendState;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getRasterizerState
	//
	////////////////////////////////////////////////////////////////

	D3D11RasterizerState& CRenderer_D3D11::getRasterizerState() noexcept
	{
		return m_rasterizerState;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getSamplerState
	//
	////////////////////////////////////////////////////////////////

	D3D11SamplerState& CRenderer_D3D11::getSamplerState() noexcept
	{
		return m_samplerState;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getDepthStencilState
	//
	////////////////////////////////////////////////////////////////

	D3D11DepthStencilState& CRenderer_D3D11::getDepthStencilState() noexcept
	{
		return m_depthStencilState;
	}
}
