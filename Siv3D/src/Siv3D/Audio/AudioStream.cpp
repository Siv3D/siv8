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
		AudioResampler converter;
		const AudioLoop loop;
		Optional<uint64> remaining;
		bool jumpPending = false;
		std::atomic<bool> exitRequested{ false };

		// 短い区間は最初の折り返し時に原音のまま保存し、周回ごとのシークを省く。
		// 読み取り位置をループ終点に残すので、解除後はそのまま続きを復号できる。
		static constexpr size_t CacheLimit = 4096;
		Array<StereoSampleFloat32> cache;
		size_t cacheOffset = 0;
		AudioReadStatus cacheEnd = AudioReadStatus::Data;

		template <class Reader>
		Decoder(Reader&& input, const Optional<AudioLoop> repeat)
			: reader{ std::move(input) }
			, converter{ std::get<Reader>(reader).info().sampleRate, AudioMixer::SampleRate }
			, loop{ repeat.value_or(AudioLoop{ 0, none, 0 }) }
			, remaining{ loop.repeats }
		{
			if (auto* vorbis = std::get_if<OggVorbisReader>(&reader); vorbis && loop.begin && (remaining != 0))
			{
				vorbis->setLoopStart(loop.begin);
			}
		}

		[[nodiscard]]
		bool seek(const uint64 frame)
		{
			if (not std::visit([&](auto& input) { return input.seekFrame(frame); }, reader))
			{
				return false;
			}

			converter.reset();
			cache.clear();
			cacheOffset = 0;
			jumpPending = false;
			exitRequested.store(false, std::memory_order_relaxed);
			remaining = ((loop.end && (*loop.end <= frame)) ? Optional<uint64>{ 0 } : loop.repeats);
			return true;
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
				const uint64 length = (input.positionFrames() - loop.begin);
				if (not input.seekFrame(loop.begin))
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

				const size_t count = (loop.end ? Min<uint64>(dst.size(), (*loop.end - input.positionFrames())) : dst.size());
				auto block = input.readFrames(dst.first(count));
				const uint64 position = input.positionFrames();
				if (block.status == AudioReadStatus::Error)
				{
					return block;
				}
				if (block.status == AudioReadStatus::End)
				{
					// 全長が不明な入力では、範囲外の指定をここで検出する。
					if ((loop.end && (position < *loop.end)) || (loop.begin && (position <= loop.begin)))
					{
						return{ 0, AudioReadStatus::Error };
					}
					if (position == 0)
					{
						return block;
					}
				}

				jumpPending = ((block.status == AudioReadStatus::End) || (loop.end == position));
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
			if ((not input) || (loop && (not loop->isValid(input->info().frameCount))))
			{
				return{};
			}

			auto decoder = std::make_unique<Decoder>(std::move(*input), loop);
			return std::shared_ptr<AudioStream>{ new AudioStream{ std::move(decoder), capacity } };
		};

		switch (format)
		{
		case AudioFormat::WAV:
			return create(PCMReader::OpenWAV(std::move(reader)));
		case AudioFormat::AIFF:
			return create(PCMReader::OpenAIFF(std::move(reader)));
		case AudioFormat::OggVorbis:
			return create(OggVorbisReader::Open(std::move(reader)));
		default:
			return{};
		}
	}

	AudioStream::AudioStream(std::unique_ptr<Decoder> decoder, const uint32 capacity)
		: m_decoder{ std::move(decoder) }
		, m_size{ size_t{ capacity } + 1 }
		, m_buffer{ std::make_unique_for_overwrite<StereoSampleFloat32[]>(m_size) } {}

	AudioStream::~AudioStream() = default;

	size_t AudioStream::available(const size_t read, const size_t write) const noexcept
	{
		return ((read <= write) ? (write - read) : (m_size - read + write));
	}

	uint32 AudioStream::bufferedFrames() const noexcept
	{
		const size_t read = (positionFrames() % m_size);
		return static_cast<uint32>(available(read, m_published.load(std::memory_order_relaxed).write));
	}

	uint32 AudioStream::prefetch(const uint32 maxFrames) noexcept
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
		const auto* pcm = std::get_if<PCMReader>(&m_decoder->reader);
		if (pcm && (*pcm->info().frameCount < sourceFrame))
		{
			return false;
		}

		try
		{
			if (m_decoder->seek(sourceFrame))
			{
				m_position.store(0, std::memory_order_relaxed);
				m_underruns.store(0, std::memory_order_relaxed);
				m_published.store({}, std::memory_order_release);
				return true;
			}
		}
		catch (...)
		{
			// シーク途中の例外でも入力位置は既に変わっている可能性がある。
		}

		auto published = m_published.load(std::memory_order_relaxed);
		published.status = AudioReadStatus::Error;
		m_published.store(published, std::memory_order_release);
		return false;
	}

	bool AudioStream::consume(const size_t frames, const FunctionRef<void(std::span<const StereoSampleFloat32>)> mix) noexcept
	{
		const auto published = m_published.load(std::memory_order_acquire);
		const uint64 position = m_position.load(std::memory_order_relaxed);
		const size_t read = (position % m_size);
		const size_t ready = available(read, published.write);
		const size_t count = Min(ready, frames);
		if (count)
		{
			const size_t first = Min(count, (m_size - read));
			mix({ (m_buffer.get() + read), first });
			if (first < count)
			{
				mix({ m_buffer.get(), (count - first) });
			}
			m_position.store((position + count), std::memory_order_release);
		}

		if (published.status != AudioReadStatus::Data)
		{
			return (count == ready);
		}
		if (count < frames)
		{
			m_underruns.fetch_add((frames - count), std::memory_order_relaxed);
		}
		return false;
	}
}
