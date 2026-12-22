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

# include <Siv3D/Optional.hpp>
# include "D3D11Misc.hpp"
# include "../D3D11Diagnostics.hpp"
# include <Siv3D/FormatUtility.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <span>

namespace s3d
{
	namespace
	{
		inline constexpr D3D_FEATURE_LEVEL FeatureLevels[] =
		{
			D3D_FEATURE_LEVEL_12_1,
			D3D_FEATURE_LEVEL_12_0,
			D3D_FEATURE_LEVEL_11_1,
			D3D_FEATURE_LEVEL_11_0,
		};

		inline constexpr auto ReferenceFeatureLevels = std::span{ FeatureLevels }.subspan<2>();

		[[nodiscard]]
		static std::string ToString(const DXGI_ADAPTER_DESC1& desc)
		{
			return fmt::format("{} (Dedicated GPU memory: {}, System: {}, Shared: {})",
				Unicode::FromWstring(desc.Description),
				FormatDataSize(desc.DedicatedVideoMemory),
				FormatDataSize(desc.DedicatedSystemMemory),
				FormatDataSize(desc.SharedSystemMemory));
		}

		[[nodiscard]]
		static constexpr std::string_view ToString(const D3D_FEATURE_LEVEL featureLevel) noexcept
		{
			switch (featureLevel)
			{
			case D3D_FEATURE_LEVEL_11_0:
				return "11_0";
			case D3D_FEATURE_LEVEL_11_1:
				return "11_1";
			case D3D_FEATURE_LEVEL_12_0:
				return "12_0";
			case D3D_FEATURE_LEVEL_12_1:
				return "12_1";
			default:
				return "Unknown";
			}
		}

		[[nodiscard]]
		static constexpr std::string_view ToString(const D3D_DRIVER_TYPE driverType) noexcept
		{
			switch (driverType)
			{
			case D3D_DRIVER_TYPE_UNKNOWN:
				return "UNKNOWN";
			case D3D_DRIVER_TYPE_HARDWARE:
				return "HARDWARE";
			case D3D_DRIVER_TYPE_REFERENCE:
				return "REFERENCE";
			case D3D_DRIVER_TYPE_NULL:
				return "NULL";
			case D3D_DRIVER_TYPE_SOFTWARE:
				return "SOFTWARE";
			case D3D_DRIVER_TYPE_WARP:
				return "WARP";
			default:
				return "Unknown";
			}
		}

		[[nodiscard]]
		static std::string ToString(const std::span<const D3D_FEATURE_LEVEL> featureLevels)
		{
			std::string result = "[";
			for (size_t i = 0; i < featureLevels.size(); ++i)
			{
				if (i)
				{
					result += ", ";
				}
				result += ToString(featureLevels[i]);
			}
			result += ']';
			return result;
		}

		[[nodiscard]]
		static Optional<D3D11DeviceInfo> TryCreateDevice(const D3D11Misc::DeviceFunctions& functions,
			const D3D11Adapter* adapter, const D3D_DRIVER_TYPE driverType,
			const std::span<const D3D_FEATURE_LEVEL> featureLevels, const uint32 createDeviceFlag,
			FunctionRef<void(LogLevel, std::string_view)> writeLog)
		{
			const auto adapterName = [&]() -> std::string
			{
				return (adapter
					? fmt::format("[{}] \"{}\"", adapter->adapterIndex, Unicode::FromWstring(adapter->desc.Description))
					: ((driverType == D3D_DRIVER_TYPE_HARDWARE) ? "default (nullptr)" : "none (nullptr)"));
			};

			D3D11DeviceInfo deviceInfo;
			ComPtr<ID3D11DeviceContext> context;
			LOG_TRACE("D3D11CreateDevice()");
			if (const HRESULT hr = functions.createDevice((adapter ? adapter->pAdapter.Get() : nullptr), driverType,
				nullptr, createDeviceFlag, featureLevels.data(), static_cast<UINT>(featureLevels.size()), D3D11_SDK_VERSION,
				&deviceInfo.device, &deviceInfo.featureLevel, &context); FAILED(hr))
			{
				writeLog(LogLevel::Info, fmt::format(
					"D3D11CreateDevice failed: adapter={}, driver={}, flags=0x{:08X} (debug={}), featureLevels={}, HRESULT={}",
					adapterName(), ToString(driverType), createDeviceFlag, !!(createDeviceFlag & D3D11_CREATE_DEVICE_DEBUG),
					ToString(featureLevels), D3D11Diagnostics::FormatHRESULT(hr)));
				return none;
			}

			const auto reject = [&](const std::string_view reason)
			{
				writeLog(LogLevel::Info, fmt::format(
					"D3D11 device rejected: adapter={}, driver={}, flags=0x{:08X}, featureLevel={}, {}",
					adapterName(), ToString(driverType), createDeviceFlag, ToString(deviceInfo.featureLevel), reason));
				return none;
			};

			if (const HRESULT hr = functions.queryContext1(context.Get(), &deviceInfo.context); FAILED(hr))
			{
				return reject(fmt::format("QueryInterface(ID3D11DeviceContext1) failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)));
			}

			D3D11_FEATURE_DATA_D3D11_OPTIONS options{};
			if (const HRESULT hr = functions.queryOptions(deviceInfo.device.Get(), options); FAILED(hr))
			{
				return reject(fmt::format("CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS) failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)));
			}

			// The runtime sets CopyWithOverlap and ConstantBufferOffsetting together.
			if (not options.ConstantBufferOffsetting)
			{
				return reject("ConstantBufferOffsetting is unavailable");
			}

			if (const HRESULT hr = deviceInfo.device.As(&deviceInfo.dxgiDevice); FAILED(hr))
			{
				return reject(fmt::format("QueryInterface(IDXGIDevice1) failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)));
			}

			deviceInfo.deviceType = (adapter ? D3D_DRIVER_TYPE_HARDWARE : driverType);
			return deviceInfo;
		}

		[[nodiscard]]
		static D3D11DeviceInfo FinishHardwareDevice(D3D11DeviceInfo deviceInfo, const Array<D3D11Adapter>& hardwareAdapters,
			const uint32 createDeviceFlag, const bool usedDefaultAdapter,
			FunctionRef<void(LogLevel, std::string_view)> writeLog)
		{
			// Query the created device: the default adapter need not be one of the enumerated candidates.
			ComPtr<IDXGIAdapter> adapter;
			if (const HRESULT hr = deviceInfo.dxgiDevice->GetAdapter(&adapter); FAILED(hr))
			{
				throw InternalEngineError{ fmt::format("IDXGIDevice::GetAdapter() failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
			}

			DXGI_ADAPTER_DESC desc{};
			if (const HRESULT hr = adapter->GetDesc(&desc); FAILED(hr))
			{
				throw InternalEngineError{ fmt::format("IDXGIAdapter::GetDesc() failed: HRESULT={}", D3D11Diagnostics::FormatHRESULT(hr)) };
			}

			for (const auto& candidate : hardwareAdapters)
			{
				if ((candidate.desc.AdapterLuid.LowPart == desc.AdapterLuid.LowPart)
					&& (candidate.desc.AdapterLuid.HighPart == desc.AdapterLuid.HighPart))
				{
					deviceInfo.adapterIndex = candidate.adapterIndex;
					break;
				}
			}

			writeLog(LogLevel::Info, fmt::format("✅ D3D11 device{} created. Driver type: Hardware ({}) (feature level: {}){}",
				((createDeviceFlag & D3D11_CREATE_DEVICE_DEBUG) ? " with debug layer" : ""),
				Unicode::FromWstring(desc.Description), ToString(deviceInfo.featureLevel),
				(usedDefaultAdapter ? " (default adapter fallback)" : "")));

			return deviceInfo;
		}
	}

	namespace D3D11Misc
	{
		////////////////////////////////////////////////////////////////
		//
		//	EnumHardwareAdapters
		//
		////////////////////////////////////////////////////////////////

		void EnumHardwareAdapters(Array<D3D11Adapter>& result, IDXGIFactory6* pDXGIFactory6, IDXGIFactory2* pDXGIFactory2,
			const DXGI_GPU_PREFERENCE GPU_Preference)
		{
			LOG_SCOPED_DEBUG("EnumHardwareAdapters()");
			result.clear();

			for (uint32 adapterIndex = 0; ; ++adapterIndex)
			{
				ComPtr<IDXGIAdapter1> pAdapter;
				HRESULT hr;

				if (pDXGIFactory6)
				{
					LOG_TRACE("IDXGIFactory6::EnumAdapterByGpuPreference()");
					hr = pDXGIFactory6->EnumAdapterByGpuPreference(adapterIndex, GPU_Preference, IID_PPV_ARGS(&pAdapter));
				}
				else
				{
					LOG_TRACE("IDXGIFactory2::EnumAdapters1()");
					hr = pDXGIFactory2->EnumAdapters1(adapterIndex, &pAdapter);
				}

				if (hr == DXGI_ERROR_NOT_FOUND)
				{
					LOG_TRACE("-> DXGI_ERROR_NOT_FOUND");
					break;
				}

				if (FAILED(hr))
				{
					LOG_WARN(fmt::format("{} failed: adapterIndex={}, HRESULT={}",
						(pDXGIFactory6 ? "IDXGIFactory6::EnumAdapterByGpuPreference()" : "IDXGIFactory2::EnumAdapters1()"),
						adapterIndex, D3D11Diagnostics::FormatHRESULT(hr)));
					break;
				}

				DXGI_ADAPTER_DESC1 adapterDesc{};
				if (const HRESULT descResult = pAdapter->GetDesc1(&adapterDesc); FAILED(descResult))
				{
					LOG_WARN(fmt::format("IDXGIAdapter1::GetDesc1() failed: adapterIndex={}, HRESULT={}",
						adapterIndex, D3D11Diagnostics::FormatHRESULT(descResult)));
					continue;
				}

				// Microsoft Basic Render Driver is handled by the WARP fallback.
				if (adapterDesc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)
				{
					LOG_INFO(fmt::format("ℹ️ IDXGIAdapter [{}]: {} (skipped)", adapterIndex, ToString(adapterDesc)));
					continue;
				}

				LOG_INFO(fmt::format("ℹ️ IDXGIAdapter [{}]: {}", adapterIndex, ToString(adapterDesc)));
				result.push_back(D3D11Adapter
				{
					.pAdapter = std::move(pAdapter),
					.adapterIndex = adapterIndex,
					.desc = adapterDesc,
				});
			}

			LOG_INFO(fmt::format("ℹ️ {} hardware adapter candidate{}", result.size(), ((result.size() == 1) ? "" : "s")));
		}

		////////////////////////////////////////////////////////////////
		//
		//	CreateDevice
		//
		////////////////////////////////////////////////////////////////

		D3D11DeviceInfo CreateDevice(PFN_D3D11_CREATE_DEVICE pD3D11CreateDevice,
			FunctionRef<void(Array<D3D11Adapter>&)> enumHardwareAdapters,
			const EngineOption::D3D11Driver targetDriverType, const bool useDebugLayer)
		{
			const DeviceFunctions functions{
				.createDevice = pD3D11CreateDevice,
				.queryContext1 = [](ID3D11DeviceContext* context, ID3D11DeviceContext1** result)
				{
					return context->QueryInterface(IID_PPV_ARGS(result));
				},
				.queryOptions = [](ID3D11Device* device, D3D11_FEATURE_DATA_D3D11_OPTIONS& options)
				{
					return device->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &options, sizeof(options));
				},
			};
			return CreateDevice(functions, enumHardwareAdapters, targetDriverType, useDebugLayer,
				[](const LogLevel level, const std::string_view message)
				{
					Internal::OutputEngineLog(level, message);
				});
		}

		D3D11DeviceInfo CreateDevice(const DeviceFunctions& functions,
			FunctionRef<void(Array<D3D11Adapter>&)> enumHardwareAdapters,
			EngineOption::D3D11Driver targetDriverType, const bool useDebugLayer,
			FunctionRef<void(LogLevel, std::string_view)> writeLog)
		{
			LOG_SCOPED_DEBUG("CreateDevice()");
			constexpr uint32 BaseCreateDeviceFlag = 0;

			if ((targetDriverType == EngineOption::D3D11Driver::Hardware)
				|| (targetDriverType == EngineOption::D3D11Driver::Hardware_FavorIntegrated))
			{
				constexpr uint32 CreateDeviceFlags[] = { (BaseCreateDeviceFlag | D3D11_CREATE_DEVICE_DEBUG), BaseCreateDeviceFlag };
				const auto attempts = std::span{ CreateDeviceFlags }.subspan(useDebugLayer ? 0 : 1);

				Array<D3D11Adapter> hardwareAdapters;
				enumHardwareAdapters(hardwareAdapters);

				// Try every explicit candidate in both debug modes before the default adapter.
				for (const uint32 flags : attempts)
				{
					for (const auto& adapter : hardwareAdapters)
					{
						if (auto deviceInfo = TryCreateDevice(functions, &adapter,
							D3D_DRIVER_TYPE_UNKNOWN, FeatureLevels, flags, writeLog))
						{
							return FinishHardwareDevice(std::move(*deviceInfo), hardwareAdapters, flags, false, writeLog);
						}
					}
				}

				// Keep nullptr + HARDWARE for drivers that may reject explicit selection, even with no candidates.
				writeLog(LogLevel::Info, "ℹ️ Explicit hardware adapters failed. Trying the default adapter (nullptr + HARDWARE)");
				for (const uint32 flags : attempts)
				{
					if (auto deviceInfo = TryCreateDevice(functions, nullptr, D3D_DRIVER_TYPE_HARDWARE, FeatureLevels, flags, writeLog))
					{
						return FinishHardwareDevice(std::move(*deviceInfo), hardwareAdapters, flags, true, writeLog);
					}
				}

				writeLog(LogLevel::Warning, "ℹ️ Failed to create D3D11 device with hardware adapters. Fallback to WARP driver");
				targetDriverType = EngineOption::D3D11Driver::WARP;
			}

			if (targetDriverType == EngineOption::D3D11Driver::WARP)
			{
				if (auto deviceInfo = TryCreateDevice(functions, nullptr, D3D_DRIVER_TYPE_WARP, FeatureLevels, BaseCreateDeviceFlag, writeLog))
				{
					writeLog(LogLevel::Info, fmt::format("✅ D3D11 device created. Driver type: WARP (feature level: {})", ToString(deviceInfo->featureLevel)));
					return std::move(*deviceInfo);
				}

				writeLog(LogLevel::Warning, "ℹ️ Failed to create D3D11 device with WARP driver. Fallback to Reference driver");
				targetDriverType = EngineOption::D3D11Driver::Reference;
			}

			if (targetDriverType == EngineOption::D3D11Driver::Reference)
			{
				if (auto deviceInfo = TryCreateDevice(functions, nullptr, D3D_DRIVER_TYPE_REFERENCE, ReferenceFeatureLevels, BaseCreateDeviceFlag, writeLog))
				{
					writeLog(LogLevel::Info, fmt::format("✅ D3D11 device created. Driver type: Reference (feature level: {})", ToString(deviceInfo->featureLevel)));
					return std::move(*deviceInfo);
				}

				writeLog(LogLevel::Fail, "❌ Failed to create D3D11 device with Reference driver");
			}

			throw InternalEngineError{ "No suitable D3D11 device. Requires feature level 11_0 or higher, ID3D11DeviceContext1 and ConstantBufferOffsetting." };
		}
	}
}
