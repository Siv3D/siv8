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
# include "AudioDeviceBackend.hpp"
# include "AudioStreamTest.hpp"
# include <Siv3D/Audio/AudioPlaybackSystem.hpp>

namespace s3d::Test::AudioTrackTest
{
	using State = AudioTrack::State;
	using PlaybackSystem = s3d::detail::AudioPlaybackSystem;
	using Stream = s3d::detail::AudioStream;

	template <class T>
	concept CanPlay = requires(T&& track) { std::forward<T>(track).play(); };

	template <class T>
	concept CanPrepare = requires(T&& track) { std::forward<T>(track).prepare(); };

	template <class T>
	concept CanRestart = requires(T&& track) { std::forward<T>(track).restart(); };

	constexpr Duration FrameTime(const uint32 frames)
	{
		return Duration{ frames / 48'000.0 };
	}

	inline Wave ConstantWave(const float left, const float right)
	{
		return Wave{ Array<StereoSampleFloat32>(32, StereoSampleFloat32{ left, right }) };
	}

	struct BlockedStream
	{
		std::shared_ptr<Stream> stream;
		Test::GatedAudioReader* gate;

		explicit BlockedStream(const uint32 prefilled = 0)
			: BlockedStream{ ConstantWave(0, 0.5f), prefilled, 64 } {}

		BlockedStream(const Wave& wave, const uint32 prefilled, const uint32 capacity = Stream::DefaultCapacity)
		{
			auto reader = std::make_unique<Test::GatedAudioReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo));
			gate = reader.get();
			stream = Stream::Open(std::move(reader), AudioFormat::WAV, capacity);
			REQUIRE(stream);
			REQUIRE(stream->prefetch(prefilled) == prefilled);
			gate->armed = true;
		}

		void wait()
		{
			REQUIRE(gate->started.get_future().wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		}
	};

	struct Output
	{
		Test::AudioDeviceBackend backend;
		PlaybackSystem system;

		explicit Output(const PlaybackSystem::Config config = {})
			: system{ config }
		{
			const auto settings = backend.config();
			REQUIRE(system.init(ma_backend_custom, &settings) == MA_SUCCESS);
		}

		AudioTrack constant(const float left, const float right)
		{
			return system.makeTrack(std::make_shared<const Wave>(ConstantWave(left, right)));
		}

		template <uint32 Frames>
		std::array<float, 2 * Frames> render()
		{
			REQUIRE(backend.currentDevice);
			std::array<float, 2 * Frames> output;
			output.fill(9);
			REQUIRE(ma_device_handle_backend_data_callback(backend.currentDevice, output.data(), nullptr, Frames) == MA_SUCCESS);
			return output;
		}

		void frame(const float left, const float right)
		{
			CHECK(render<1>() == std::array<float, 2>{ left, right });
		}
	};
}
