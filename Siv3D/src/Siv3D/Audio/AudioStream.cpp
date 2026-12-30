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

# include "AudioStream.hpp"
# include "AudioMixer.hpp"
# include "../AudioFormat/PCMReader.hpp"
# include "../AudioFormat/OggVorbis/OggVorbisReader.hpp"
# include "../WaveProcessing/AudioResampler.hpp"
# include <algorithm>
# include <variant>

namespace s3d::detail
{
	struct AudioStream::Decoder
	{
		std::variant<PCMReader, OggVorbisReader> reader;
		const uint32 sampleRate;
		const uint64 frameCount;
		AudioResampler converter;
		const uint64 loopBegin;
		const uint64 loopEnd;
		const Optional<uint64> repeats;
		Optional<uint64> remaining;
		bool jumpPending = false;
		std::atomic<bool> exitRequested{ false };

		// シーク以降の連続した入力を原音位置へ戻す。
		std::atomic<uint64> origin{ 0 };
		uint64 jumps = 0;
		std::atomic<uint64> publishedJumps{ 0 };

		// 短い区間は最初の折り返し時に原音のまま保存し、周回ごとのシークを省く。
		// 読み取り位置をループ終点に残すので、解除後はそのまま続きを復号できる。
		static constexpr size_t CacheLimit = 4096;
		Array<StereoSampleFloat32> cache;
		size_t cacheOffset = 0;
		AudioReadStatus cacheEnd = AudioReadStatus::Data;

		template <class Reader>
		Decoder(Reader&& input, const AudioInfo& info, const AudioLoop& loop)
			: reader{ std::move(input) }
			, sampleRate{ info.sampleRate }
			, frameCount{ *info.frameCount }
			, converter{ sampleRate, AudioMixer::SampleRate }
			, loopBegin{ loop.begin }
			, loopEnd{ loop.end.value_or(frameCount) }
			, repeats{ loop.repeats }
			, remaining{ (loopEnd ? repeats : Optional<uint64>{ 0 }) }
		{
			if (auto* vorbis = std::get_if<OggVorbisReader>(&reader); vorbis && loopBegin && (remaining != 0))
			{
				vorbis->setLoopStart(loopBegin);
			}
		}

		[[nodiscard]]
		SeekResult seek(const uint64 frame, const uint64 maxSkip)
		{
			if (auto* vorbis = std::get_if<OggVorbisReader>(&reader))
			{
				if (not vorbis->seekTowards(frame, maxSkip))
				{
					return SeekResult::Failed;
				}
				if (vorbis->positionFrames() != frame)
				{
					return SeekResult::Pending;
				}
			}
			else if (not std::get<PCMReader>(reader).seekFrame(frame))
			{
				return SeekResult::Failed;
			}

			converter.reset();
			cache.clear();
			cacheOffset = 0;
			jumpPending = false;
			remaining = ((frame < loopEnd) ? repeats : Optional<uint64>{ 0 });
			origin.store(frame, std::memory_order_relaxed);
			jumps = 0;
			publishedJumps.store(0, std::memory_order_relaxed);
			return SeekResult::Complete;
		}

		[[nodiscard]]
		bool jump(auto& input)
		{
			jumpPending = false;
			if (exitRequested.load(std::memory_order_acquire))
			{
				remaining = 0;
				return true;
			}

			if (cache.empty())
			{
				const uint64 length = (loopEnd - loopBegin);
				if (not input.seekFrame(loopBegin))
				{
					return false;
				}

				if ((length <= CacheLimit) && (remaining != 1))
				{
					cache.resize(static_cast<size_t>(length));
					const auto result = input.readFrames(cache);
					if ((result.status == AudioReadStatus::Error) || (result.frames != length))
					{
						return false;
					}
					cacheEnd = result.status;
				}
			}
			cacheOffset = 0;
			++jumps;
			if (remaining)
			{
				--*remaining;
			}
			return true;
		}

		[[nodiscard]]
		AudioReadResult readInput(auto& input, const std::span<StereoSampleFloat32> dst)
		{
			for (;;)
			{
				// 次の入力が必要になるまで折り返しを決定しない。変換器の履歴と位相は維持する。
				if (jumpPending && (not jump(input)))
				{
					return{ 0, AudioReadStatus::Error };
				}

				if (cacheOffset < cache.size())
				{
					const size_t count = Min(dst.size(), (cache.size() - cacheOffset));
					std::copy_n(cache.data() + cacheOffset, count, dst.data());
					cacheOffset += count;
					const bool last = (cacheOffset == cache.size());
					jumpPending = (last && (remaining != 0));
					return{ count, ((last && (not jumpPending)) ? cacheEnd : AudioReadStatus::Data) };
				}

				if (remaining == 0)
				{
					return input.readFrames(dst);
				}

				// 原音末尾までのループでは、最後の PCM に続く終端の確認もリーダーに任せる。
				const bool partial = (loopEnd < frameCount);
				const size_t count = (partial ? Min<uint64>(dst.size(), (loopEnd - input.positionFrames())) : dst.size());
				auto block = input.readFrames(dst.first(count));
				if (block.status == AudioReadStatus::Error)
				{
					return block;
				}

				jumpPending = ((block.status == AudioReadStatus::End) || (partial && (loopEnd == input.positionFrames())));
				if (jumpPending)
				{
					block.status = AudioReadStatus::Data;
				}
				// 最後の PCM の次の読み出しで初めて終端が判明した場合も、同じ呼び出しで続ける。
				if (block.frames || (not jumpPending))
				{
					return block;
				}
			}
		}
	};

	std::shared_ptr<AudioStream> AudioStream::Open(std::unique_ptr<IReader> reader, const AudioFormat format,
		const uint32 capacity, const Optional<AudioLoop> loop)
	{
		if (capacity == 0)
		{
			return{};
		}

		const auto create = [=](auto input) -> std::shared_ptr<AudioStream>
		{
			if (not input)
			{
				return{};
			}

			const auto info = input->info();
			if ((not info.frameCount) || (loop && (not loop->isValid(*info.frameCount))))
			{
				return{};
			}

			auto decoder = std::make_unique<Decoder>(std::move(*input), info, loop.value_or(AudioLoop{ 0, none, 0 }));
			return std::shared_ptr<AudioStream>{ new AudioStream{ std::move(decoder), capacity } };
		};

		switch (format)
		{
		case AudioFormat::WAV:
			return create(PCMReader::OpenWAV(std::move(reader)));
		case AudioFormat::AIFF:
			return create(PCMReader::OpenAIFF(std::move(reader)));
		case AudioFormat::OggVorbis:
			return create(OggVorbisReader::OpenForStreaming(std::move(reader)));
		default:
			return{};
		}
	}

	AudioStream::AudioStream(std::unique_ptr<Decoder> decoder, const uint32 capacity)
		: m_decoder{ std::move(decoder) }
		, m_size{ size_t{ capacity } + 1 }
		, m_buffer{ std::make_unique_for_overwrite<StereoSampleFloat32[]>(m_size) } {}

	AudioStream::~AudioStream() = default;

	uint32 AudioStream::sourceSampleRate() const noexcept
	{
		return m_decoder->sampleRate;
	}

	uint64 AudioStream::sourceFrameCount() const noexcept
	{
		return m_decoder->frameCount;
	}

	uint64 AudioStream::sourcePositionFrames(const double fraction) const noexcept
	{
		const uint64 position = positionFrames();
		const auto published = m_published.load(std::memory_order_acquire);
		const auto& decoder = *m_decoder;
		if ((published.status == AudioReadStatus::End) && ((position % m_size) == published.write))
		{
			return decoder.frameCount;
		}

		// 各周の変換後の長さを丸めず、累積消費数を一度だけ原音レートに換算する。
		constexpr uint32 Rate = AudioMixer::SampleRate;
		const uint64 origin = decoder.origin.load(std::memory_order_relaxed);
		const uint64 linear = (origin + (position / Rate) * decoder.sampleRate
			+ static_cast<uint64>((static_cast<double>(position % Rate) + fraction) * decoder.sampleRate / Rate));
		if ((linear < decoder.loopEnd) || (decoder.loopEnd <= origin) || (decoder.repeats == 0))
		{
			return linear;
		}

		// 解除時もフィルタやリングの先読みに含まれる折り返しは有効。
		const uint64 length = (decoder.loopEnd - decoder.loopBegin);
		const uint64 wraps = ((linear - decoder.loopBegin) / length);
		const uint64 limit = ((decoder.exitRequested.load(std::memory_order_acquire) || (published.status == AudioReadStatus::Error))
			? decoder.publishedJumps.load(std::memory_order_relaxed) : decoder.repeats.value_or(wraps));
		return (linear - Min(wraps, limit) * length);
	}

	size_t AudioStream::available(const size_t read, const size_t write) const noexcept
	{
		return ((read <= write) ? (write - read) : (m_size - read + write));
	}

	uint32 AudioStream::bufferedFrames() const noexcept
	{
		const size_t read = (positionFrames() % m_size);
		return static_cast<uint32>(available(read, m_published.load(std::memory_order_relaxed).write));
	}

	Optional<AudioReadStatus> AudioStream::startupStatus(const uint32 minFrames) const noexcept
	{
		if (seekPending())
		{
			return none;
		}
		const auto published = m_published.load(std::memory_order_acquire);
		const size_t frames = available((positionFrames() % m_size), published.write);
		if ((published.status == AudioReadStatus::Error) || ((published.status == AudioReadStatus::End) && (not frames)))
		{
			return published.status;
		}
		if (frames && ((published.status == AudioReadStatus::End) || (Min(minFrames, capacity()) <= frames)))
		{
			return AudioReadStatus::Data;
		}
		return none;
	}

	bool AudioStream::canSeek(const uint64 sourceFrame) const noexcept
	{
		return (sourceFrame <= m_decoder->frameCount);
	}

	void AudioStream::requestSeek(const uint64 sourceFrame, const bool exitLoop) noexcept
	{
		m_resumeFraction = 0;
		m_decoder->exitRequested.store(exitLoop, std::memory_order_relaxed);
		m_seek.store(sourceFrame, std::memory_order_release);
	}

	uint32 AudioStream::prefetch(const uint32 maxFrames) noexcept
	{
		return ((maxFrames && seekPending()) ? prefetchSeek(maxFrames, NoSeek) : fill(maxFrames));
	}

	uint32 AudioStream::prefetchSeek(const uint32 maxFrames, const uint64 maxSkip) noexcept
	{
		// 先読み済みの末尾や満杯のリングからも移動する。移動先の最初の補充まで合成を待たせる。
		const uint64 target = m_seek.exchange(Seeking, std::memory_order_acq_rel);
		uint32 written = 0;
		const auto result = resetDecoder(target, maxSkip);
		if (result == SeekResult::Complete)
		{
			written = fill(maxFrames);
		}
		else if (result == SeekResult::Failed)
		{
			// 再生中の移動に失敗した場合、移動前の PCM は再生しない。
			m_position.store(0, std::memory_order_relaxed);
			m_published.store({ 0, AudioReadStatus::Error }, std::memory_order_release);
		}

		// 長い読み飛ばしは次の巡回で続ける。処理中に新しい要求が届いたら、そちらを優先する。
		uint64 expected = Seeking;
		const uint64 next = ((result == SeekResult::Pending) ? target : NoSeek);
		m_seek.compare_exchange_strong(expected, next, std::memory_order_release, std::memory_order_relaxed);
		return written;
	}

	uint32 AudioStream::fill(const uint32 maxFrames) noexcept
	{
		auto published = m_published.load(std::memory_order_relaxed);
		const size_t read = (positionFrames() % m_size);
		const size_t budget = Min<size_t>(maxFrames, (m_size - 1 - available(read, published.write)));
		size_t total = 0;
		while ((total < budget) && (published.status == AudioReadStatus::Data))
		{
			const size_t count = Min((budget - total), (m_size - published.write));
			try
			{
				const auto result = m_decoder->converter.readFrames({ (m_buffer.get() + published.write), count },
					[this](const auto dst)
					{
						return std::visit([&](auto& input) { return m_decoder->readInput(input, dst); }, m_decoder->reader);
					});
				published.status = result.status;
				const size_t next = (published.write + result.frames);
				published.write = static_cast<uint32>((next == m_size) ? 0 : next);
				total += result.frames;
			}
			catch (...)
			{
				// 復号器が途中まで書き込んだ区間は公開しない。
				published.status = AudioReadStatus::Error;
			}
			m_decoder->publishedJumps.store(m_decoder->jumps, std::memory_order_relaxed);
			m_published.store(published, std::memory_order_release);
		}
		return static_cast<uint32>(total);
	}

	void AudioStream::requestLoopExit() noexcept
	{
		m_decoder->exitRequested.store(true, std::memory_order_release);
	}

	bool AudioStream::seekFrame(const uint64 sourceFrame) noexcept
	{
		if (m_reserved || m_attached || (status() == AudioReadStatus::Error))
		{
			return false;
		}
		if (not canSeek(sourceFrame))
		{
			return false;
		}

		m_seek.store(NoSeek, std::memory_order_relaxed);
		m_decoder->exitRequested.store(false, std::memory_order_relaxed);
		if (resetDecoder(sourceFrame, sourceFrame) == SeekResult::Complete)
		{
			m_resumeFraction = 0;
			return true;
		}
		auto published = m_published.load(std::memory_order_relaxed);
		published.status = AudioReadStatus::Error;
		m_published.store(published, std::memory_order_release);
		return false;
	}

	AudioStream::SeekResult AudioStream::resetDecoder(const uint64 sourceFrame, const uint64 maxSkip) noexcept
	{
		try
		{
			const auto result = m_decoder->seek(sourceFrame, maxSkip);
			if (result == SeekResult::Complete)
			{
				m_position.store(0, std::memory_order_relaxed);
				m_underruns.store(0, std::memory_order_relaxed);
				m_published.store({}, std::memory_order_release);
			}
			return result;
		}
		catch (...)
		{
			// シーク途中の例外でも入力位置は既に変わっている可能性がある。
			return SeekResult::Failed;
		}
	}

	AudioStream::ReadBuffer AudioStream::readBuffer() const noexcept
	{
		const auto published = m_published.load(std::memory_order_acquire);
		const uint64 position = m_position.load(std::memory_order_relaxed);
		const size_t read = (position % m_size);
		const size_t ready = available(read, published.write);
		const size_t first = Min(ready, (m_size - read));
		return{ position, published.status, { (m_buffer.get() + read), first }, { m_buffer.get(), (ready - first) } };
	}

	void AudioStream::consume(const ReadBuffer& buffer, const size_t frames) noexcept
	{
		if (frames)
		{
			m_position.store((buffer.position + frames), std::memory_order_release);
		}
	}

	void AudioStream::countUnderrun(const uint32 frames) noexcept
	{
		m_underruns.fetch_add(frames, std::memory_order_relaxed);
	}
}
