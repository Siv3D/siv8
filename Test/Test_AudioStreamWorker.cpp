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

# include "CodecIOTest.hpp"
# include <array>
# include <chrono>
# include <future>
# include <thread>
# include <utility>
# include <Siv3D/Audio/AudioPlayback.hpp>
# include <Siv3D/Audio/AudioStream.hpp>
# include <Siv3D/Audio/AudioStreamWorker.hpp>

namespace
{
	using Stream = s3d::detail::AudioStream;
	using Worker = s3d::detail::AudioStreamWorker;
	using Status = s3d::detail::AudioReadStatus;
	using Loop = s3d::detail::AudioLoop;

	std::shared_ptr<Stream> Open(const Wave& wave, const uint32 capacity, const Optional<Loop> loop = none)
	{
		return Stream::Open(std::make_unique<MemoryReader>(wave.encodeWAV(WAVSaveFormat::Float32Stereo)),
			AudioFormat::WAV, capacity, loop);
	}

	// 完了条件で同期する。期限はワーカーが停止した場合にテストを打ち切るためだけに使う。
	bool WaitUntil(auto condition)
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

TEST_CASE("AudioStreamWorker.registration_and_short_end")
{
	const auto stream = Open(Wave{ 5 }, 8);
	const auto other = Open(Wave{ 16 }, 8);
	REQUIRE(stream);
	REQUIRE(other);
	REQUIRE(stream->prefetch(2) == 2);
	Worker worker{ 1, 2 };
	Worker second{ 1 };
	CHECK_FALSE(worker.attach(nullptr));
	CHECK_FALSE(worker.ready(*stream, 1));
	REQUIRE(worker.attach(stream));
	CHECK_FALSE(worker.attach(other));
	CHECK_FALSE(second.attach(stream));
	CHECK_FALSE(second.detach(*stream));
	CHECK_FALSE(stream->seekFrame(1));
	REQUIRE(WaitUntil([&] { return worker.ready(*stream, 8); }));
	CHECK(stream->status() == Status::End);
	REQUIRE(worker.detach(*stream));
	CHECK_FALSE(worker.detach(*stream));
	CHECK_FALSE(worker.ready(*stream, 1));
	CHECK(stream->bufferedFrames() == 5);
	REQUIRE(stream->seekFrame(1));
	REQUIRE(second.attach(stream));
	REQUIRE(WaitUntil([&] { return second.ready(*stream, 8); }));
	REQUIRE(second.detach(*stream));
	CHECK(stream->bufferedFrames() == 4);
}

TEST_CASE("AudioStreamWorker.refill_exit_and_stop")
{
	// 左はイントロ、区間ループ、アウトロ。右は全体ループを指定時刻で停止する。
	const Wave left{ Array<StereoSampleFloat32>{ { 1, 0 }, { 2, 0 }, { 3, 0 }, { 4, 0 }, { 5, 0 }, { 6, 0 }, { 7, 0 } } };
	const Wave right{ Array<StereoSampleFloat32>{ { 0, -1 }, { 0, -2 } } };
	const auto a = Open(left, 9, Loop{ 2, 5 });
	const auto b = Open(right, 9, Loop{});
	REQUIRE(a);
	REQUIRE(b);
	Worker worker{ 2, 4 };
	REQUIRE(worker.attach(a));
	REQUIRE(worker.attach(b));
	const auto ready = [&] { return (worker.ready(*a, 9) && worker.ready(*b, 9)); };
	REQUIRE(WaitUntil(ready));

	s3d::detail::AudioPlayback playback{ 2, 2 };
	const auto first = playback.queueStream(a);
	const auto second = playback.queueStream(b);
	REQUIRE(first);
	REQUIRE(second);
	playback.submit();
	std::array<float, 54> output{};
	playback.render(output.data(), 9);
	REQUIRE(WaitUntil(ready));

	// 18 フレームまでは先読み済み。左はその次の境界 (20) で解除して 2 フレーム続く。
	REQUIRE(playback.queueExitLoop(*first));
	REQUIRE(playback.queueStop(*second, 21));
	playback.submit();
	playback.render(output.data() + 18, 9);
	REQUIRE(WaitUntil(ready));
	playback.render(output.data() + 36, 9);
	CHECK_FALSE(playback.contains(*first));
	CHECK_FALSE(playback.contains(*second));
	CHECK(playback.rejectedCommands() == 0);
	CHECK(a->positionFrames() == 22);
	CHECK(b->positionFrames() == 21);
	CHECK(a->underrunFrames() == 0);
	CHECK(b->underrunFrames() == 0);
	for (size_t i = 0; i < 27; ++i)
	{
		CAPTURE(i);
		constexpr float Left[] = { 1, 2, 3, 4, 5, 3, 4, 5, 3, 4, 5, 3, 4, 5, 3, 4, 5, 3, 4, 5, 6, 7 };
		CHECK(output[i * 2] == ((i < std::size(Left)) ? Left[i] : 0.0f));
		CHECK(output[i * 2 + 1] == ((i < 21) ? right[i % 2].right : 0.0f));
	}
	playback.collect();
	REQUIRE(worker.detach(*b));
	CHECK(b->bufferedFrames() >= 6);
	CHECK(b->seekFrame(1));
}

TEST_CASE("AudioStreamWorker.error_does_not_block_other_streams")
{
	const Blob bytes = Wave{ 8 }.encodeWAV(WAVSaveFormat::Float32Stereo);
	const auto broken = Stream::Open(std::make_unique<Test::ChunkedReader>(bytes, bytes.ssize() - 1), AudioFormat::WAV, 8);
	const auto good = Open(Wave{ 17 }, 8);
	REQUIRE(broken);
	REQUIRE(good);
	Worker worker{ 2, 4 };
	REQUIRE(worker.attach(broken));
	REQUIRE(worker.attach(good));
	REQUIRE(WaitUntil([&] { return ((broken->status() == Status::Error) && worker.ready(*good, 8)); }));
	CHECK(worker.ready(*good, 16));
	CHECK_FALSE(worker.ready(*broken, 1));
	REQUIRE(worker.detach(*broken));
	CHECK(broken->bufferedFrames() == 4);
	CHECK_FALSE(worker.attach(broken));
}

TEST_CASE("AudioStreamWorker.registration_during_io_and_shutdown")
{
	class GatedReader final : public MemoryReader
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

	const Blob bytes = Wave{ 20 }.encodeWAV(WAVSaveFormat::Float32Stereo);
	auto reader = std::make_unique<GatedReader>(bytes);
	auto* const gate = reader.get();
	const auto blocked = Stream::Open(std::move(reader), AudioFormat::WAV, 8);
	auto secondReader = std::make_unique<GatedReader>(bytes);
	auto* const secondGate = secondReader.get();
	const auto warm = Stream::Open(std::move(secondReader), AudioFormat::WAV, 8);
	auto other = Open(Wave{ 20 }, 8);
	REQUIRE(blocked);
	REQUIRE(warm);
	REQUIRE(warm->prefetch(4) == 4);
	REQUIRE(other);
	const std::weak_ptr<Stream> held = other;
	{
		Worker worker{ 3, 2 };
		gate->armed = true;
		secondGate->armed = true;
		auto started = gate->started.get_future();
		auto secondStarted = secondGate->started.get_future();
		REQUIRE(worker.attach(blocked));
		REQUIRE(started.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		CHECK(started.get() != std::this_thread::get_id());
		CHECK(worker.attach(warm));
		CHECK(worker.attach(other));
		CHECK_FALSE(worker.ready(*other, 1));
		gate->resume.set_value();

		// 未補充の other が先行する。残量が 2 < 4 でも同じ巡回内で再び選ばない。
		REQUIRE(secondStarted.wait_for(std::chrono::seconds{ 5 }) == std::future_status::ready);
		CHECK(worker.ready(*other, 2));
		CHECK_FALSE(worker.ready(*other, 3));
		CHECK(worker.detach(*other));
		CHECK(worker.attach(other));
		other.reset();
		CHECK_FALSE(held.expired());
		secondGate->resume.set_value();
		REQUIRE(worker.detach(*warm));
		CHECK(warm->bufferedFrames() >= 6);
	}
	CHECK(held.expired());
	CHECK(blocked->seekFrame(0));
}
