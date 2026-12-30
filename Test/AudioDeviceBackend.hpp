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
# include "Siv3DTest.hpp"
# include <Siv3D/Audio/AudioDevice.hpp>
# include <array>
# include <string>

namespace s3d::Test
{
	// Use miniaudio's asynchronous backend interface. The test drives data and notifications explicitly.
	struct AudioDeviceBackend
	{
		ma_result failure = MA_SUCCESS;
		bool invalidFormat = false;
		bool disconnectOnStart = false;
		bool notifyOnStop = true;
		ma_device* currentDevice = nullptr;
		std::array<float, 8> output{};
		std::array<ma_device_info, 2> microphones{};
		size_t count = 0;
		std::string calls;

		static AudioDeviceBackend& Get(const ma_context* context)
		{
			return *static_cast<AudioDeviceBackend*>(context->pUserData);
		}

		void notify(const ma_device_notification_type type) const
		{
			if (currentDevice && currentDevice->onNotification)
			{
				ma_device_notification event{};
				event.pDevice = currentDevice;
				event.type = type;
				currentDevice->onNotification(&event);
			}
		}

		ma_context_config config()
		{
			calls.reserve(256);
			auto result = ma_context_config_init();
			result.pUserData = this;
			auto& api = result.custom;
			api.onContextInit = [](ma_context* context, const ma_context_config*, ma_backend_callbacks*)
			{
				auto& self = Get(context);
				self.calls += "init";
				return ((self.failure == MA_FAILED_TO_INIT_BACKEND) ? self.failure : MA_SUCCESS);
			};
			api.onContextUninit = [](ma_context* context)
			{
				Get(context).calls += " uninit";
				return MA_SUCCESS;
			};
			api.onContextEnumerateDevices = [](ma_context* context, ma_enum_devices_callback_proc callback, void* data)
			{
				auto& self = Get(context);
				for (size_t i = 0; i < self.count; ++i)
				{
					if (not callback(context, ma_device_type_capture, &self.microphones[i], data))
					{
						break;
					}
				}
				return ((self.failure == MA_ERROR) ? MA_ERROR : MA_SUCCESS);
			};
			api.onDeviceInit = [](ma_device* device, const ma_device_config* config, ma_device_descriptor* playback, ma_device_descriptor*)
			{
				auto& self = Get(device->pContext);
				self.calls += " open";
				if (self.failure == MA_FAILED_TO_OPEN_BACKEND_DEVICE)
				{
					return self.failure;
				}
				if ((config->deviceType != ma_device_type_playback) || playback->pDeviceID || (playback->shareMode != ma_share_mode_shared)
					|| (playback->format != ma_format_f32) || (playback->channels != 2) || (playback->sampleRate != 48'000))
				{
					return MA_INVALID_DEVICE_CONFIG;
				}
				playback->periodSizeInFrames = 4;
				ma_channel_map_init_standard(ma_standard_channel_map_default, playback->channelMap, MA_MAX_CHANNELS, 2);
				if (self.invalidFormat)
				{
					playback->format = ma_format_unknown;
				}
				self.currentDevice = device;
				return MA_SUCCESS;
			};
			api.onDeviceUninit = [](ma_device* device)
			{
				auto& self = Get(device->pContext);
				self.calls += " close";
				self.notify(ma_device_notification_type_stopped);
				self.currentDevice = nullptr;
				return MA_SUCCESS;
			};
			api.onDeviceStart = [](ma_device* device)
			{
				auto& self = Get(device->pContext);
				self.calls += " start";
				if (self.failure == MA_FAILED_TO_START_BACKEND_DEVICE)
				{
					return self.failure;
				}
				if (self.disconnectOnStart)
				{
					self.notify(ma_device_notification_type_stopped);
				}
				return ma_device_handle_backend_data_callback(device, self.output.data(), nullptr, 4);
			};
			api.onDeviceStop = [](ma_device* device)
			{
				auto& self = Get(device->pContext);
				self.calls += " stop";
				if (self.notifyOnStop)
				{
					self.notify(ma_device_notification_type_stopped);
				}
				return ((self.failure == MA_FAILED_TO_STOP_BACKEND_DEVICE) ? self.failure : MA_SUCCESS);
			};
			return result;
		}
	};
}
