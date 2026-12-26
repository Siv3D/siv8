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
# include <Siv3D/GPUMemoryInfo.hpp>
# include <Siv3D/Optional.hpp>
# include "D3D11DeviceInfo.hpp"

namespace s3d
{
	class D3D11Device
	{
	public:

		void init(EngineOption::D3D11Driver targetDriverType);

		[[nodiscard]]
		Optional<GPUMemoryInfo> getGPUMemoryInfo() const noexcept;

		[[nodiscard]]
		IDXGIFactory2* getDXGIFactory2() const noexcept
		{
			return m_DXGIFactory2.Get();
		}

		[[nodiscard]]
		ID3D11Device* getDevice() const noexcept
		{
			return m_deviceInfo.device.Get();
		}

		[[nodiscard]]
		IDXGIDevice1* getDXGIDevice1() const noexcept
		{
			return m_deviceInfo.dxgiDevice.Get();
		}

		[[nodiscard]]
		ID3D11DeviceContext1* getContext() const noexcept
		{
			return m_deviceInfo.context.Get();
		}

	private:

		ComPtr<IDXGIFactory2> m_DXGIFactory2;

		ComPtr<IDXGIAdapter3> m_DXGIAdapter3;

		D3D11DeviceInfo m_deviceInfo;
	};
}
