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

# include "D3D11SwapChain.hpp"
# include "D3D11DisplayFrequency.hpp"
# include "../D3D11Diagnostics.hpp"
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Time.hpp>
# include <algorithm>
# include <bit>
# include <limits>

namespace s3d
{
	namespace
	{
		constexpr uint32 MaximumFrameLatency = 2;

		[[nodiscard]]
		static bool WaitForFrameSlot(const HANDLE handle)
		{
			// An APC completing the alertable wait does not acquire a frame.
			const DWORD result = ::WaitForSingleObjectEx(handle, 1000, TRUE);
			return ((result == WAIT_OBJECT_0)
				|| ((result == WAIT_IO_COMPLETION) && (::WaitForSingleObject(handle, 1000) == WAIT_OBJECT_0)));
		}

		[[nodiscard]]
		static bool CheckTearingSupport(IDXGIFactory2* factory)
		{
			ComPtr<IDXGIFactory5> factory5;
			if (FAILED(factory->QueryInterface(IID_PPV_ARGS(&factory5))))
			{
				return false;
			}

			BOOL allowTearing = FALSE;
			const HRESULT hr = factory5->CheckFeatureSupport(
				DXGI_FEATURE_PRESENT_ALLOW_TEARING, &allowTearing, sizeof(allowTearing));
			return (SUCCEEDED(hr) && (allowTearing == TRUE));
		}
	}

	void D3D11FramePacing::observe(const double interval, const double elapsed, const double workTime) noexcept
	{
		if (0.1 < elapsed)
		{
			// 休止やモーダル表示を負荷に含めない。
			*this = {};
			return;
		}

		const bool missed = ((1.5 * interval) < elapsed);
		if (not m_relaxed)
		{
			m_sinceRecovery += elapsed;
			if (m_sinceRecovery < 0.0)
			{
				return;
			}

			// 同じフレームの遅れと処理負荷を二重に数えない。
			m_missHistory = ((m_missHistory << 1) | static_cast<uint32>(missed));
			m_busyHistory = ((m_busyHistory << 1) | static_cast<uint32>((0.70 * interval) < workTime));
			if ((2 <= std::popcount(m_missHistory)) || (4 <= std::popcount(m_busyHistory)))
			{
				relax();
			}
			return;
		}

		// 過去 32 フレームで繰り返す負荷がある間は復帰を進めない。
		constexpr int32 HistoryLength = std::numeric_limits<uint32>::digits;
		const bool light = ((not missed) && (workTime < (0.55 * interval)));
		m_lightTime = (light ? (m_lightTime + elapsed) : std::max(0.0, (m_lightTime - HistoryLength * interval)));
		if (m_recoveryTime <= m_lightTime)
		{
			m_busyHistory = m_missHistory = 0;
			m_sinceRecovery = 0.0;
			m_relaxed = false;
		}
	}

	void D3D11FramePacing::relax() noexcept
	{
		// 復帰してすぐに再び遅れる場合は、次の試行までの時間を延ばす。
		m_recoveryTime = ((m_sinceRecovery < 5.0) ? std::clamp((m_recoveryTime * 2), 1.5, 12.0) : 1.5);
		m_lightTime = 0.0;
		m_relaxed = true;
	}

	D3D11SwapChain::~D3D11SwapChain()
	{
		if (m_waitableObject)
		{
			::CloseHandle(m_waitableObject);
			m_waitableObject = nullptr;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void D3D11SwapChain::init(const HWND hWnd, IDXGIFactory2* factory, ID3D11Device* device, const Size& frameBufferSize,
		const EngineOption::FramePacing framePacing)
	{
		LOG_SCOPED_DEBUG("D3D11SwapChain::init()");

		const bool allowTearing = CheckTearingSupport(factory);

		// Windows 10 and later support flip discard and frame-latency waitable objects.
		const DXGI_SWAP_CHAIN_DESC1 desc =
		{
			.Width				= static_cast<uint32>(frameBufferSize.x),
			.Height				= static_cast<uint32>(frameBufferSize.y),
			.Format				= DXGI_FORMAT_R8G8B8A8_UNORM,
			.Stereo				= false,
			.SampleDesc			= { .Count = 1, .Quality = 0 },
			.BufferUsage		= DXGI_USAGE_RENDER_TARGET_OUTPUT,
			.BufferCount		= 3,
			.Scaling			= DXGI_SCALING_STRETCH,
			.SwapEffect			= DXGI_SWAP_EFFECT_FLIP_DISCARD,
			.AlphaMode			= DXGI_ALPHA_MODE_IGNORE,
			.Flags				= static_cast<uint32>(
									 (allowTearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0) |
									 DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT)
		};

		// Swap chain を作成する
		{
			LOG_DEBUG("IDXGIFactory2::CreateSwapChainForHwnd()");

			if (const HRESULT hr = factory->CreateSwapChainForHwnd(
				device,
				hWnd,
				&desc,
				nullptr,
				nullptr,
				&m_swapChain1); FAILED(hr))
			{
				throw InternalEngineError{ fmt::format(
					"IDXGIFactory2::CreateSwapChainForHwnd() failed: size={}x{}, format={}, buffers={}, swapEffect={}, flags=0x{:08X}, HRESULT={}",
					desc.Width, desc.Height, static_cast<uint32>(desc.Format), desc.BufferCount,
					static_cast<uint32>(desc.SwapEffect), desc.Flags, D3D11Diagnostics::FormatHRESULT(hr)) };
			}
		}

		// Present must use the flags enabled for this swap chain, not just the factory's capabilities.
		m_nonVSyncPresentFlags = ((desc.Flags & DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING) ? DXGI_PRESENT_ALLOW_TEARING : 0);

		ComPtr<IDXGISwapChain2> swapChain2;
		if (const HRESULT hr = m_swapChain1.As(&swapChain2); FAILED(hr))
		{
			throw InternalEngineError{ fmt::format("IDXGISwapChain1::QueryInterface(IDXGISwapChain2) failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
		}

		// Lowering this value at runtime may leave the extra frame queued, even on S_OK.
		LOG_TRACE(fmt::format("IDXGISwapChain2::SetMaximumFrameLatency({})", MaximumFrameLatency));
		if (const HRESULT hr = swapChain2->SetMaximumFrameLatency(MaximumFrameLatency); FAILED(hr))
		{
			throw InternalEngineError{ fmt::format("IDXGISwapChain2::SetMaximumFrameLatency() failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
		}

		{
			LOG_TRACE("IDXGIFactory::MakeWindowAssociation()");

			constexpr uint32 Flags = (DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER);

			if (const HRESULT hr = factory->MakeWindowAssociation(hWnd, Flags); FAILED(hr))
			{
				throw InternalEngineError{ fmt::format("IDXGIFactory::MakeWindowAssociation() failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
			}
		}

		LOG_TRACE("IDXGISwapChain2::GetFrameLatencyWaitableObject()");
		m_waitableObject = swapChain2->GetFrameLatencyWaitableObject();
		if (not m_waitableObject)
		{
			throw InternalEngineError{ "IDXGISwapChain2::GetFrameLatencyWaitableObject() failed" };
		}

		// Flip-model chains do not report DXGI_STATUS_OCCLUDED. Keep the startup
		// diagnostic and defensive sleep without querying the display on each move.
		D3D11DisplayFrequency frequency;
		frequency.update(hWnd);
		m_occludedSleepMillisec = frequency.getOccludedSleepMillisec();
		m_interval = (1.0 / frequency.getHz());

		// Acquire the first frame before the initial clear. Only reserve a second slot
		// if DXGI makes it immediately available. Otherwise keep ordinary Smooth waits.
		const bool acquired = WaitForFrameSlot(m_waitableObject);
		m_reserved = (acquired && (framePacing == EngineOption::FramePacing::LowLatency)
			&& (::WaitForSingleObject(m_waitableObject, 0) == WAIT_OBJECT_0));
		m_adaptive = m_reserved;
	}

	////////////////////////////////////////////////////////////////
	//
	//	present
	//
	////////////////////////////////////////////////////////////////

	bool D3D11SwapChain::present()
	{
		const uint32 syncInterval = (m_vSyncEnabled ? 1u : 0u);
		const uint32 flags = (m_vSyncEnabled ? 0u : m_nonVSyncPresentFlags);
		const HRESULT hr = m_swapChain1->Present(syncInterval, flags);

		if (hr == DXGI_STATUS_OCCLUDED)
		{
			resetTiming();
			::Sleep(m_occludedSleepMillisec);
			return true;
		}

		if (FAILED(hr))
		{
			LOG_FAIL(D3D11Diagnostics::GetPresentFailureMessage(m_swapChain1.Get(), hr, syncInterval, flags));
			return false;
		}

		return true;
	}

	////////////////////////////////////////////////////////////////
	//
	//	waitForFrame
	//
	////////////////////////////////////////////////////////////////

	void D3D11SwapChain::waitForFrame(const bool active)
	{
		if (not m_waitableObject)
		{
			return;
		}

		if (not (m_adaptive && m_vSyncEnabled && active))
		{
			if (not WaitForFrameSlot(m_waitableObject))
			{
				m_reserved = m_adaptive = false;
			}
			if (m_frameStart)
			{
				resetTiming();
			}
			return;
		}

		if (m_reserved && m_pacing.isRelaxed())
		{
			// Use the slot we already waited for. Do not signal the DXGI handle ourselves.
			m_reserved = false;
			m_frameStart = Time::GetMicrosec();
			return;
		}

		const int64 beforeWait = Time::GetMicrosec();
		if (not WaitForFrameSlot(m_waitableObject))
		{
			m_reserved = m_adaptive = false;
			return;
		}

		if ((not m_reserved) && (not m_pacing.isRelaxed()))
		{
			// Bound the extra wait on recovery. A missed reservation must never
			// be used to skip a later wait.
			const DWORD result = ::WaitForSingleObject(m_waitableObject, 50);
			m_reserved = (result == WAIT_OBJECT_0);
			if (result == WAIT_TIMEOUT)
			{
				m_pacing.relax(); // Retry only after another period of sustained light work.
			}
			else if (not m_reserved)
			{
				m_adaptive = false;
			}
			m_frameStart = Time::GetMicrosec();
			return;
		}

		const int64 now = Time::GetMicrosec();
		if (++m_sampleCount == 32)
		{
			m_sampleCount = 0;
			updateInterval();
		}
		if (m_frameStart)
		{
			m_pacing.observe(m_interval, ((now - m_frameStart) * 1e-6), ((beforeWait - m_frameStart) * 1e-6));
		}
		m_frameStart = now;
	}

	void D3D11SwapChain::updateInterval()
	{
		// The window can move between screens, and the compositor's cadence can
		// differ from the monitor's. Measure refreshes, not the application's FPS.
		DXGI_FRAME_STATISTICS stats{};
		if (FAILED(m_swapChain1->GetFrameStatistics(&stats)))
		{
			m_syncTime = 0;
			return;
		}

		const uint32 refreshes = (stats.SyncRefreshCount - m_syncRefresh);
		if (m_syncTime && (m_syncTime < stats.SyncQPCTime.QuadPart) && refreshes)
		{
			LARGE_INTEGER frequency;
			::QueryPerformanceFrequency(&frequency);
			const double interval = (static_cast<double>(stats.SyncQPCTime.QuadPart - m_syncTime) / frequency.QuadPart / refreshes);
			if (((1.0 / 1000) <= interval) && (interval <= (1.0 / 10))
				&& ((interval < (0.95 * m_interval)) || ((1.05 * m_interval) < interval)))
			{
				m_interval = interval;
				resetTiming();
			}
		}
		m_syncRefresh = stats.SyncRefreshCount;
		m_syncTime = stats.SyncQPCTime.QuadPart;
	}

	void D3D11SwapChain::resetTiming() noexcept
	{
		m_frameStart = 0;
		m_syncTime = 0;
		m_sampleCount = 0;
		m_pacing = {};
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVSyncEnabled
	//
	////////////////////////////////////////////////////////////////

	void D3D11SwapChain::setVSyncEnabled(const bool enabled) noexcept
	{
		if (m_vSyncEnabled != enabled)
		{
			m_vSyncEnabled = enabled;
			resetTiming();
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isVSyncEnabled
	//
	////////////////////////////////////////////////////////////////

	bool D3D11SwapChain::isVSyncEnabled() const noexcept
	{
		return m_vSyncEnabled;
	}

}
