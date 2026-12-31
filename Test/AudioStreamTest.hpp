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
	class ObservedAudioReader final : public MemoryViewReader
	{
	public:

		using MemoryViewReader::MemoryViewReader;
		using MemoryViewReader::read;

		int64 read(void* dst, const int64 count) override
		{
			requested += count;
			return (failReads ? 0 : MemoryViewReader::read(dst, count));
		}

		int64 setPos(const int64 pos) override
		{
			lastSeek = pos;
			return ((pos < allowedFrom) ? -1 : MemoryViewReader::setPos(pos));
		}

		int64 requested = 0;
		int64 allowedFrom = 0;
		int64 lastSeek = -1;
		bool failReads = false;
	};

	// Opus と MP3 のシークは、どちらも移動先の約 1 秒前のパケットから再開できる。
	template <class Reader>
	void CheckLongSeekCheckpoint(Blob bytes)
	{
		using Status = s3d::detail::AudioReadStatus;
		constexpr uint64 Rate = 48'000, Batch = 2'048;
		constexpr uint64 Loop = (2 * Rate + 71), First = (5 * Rate + 123), Second = (10 * Rate + 321);
		const Wave expected = AudioDecoder::Decode(MemoryViewReader{ bytes.data(), bytes.size() });
		REQUIRE(expected.sampleRate() == Rate);
		REQUIRE(expected.size() > (Second + Rate));
		auto input = std::make_unique<ObservedAudioReader>(bytes.data(), bytes.size());
		auto* const source = input.get();
		auto reader = Reader::Open(std::move(input));
		REQUIRE(reader);
		Wave output{ 4'096 };
		const auto checkPCM = [&](const uint64 target)
		{
			CAPTURE(target);
			REQUIRE(reader->positionFrames() == target);
			REQUIRE(reader->readFrames(output).frames == output.size());
			CHECK(std::ranges::equal(output, expected.subspan(target, output.size())));
		};
		const auto advance = [&](const uint64 target)
		{
			while (reader->positionFrames() < target)
			{
				const uint64 before = reader->positionFrames();
				REQUIRE(reader->seekTowards(target, Batch));
				REQUIRE(reader->positionFrames() == Min(target, (before + Batch)));
			}
			checkPCM(target);
		};

		// 短いシークでは先頭から戻り、4 秒ちょうどから再訪用の履歴を使う。
		REQUIRE(reader->seekFrame(4 * Rate - 1));
		REQUIRE(reader->seekTowards(3 * Rate, 0));
		CHECK(reader->positionFrames() == 0);
		REQUIRE(reader->seekFrame(4 * Rate));
		REQUIRE(reader->seekTowards(3 * Rate, Batch));
		checkPCM(3 * Rate);
		REQUIRE(reader->seekFrame(0));
		REQUIRE(reader->setLoopStart(Loop));
		advance(First);
		// 先頭・ループ始点からの再復号では 1 回の補充で届かない。
		REQUIRE(reader->seekTowards((First - Rate), Batch));
		checkPCM(First - Rate);
		advance(First);

		// 分割シークを途中でやめ、通常の読み出しで新しい候補点を通っても元の履歴が残る。
		REQUIRE(reader->seekTowards(Second, Batch));
		Wave skipped{ Second - reader->positionFrames() };
		REQUIRE(reader->readFrames(skipped).frames == skipped.size());
		REQUIRE(reader->seekTowards(First, 0));
		const uint64 restored = reader->positionFrames();
		REQUIRE(restored <= (First - Rate));
		REQUIRE((First - Rate - restored) < Batch);
		advance(First);

		// さらに先へ移動して再訪用の履歴を更新しても、ループ始点は上書きしない。
		advance(Second);
		REQUIRE(reader->seekTowards((Second - Rate), Batch));
		checkPCM(Second - Rate);
		REQUIRE(reader->seekTowards(Loop, Batch));
		checkPCM(Loop);
		REQUIRE(reader->seekFrame(Second));
		checkPCM(Second);

		// 保存済み位置より前に新しいループを設けたら、その始点の復号を飛ばさない。
		constexpr uint64 NewLoop = (6 * Rate + 13);
		REQUIRE_FALSE(reader->setLoopStart(NewLoop));
		REQUIRE(reader->seekFrame(0));
		REQUIRE(reader->seekFrame(Second));
		REQUIRE(reader->seekTowards(NewLoop, Batch));
		checkPCM(NewLoop);
		REQUIRE(reader->setLoopStart(0));
		REQUIRE(reader->seekFrame(expected.size()));
		CHECK(reader->readFrames(output).status == Status::End);
		CHECK_FALSE(reader->seekFrame(expected.size() + 1));
		REQUIRE(reader->seekFrame(0));
		checkPCM(0);

		// 両方から戻れる場合は近い方を使い、ループを解除しても再訪用の履歴は残す。
		constexpr uint64 LaterLoop = (Second - Rate / 2);
		REQUIRE(reader->setLoopStart(LaterLoop));
		REQUIRE(reader->seekFrame(Second));
		checkPCM(Second);
		REQUIRE(reader->seekTowards(LaterLoop, Batch));
		checkPCM(LaterLoop);
		REQUIRE(reader->setLoopStart(0));
		REQUIRE(reader->seekTowards((Second - Rate), Batch));
		checkPCM(Second - Rate);

		// 復元元のページ / フレームが破損したら、保存した状態だけで成功させない。
		REQUIRE(source->lastSeek > 0);
		REQUIRE(source->lastSeek < bytes.ssize());
		bytes.data()[source->lastSeek] ^= Byte{ 1 };
		CHECK_FALSE(reader->seekFrame(Second - Rate));
		CHECK(reader->readFrames({}).status == Status::Error);
		CHECK_FALSE(reader->seekFrame(0));
	}

	class GatedAudioReader final : public MemoryReader
	{
	public:

		using MemoryReader::MemoryReader;
		using MemoryReader::read;

		int64 read(void* dst, const int64 bytes) override
		{
			if ((blockFrom <= getPos()) && std::exchange(armed, false))
			{
				started.set_value(std::this_thread::get_id());
				if (resume.get_future().wait_for(std::chrono::seconds{ 5 }) != std::future_status::ready)
				{
					return 0;
				}
			}
			return MemoryReader::read(dst, bytes);
		}

		int64 blockFrom = 0;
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
