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
# include "D3D11DeviceInfo.hpp"

namespace s3d
{
	// Usable D3D11.1 operations on the immediate context, independent of the negotiated feature level.
	struct D3D11DeviceFeatures
	{
		bool copyWithOverlap = false;

		bool constantBufferOffsetting = false;

		[[nodiscard]]
		static constexpr D3D11DeviceFeatures FromOptions(const bool hasContext1, const HRESULT optionsResult,
			const D3D11_FEATURE_DATA_D3D11_OPTIONS& options) noexcept
		{
			if ((not hasContext1) || FAILED(optionsResult))
			{
				return {};
			}

			return{
				.copyWithOverlap = (options.CopyWithOverlap != FALSE),
				.constantBufferOffsetting = (options.ConstantBufferOffsetting != FALSE),
			};
		}
	};

	class D3D11Device
	{
	public:

		void init();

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
		ID3D11DeviceContext* getContext() const noexcept
		{
			return m_deviceInfo.context.Get();
		}

		[[nodiscard]]
		ID3D11DeviceContext1* getContext1() const noexcept
		{
			return m_context1.Get();
		}

		[[nodiscard]]
		D3D11DeviceFeatures getFeatures() const noexcept
		{
			return m_features;
		}

	private:

		ComPtr<IDXGIFactory2> m_DXGIFactory2;

		D3D11DeviceInfo m_deviceInfo;

		ComPtr<ID3D11DeviceContext1> m_context1;

		D3D11DeviceFeatures m_features;
	};
}
