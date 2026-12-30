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
# include "CodecIOTest.hpp"
# include <chrono>
# include <future>
# include <thread>
# include <utility>
# include <Siv3D/Audio/AudioStream.hpp>

namespace s3d::Test
{
	class GatedAudioReader final : public MemoryReader
	{
	public:

		using MemoryReader::MemoryReader;
		using MemoryReader::read;

		int64 read(void* dst, const int64 bytes) override
		{
			if (std::exchange(armed, false))
			{
				started.set_value(std::this_thread::get_id());
				if (resume.get_future().wait_for(std::chrono::seconds{ 5 }) != std::future_status::ready)
				{
					return 0;
				}
			}
			return MemoryReader::read(dst, bytes);
		}

		bool armed = false;
		std::promise<std::thread::id> started;
		std::promise<void> resume;
	};

	inline std::shared_ptr<detail::AudioStream> OpenAudioStream(const Wave& wave, const uint32 capacity, const Optional<detail::AudioLoop> loop = none)
	{
		return detail::AudioStream::Open(std::make_unique<MemoryReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo)),
			AudioFormat::WAV, capacity, loop);
	}

	// 完了条件で同期する。期限はワーカーが停止した場合にテストを打ち切るためだけに使う。
	bool WaitForAudio(auto condition)
	{
		const auto deadline = (std::chrono::steady_clock::now() + std::chrono::seconds{ 5 });
		while (not condition())
		{
			if (deadline <= std::chrono::steady_clock::now())
			{
				return false;
			}
			std::this_thread::sleep_for(std::chrono::milliseconds{ 1 });
		}
		return true;
	}
}
