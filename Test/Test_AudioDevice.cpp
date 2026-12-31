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

# include "AudioDeviceBackend.hpp"
# include <Siv3D/Audio/AudioPlayback.hpp>
# include <cstring>

namespace
{
	using AudioDevice = s3d::detail::AudioDevice;
	using DeviceState = AudioDevice::State;
	using Backend = s3d::Test::AudioDeviceBackend;
}

TEST_CASE("AudioDevice.unavailable_and_context_retry")
{
	Backend backend;
	const auto config = backend.config();
	AudioDevice audio;
	CHECK(audio.state() == DeviceState::Unavailable);
	CHECK(audio.init(ma_backend_null) == MA_NO_BACKEND);
	CHECK(audio.enumerateMicrophones().empty());

	backend.failure = MA_FAILED_TO_INIT_BACKEND;
	CHECK(audio.init(ma_backend_custom, &config) == MA_NO_BACKEND);
	CHECK(audio.state() == DeviceState::Unavailable);
	CHECK(audio.prepare() == MA_NO_BACKEND);
	CHECK(audio.start() == MA_NO_BACKEND);
	CHECK(audio.stop() == MA_SUCCESS);
	CHECK(audio.enumerateMicrophones().empty());
	audio.shutdown();
	CHECK(backend.calls == "init");

	backend.calls.clear();
	backend.failure = MA_SUCCESS;
	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	CHECK(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Idle);
	CHECK(backend.calls == "init");
	audio.shutdown();
	audio.shutdown();
	CHECK(backend.calls == "init uninit");
	CHECK(audio.state() == DeviceState::Unavailable);
}

TEST_CASE("AudioDevice.lazy_open_and_restart")
{
	Backend backend;
	const auto config = backend.config();
	uint32 frames = 0;
	AudioDevice audio{ [](void* data, float* output, const uint32 count) noexcept
	{
		*static_cast<uint32*>(data) += count;
		for (uint32 i = 0; i < count; ++i)
		{
			output[i * 2] = 0.25f;
			output[i * 2 + 1] = -0.5f;
		}
	}, &frames };

	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	CHECK(audio.stop() == MA_SUCCESS);
	CHECK(backend.calls == "init");
	REQUIRE(audio.prepare() == MA_SUCCESS);
	CHECK(audio.prepare() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Prepared);
	CHECK(backend.calls == "init open");
	CHECK(frames == 0);

	REQUIRE(audio.start() == MA_SUCCESS);
	CHECK(audio.start() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Running);
	CHECK(frames == 4);
	CHECK(backend.output == std::array<float, 8>{ 0.25f, -0.5f, 0.25f, -0.5f, 0.25f, -0.5f, 0.25f, -0.5f });
	// A shorter request must be served immediately and leave the next frame untouched.
	std::array<float, 6> block{};
	REQUIRE(ma_device_handle_backend_data_callback(backend.currentDevice, block.data(), nullptr, 2) == MA_SUCCESS);
	CHECK(block == std::array<float, 6>{ 0.25f, -0.5f, 0.25f, -0.5f, 0.0f, 0.0f });
	CHECK(frames == 6);
	REQUIRE(audio.stop() == MA_SUCCESS);
	CHECK(audio.stop() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Prepared);
	REQUIRE(audio.start() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Running);
	CHECK(frames == 10);
	audio.shutdown();
	CHECK(backend.calls == "init open start stop start close uninit");
	CHECK(audio.state() == DeviceState::Unavailable);
}

TEST_CASE("AudioDevice.reopen_keeps_mixer_position")
{
	Backend backend;
	const auto config = backend.config();
	using Playback = s3d::detail::AudioPlayback;
	Playback playback{ 1, 1 };
	auto source = std::make_shared<const Wave>(Array<StereoSampleFloat32>{ { 1, 0 }, { 0, -1 }, { 0.5f, 0 }, { 0, -0.5f } });
	const std::weak_ptr<const Wave> weak = source;
	const auto id = playback.queuePlay(source, { 3 });
	REQUIRE(id);
	source.reset();
	playback.submit();
	AudioDevice audio{ [](void* data, float* output, const uint32 count) noexcept
	{
		static_cast<Playback*>(data)->render(output, count);
	}, &playback };

	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	REQUIRE(audio.start() == MA_SUCCESS);
	CHECK(backend.output == std::array<float, 8>{ 0, 0, 0, 0, 0, 0, 1, 0 });
	backend.notify(ma_device_notification_type_stopped);
	backend.failure = MA_FAILED_TO_OPEN_BACKEND_DEVICE;
	CHECK(audio.start() == MA_FAILED_TO_OPEN_BACKEND_DEVICE);
	playback.collect();
	CHECK_FALSE(weak.expired());
	CHECK(playback.positionFrames() == 4);
	CHECK(playback.contains(*id));
	REQUIRE(playback.queueGain(*id, 0.5f, 4, 4));
	playback.submit();

	backend.failure = MA_SUCCESS;
	REQUIRE(audio.start() == MA_SUCCESS);
	CHECK(backend.output == std::array<float, 8>{ 0, -0.5f, 0.25f, 0, 0, -0.25f, 0, 0 });
	CHECK(playback.positionFrames() == 8);
	CHECK_FALSE(playback.contains(*id));
	playback.collect();
	CHECK(weak.expired());
}

TEST_CASE("AudioDevice.output_errors_release_only_initialized_resources")
{
	for (const auto failure : { MA_FAILED_TO_OPEN_BACKEND_DEVICE, MA_FAILED_TO_START_BACKEND_DEVICE, MA_FAILED_TO_STOP_BACKEND_DEVICE })
	{
		CAPTURE(failure);
		Backend backend;
		const auto config = backend.config();
		AudioDevice audio;
		REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
		backend.failure = failure;
		if (failure == MA_FAILED_TO_STOP_BACKEND_DEVICE)
		{
			REQUIRE(audio.start() == MA_SUCCESS);
			CHECK(audio.stop() == failure);
			CHECK(backend.calls == "init open start stop close");
		}
		else
		{
			CHECK(audio.start() == failure);
			CHECK(backend.calls == ((failure == MA_FAILED_TO_OPEN_BACKEND_DEVICE) ? "init open" : "init open start close"));
		}
		CHECK(audio.state() == DeviceState::Idle);
		CHECK(backend.currentDevice == nullptr);

		// A playback failure must leave capture enumeration usable.
		backend.count = 1;
		CHECK(audio.enumerateMicrophones().size() == 1);
		backend.failure = MA_SUCCESS;
		REQUIRE(audio.start() == MA_SUCCESS);
		CHECK(audio.state() == DeviceState::Running);
	}
}

TEST_CASE("AudioDevice.invalid_format_after_backend_open")
{
	Backend backend;
	const auto config = backend.config();
	AudioDevice audio;
	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);

	// The backend has opened its device before miniaudio validates the negotiated format.
	backend.invalidFormat = true;
	CHECK(audio.prepare() == MA_INVALID_ARGS);
	CHECK(audio.state() == DeviceState::Idle);
	CHECK(backend.calls == "init open close");
	REQUIRE(backend.currentDevice == nullptr);

	backend.invalidFormat = false;
	REQUIRE(audio.start() == MA_SUCCESS);
	audio.shutdown();
	CHECK(backend.calls == "init open close open start close uninit");
}

TEST_CASE("AudioDevice.disconnection_and_reroute")
{
	Backend backend;
	const auto config = backend.config();
	AudioDevice audio;
	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	backend.disconnectOnStart = true;
	CHECK(audio.start() == MA_FAILED_TO_START_BACKEND_DEVICE);
	CHECK(audio.state() == DeviceState::Idle);
	CHECK(backend.calls == "init open start close");

	backend.disconnectOnStart = false;
	REQUIRE(audio.start() == MA_SUCCESS);
	backend.notify(ma_device_notification_type_rerouted);
	CHECK(audio.state() == DeviceState::Running);
	backend.notify(ma_device_notification_type_stopped);
	CHECK(audio.state() == DeviceState::Disconnected);
	REQUIRE(audio.prepare() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Prepared);
	REQUIRE(audio.start() == MA_SUCCESS);
	backend.notify(ma_device_notification_type_stopped);
	REQUIRE(audio.start() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Running);
	CHECK(backend.calls == "init open start close open start close open start close open start");
}

TEST_CASE("AudioDevice.automatic_restart_after_reroute")
{
	Backend backend;
	const auto config = backend.config();
	AudioDevice audio;
	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	REQUIRE(audio.start() == MA_SUCCESS);

	// WASAPI stops and restarts the device itself when the default output changes.
	REQUIRE(ma_device_stop(backend.currentDevice) == MA_SUCCESS);
	backend.notify(ma_device_notification_type_rerouted);
	CHECK(audio.state() == DeviceState::Disconnected);
	REQUIRE(ma_device_start(backend.currentDevice) == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Running);
	CHECK(audio.start() == MA_SUCCESS);
	CHECK(backend.calls == "init open start stop start");
}

TEST_CASE("AudioDevice.stopped_without_notification")
{
	Backend backend;
	backend.notifyOnStop = false;
	backend.output.fill(1.0f);
	const auto config = backend.config();
	AudioDevice audio;
	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	REQUIRE(audio.start() == MA_SUCCESS);
	CHECK(backend.output == std::array<float, 8>{});

	// Simulate a backend that stops without sending a notification.
	REQUIRE(ma_device_stop(backend.currentDevice) == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Disconnected);
	CHECK(audio.stop() == MA_SUCCESS);
	CHECK(audio.state() == DeviceState::Idle);
	CHECK(backend.calls == "init open start stop close");
}

TEST_CASE("AudioDevice.destruction_at_each_stage")
{
	for (const auto state : { DeviceState::Idle, DeviceState::Prepared, DeviceState::Running })
	{
		CAPTURE(state);
		Backend backend;
		{
			const auto config = backend.config();
			AudioDevice audio;
			REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
			if (state == DeviceState::Prepared)
			{
				REQUIRE(audio.prepare() == MA_SUCCESS);
			}
			else if (state == DeviceState::Running)
			{
				REQUIRE(audio.start() == MA_SUCCESS);
			}
		}
		CHECK(backend.calls == ((state == DeviceState::Idle) ? "init uninit"
			: (state == DeviceState::Prepared) ? "init open close uninit" : "init open start close uninit"));
	}
}

TEST_CASE("AudioDevice.microphone_snapshots")
{
	Backend backend;
	const auto config = backend.config();
	AudioDevice audio;
	REQUIRE(audio.init(ma_backend_custom, &config) == MA_SUCCESS);
	CHECK(audio.enumerateMicrophones().empty());

	backend.count = 2;
	std::memcpy(backend.microphones[0].name, "First", sizeof("First"));
	std::memcpy(backend.microphones[1].name, "Second", sizeof("Second"));
	backend.microphones[1].isDefault = MA_TRUE;
	const auto previous = audio.enumerateMicrophones();
	REQUIRE(previous.size() == 2);
	CHECK(previous[0].name == U"First");
	CHECK_FALSE(previous[0].isDefault);
	CHECK(previous[1].name == U"Second");
	CHECK(previous[1].isDefault);

	backend.failure = MA_ERROR;
	CHECK(audio.enumerateMicrophones().empty());
	backend.failure = MA_SUCCESS;
	backend.count = 1;
	std::memcpy(backend.microphones[0].name, "New", sizeof("New"));
	const auto current = audio.enumerateMicrophones();
	REQUIRE(current.size() == 1);
	CHECK(current[0].name == U"New");
	CHECK(previous[0].name == U"First");
	CHECK(audio.state() == DeviceState::Idle);
	CHECK(backend.calls == "init");
}

TEST_CASE("AudioDevice.microphone_ids_are_owned")
{
	ma_device_info source{};
	std::memcpy(source.id.coreaudio, "input-123", sizeof("input-123"));
	const auto coreAudio = s3d::detail::CopyMicrophoneInfo(ma_backend_coreaudio, source);
	source.id.coreaudio[0] = 'X';
	CHECK(coreAudio.id == U"input-123");
	CHECK(s3d::detail::CopyMicrophoneInfo(ma_backend_custom, source).id.isEmpty());

# if SIV3D_PLATFORM(WINDOWS)
	std::memcpy(source.id.wasapi, L"input-456", sizeof(L"input-456"));
	const auto wasapi = s3d::detail::CopyMicrophoneInfo(ma_backend_wasapi, source);
	source.id.wasapi[0] = L'X';
	CHECK(wasapi.id == U"input-456");
# endif
}
