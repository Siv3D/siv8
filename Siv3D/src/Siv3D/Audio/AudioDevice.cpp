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

# include "AudioDevice.hpp"
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Wave.hpp>

namespace s3d::detail
{
	MicrophoneInfo CopyMicrophoneInfo(const ma_backend backend, const ma_device_info& src)
	{
		MicrophoneInfo info;
		info.name = Unicode::FromUTF8(src.name);
		info.isDefault = src.isDefault;

		switch (backend)
		{
		# if SIV3D_PLATFORM(WINDOWS)
		case ma_backend_wasapi:
			info.id = Unicode::FromWstring(src.id.wasapi);
			break;
		# endif
		case ma_backend_coreaudio:
			info.id = Unicode::FromUTF8(src.id.coreaudio);
			break;
		default:
			break;
		}

		return info;
	}

	AudioDevice::AudioDevice(const Render render, void* const userData) noexcept
		: m_render{ render }
		, m_userData{ userData } {}

	AudioDevice::~AudioDevice()
	{
		shutdown();
	}

	ma_result AudioDevice::init(const Optional<ma_backend> backend, const ma_context_config* const config)
	{
		const std::lock_guard lock{ m_mutex };
		if (m_context)
		{
			return MA_SUCCESS;
		}

		auto context = std::make_unique<ma_context>();
		const ma_result result = ma_context_init((backend ? &*backend : nullptr), (backend ? 1 : 0), config, context.get());
		if (result != MA_SUCCESS)
		{
			return result;
		}

		// 自動選択の最後の候補。仮想の出力やマイクを実機として扱わない。
		if (context->backend == ma_backend_null)
		{
			ma_context_uninit(context.get());
			return MA_NO_BACKEND;
		}

		m_context = std::move(context);
		LOG_INFO(fmt::format("ℹ️ Audio backend: {} ({})", ma_get_backend_name(m_context->backend), FromEnum(m_context->backend)));
		return MA_SUCCESS;
	}

	AudioDevice::State AudioDevice::state() const
	{
		const std::lock_guard lock{ m_mutex };
		return stateLocked();
	}

	AudioDevice::State AudioDevice::stateLocked() const noexcept
	{
		if (not m_device)
		{
			return (m_context ? State::Idle : State::Unavailable);
		}

		// Core Audio では経路変更に失敗しても停止通知が届かないことがあるため、機器の状態も確認する。
		if (m_stopNotified.load(std::memory_order_relaxed) || (m_started && (not ma_device_is_started(m_device.get()))))
		{
			return State::Disconnected;
		}

		return (m_started ? State::Running : State::Prepared);
	}

	Array<MicrophoneInfo> AudioDevice::enumerateMicrophones() const
	{
		// ma_context_get_devices() の結果は次の列挙までしか有効でないため、コピーまでを直列化する。
		const std::lock_guard lock{ m_mutex };
		ma_device_info* devices = nullptr;
		ma_uint32 count = 0;
		if ((not m_context) || (ma_context_get_devices(m_context.get(), nullptr, nullptr, &devices, &count) != MA_SUCCESS))
		{
			return{};
		}

		Array<MicrophoneInfo> infos;
		infos.reserve(count);
		for (ma_uint32 i = 0; i < count; ++i)
		{
			infos.push_back(CopyMicrophoneInfo(m_context->backend, devices[i]));
		}

		return infos;
	}

	ma_result AudioDevice::prepare()
	{
		const std::lock_guard lock{ m_mutex };
		return prepareLocked();
	}

	ma_result AudioDevice::prepareLocked()
	{
		switch (stateLocked())
		{
		case State::Unavailable:
			return MA_NO_BACKEND;
		case State::Prepared:
		case State::Running:
			return MA_SUCCESS;
		case State::Disconnected:
			closeDeviceLocked();
			break;
		case State::Idle:
			break;
		}

		auto config = ma_device_config_init(ma_device_type_playback);
		config.playback.format = ma_format_f32;
		config.playback.channels = 2;
		// 機器を切り替えても予約時刻と先読み済み PCM を使えるよう、合成側は 48 kHz に固定する。
		// コールバックの長さは可変のまま受け取り、機器とのレート差は出力側で吸収する。
		config.sampleRate = Wave::DefaultSampleRate;
		config.noFixedSizedCallback = MA_TRUE;
		config.pUserData = this;
		// 開始確定前は出力に書き込まないため、miniaudio によるゼロ初期化を残す。クリップも合成後に任せる。
		// m_mutex を保持したまま start / uninit するため、両コールバックではこのロックを取らない。
		config.dataCallback = [](ma_device* device, void* output, const void*, ma_uint32 frames)
		{
			const auto& self = *static_cast<AudioDevice*>(device->pUserData);
			if (self.m_render)
			{
				self.m_render(self.m_userData, static_cast<float*>(output), frames);
			}
		};

		config.notificationCallback = [](const ma_device_notification* notification)
		{
			// WASAPI は既定機器の変更時に一度停止して経路を切り替え、再開する。
			const auto type = notification->type;
			if ((type == ma_device_notification_type_stopped) || (type == ma_device_notification_type_rerouted))
			{
				auto& self = *static_cast<AudioDevice*>(notification->pDevice->pUserData);
				self.m_stopNotified.store((type == ma_device_notification_type_stopped), std::memory_order_relaxed);
			}
		};

		auto device = std::make_unique<ma_device>();
		m_stopNotified.store(false, std::memory_order_relaxed);
		const ma_result result = ma_device_init(m_context.get(), &config, device.get());
		if (result == MA_SUCCESS)
		{
			m_device = std::move(device);
		}

		return result;
	}

	ma_result AudioDevice::start()
	{
		const std::lock_guard lock{ m_mutex };
		if (const ma_result result = prepareLocked(); result != MA_SUCCESS)
		{
			return result;
		}

		if (m_started)
		{
			return MA_SUCCESS;
		}

		const ma_result result = ma_device_start(m_device.get());
		if (result != MA_SUCCESS)
		{
			closeDeviceLocked();
			return result;
		}

		m_started = true;
		if (stateLocked() == State::Disconnected)
		{
			closeDeviceLocked();
			return MA_FAILED_TO_START_BACKEND_DEVICE;
		}

		return MA_SUCCESS;
	}

	ma_result AudioDevice::stop()
	{
		const std::lock_guard lock{ m_mutex };
		if (stateLocked() == State::Disconnected)
		{
			closeDeviceLocked();
			return MA_SUCCESS;
		}

		if (not m_started)
		{
			return MA_SUCCESS;
		}

		const ma_result result = ma_device_stop(m_device.get());
		if (result != MA_SUCCESS)
		{
			closeDeviceLocked();
			return result;
		}

		m_started = false;
		m_stopNotified.store(false, std::memory_order_relaxed);
		return MA_SUCCESS;
	}

	void AudioDevice::closeDeviceLocked() noexcept
	{
		if (m_device)
		{
			// 最終解放は直接 uninit する。機器消失時に stop が完了通知を待ち続けることがある。
			ma_device_uninit(m_device.get());
			m_device.reset();
			m_started = false;
		}
	}

	void AudioDevice::shutdown()
	{
		const std::lock_guard lock{ m_mutex };
		closeDeviceLocked();
		if (m_context)
		{
			ma_context_uninit(m_context.get());
			m_context.reset();
		}
	}
}
