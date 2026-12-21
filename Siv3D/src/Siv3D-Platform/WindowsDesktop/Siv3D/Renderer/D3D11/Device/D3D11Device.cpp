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

# include "D3D11Device.hpp"
# include <Siv3D/DLL.hpp>
# include <Siv3D/EngineOption.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/EngineLog.hpp>
# include "D3D11Misc.hpp"
# include "../D3D11Diagnostics.hpp"

namespace s3d
{
	namespace
	{
		/// @brief d3d11.dll から D3D11CreateDevice() を取得します。
		/// @return D3D11CreateDevice() のアドレス
		[[nodiscard]]
		static PFN_D3D11_CREATE_DEVICE LoadD3D11CreateDevice()
		{
			const LibraryHandle d3d11 = DLL::LoadSystemLibrary(L"d3d11.dll");
			return DLL::GetFunction(d3d11, "D3D11CreateDevice");
		}

		/// @brief dxgi.dll から CreateDXGIFactory1() を取得します。
		/// @return CreateDXGIFactory1() のアドレス
		[[nodiscard]]
		static decltype(CreateDXGIFactory1)* LoadCreateDXGIFactory1()
		{
			const LibraryHandle dxgi = DLL::LoadSystemLibrary(L"dxgi.dll");
			return DLL::GetFunction(dxgi, "CreateDXGIFactory1");
		}

		/// @brief D3D11_CREATE_DEVICE_DEBUG が使えるかを調べます。
		/// @return D3D11_CREATE_DEVICE_DEBUG が使える場合 true, それ以外の場合 false
		[[nodiscard]]
		static bool HasDebugLayer()
		{
			return (DLL::LoadSystemLibraryNoThrow(L"D3D11_1SDKLayers.dll") != nullptr);
		}

		static void CreateDXGIFactories(decltype(CreateDXGIFactory1)* pCreateDXGIFactory1, ComPtr<IDXGIFactory2>& dxgiFactory2, ComPtr<IDXGIFactory6>& dxgiFactory6)
		{
			// DXGI 1.2
			if (FAILED(pCreateDXGIFactory1(IID_PPV_ARGS(&dxgiFactory2))))
			{
				throw InternalEngineError{ "CreateDXGIFactory1() failed" };
			}

			// DXGI 1.6
			if (SUCCEEDED(dxgiFactory2->QueryInterface(IID_PPV_ARGS(&dxgiFactory6))))
			{
				LOG_INFO("ℹ️ DXGI 1.6 is available");
			}
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void D3D11Device::init()
	{
		LOG_SCOPED_DEBUG("D3D11Device::init()");

		const auto pD3D11CreateDevice = LoadD3D11CreateDevice();
		const auto pCreateDXGIFactory1 = LoadCreateDXGIFactory1();
		bool hasDebugLayer = false;

		if constexpr (SIV3D_BUILD(DEBUG))
		{
			hasDebugLayer = HasDebugLayer();
			
			if (hasDebugLayer)
			{
				LOG_INFO("ℹ️ D3D11 debug layer is available");
			}
		}

		ComPtr<IDXGIFactory2> factory2;
		ComPtr<IDXGIFactory6> factory6;
		CreateDXGIFactories(pCreateDXGIFactory1, factory2, factory6);

		{
			const EngineOption::D3D11Driver targetDriverType = g_engineOptions.d3d11Driver;

			const DXGI_GPU_PREFERENCE preference = ((targetDriverType == EngineOption::D3D11Driver::Hardware_FavorIntegrated)
				? DXGI_GPU_PREFERENCE_MINIMUM_POWER : DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE);

			m_deviceInfo = D3D11Misc::CreateDevice(pD3D11CreateDevice,
				[&](Array<D3D11Adapter>& result)
				{
					D3D11Misc::EnumHardwareAdapters(result, factory6.Get(), factory2.Get(),
						preference);
				}, targetDriverType, hasDebugLayer);
		}

		// Optional capabilities must never cause a different adapter or driver to be selected.
		const HRESULT contextResult = m_deviceInfo.context.As(&m_context1);
		D3D11_FEATURE_DATA_D3D11_OPTIONS options{};
		const HRESULT optionsResult = m_deviceInfo.device->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &options, sizeof(options));
		m_features = D3D11DeviceFeatures::FromOptions((m_context1 != nullptr), optionsResult, options);
		LOG_INFO(fmt::format("ℹ️ D3D11.1: Context1={}, D3D11_OPTIONS={}, CopyWithOverlap={}, ConstantBufferOffsetting={}",
			D3D11Diagnostics::FormatHRESULT(contextResult), D3D11Diagnostics::FormatHRESULT(optionsResult),
			m_features.copyWithOverlap, m_features.constantBufferOffsetting));

		// Default-adapter and software devices can belong to a different factory.
		ComPtr<IDXGIAdapter> adapter;
		if (const HRESULT hr = m_deviceInfo.dxgiDevice->GetAdapter(&adapter); FAILED(hr))
		{
			throw InternalEngineError{ fmt::format("IDXGIDevice::GetAdapter() failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
		}
		if (const HRESULT hr = adapter->GetParent(IID_PPV_ARGS(&m_DXGIFactory2)); FAILED(hr))
		{
			throw InternalEngineError{ fmt::format("IDXGIAdapter::GetParent(IDXGIFactory2) failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
		}
	}
}
