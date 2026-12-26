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
# include <Siv3D/Common.hpp>
# include <Siv3D/EngineOption.hpp>
# include <Siv3D/PointsAndVectors.hpp>
# include "../D3D11.hpp"

namespace s3d
{
	// 単位は秒。更新間隔には DXGI の待機を含め、処理時間には含めない。
	class D3D11FramePacing
	{
	public:

		void observe(double interval, double elapsed, double workTime) noexcept;

		void relax() noexcept;

		[[nodiscard]]
		bool isRelaxed() const noexcept
		{
			return m_relaxed;
		}

	private:

		double m_sinceRecovery = -0.25; // 起動直後は負荷を判定しない
		double m_recoveryTime = 0.0;
		double m_lightTime = 0.0;
		uint32 m_missHistory = 0;
		uint32 m_busyHistory = 0;
		bool m_relaxed = false;
	};

	class D3D11SwapChain
	{
	public:

		~D3D11SwapChain();

		void init(HWND hWnd, IDXGIFactory2* factory, ID3D11Device* device, const Size& frameBufferSize,
			EngineOption::FramePacing framePacing);

		[[nodiscard]]
		bool present();

		void waitForFrame(bool active = true);

		[[nodiscard]]
		IDXGISwapChain1* getSwapChain1() const noexcept
		{
			return m_swapChain1.Get();
		}

		void setVSyncEnabled(const bool enabled) noexcept;

		[[nodiscard]]
		bool isVSyncEnabled() const noexcept;

	private:

		uint32 m_nonVSyncPresentFlags = 0;

		ComPtr<IDXGISwapChain1> m_swapChain1;

		HANDLE m_waitableObject = nullptr;

		uint32 m_occludedSleepMillisec = 0;

		bool m_vSyncEnabled = true;

		bool m_adaptive = false;

		// 直前に取得した待機枠は、判定履歴をリセットしても失ってはいけない。
		bool m_reserved = false;

		D3D11FramePacing m_pacing;

		int64 m_frameStart = 0;
		double m_interval = 0.0;
		int64 m_syncTime = 0;
		uint32 m_syncRefresh = 0;
		uint32 m_sampleCount = 0;

		void updateInterval();

		void resetTiming() noexcept;

	};
}
