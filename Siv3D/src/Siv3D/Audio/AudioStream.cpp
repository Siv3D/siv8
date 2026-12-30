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
# include <variant>

namespace s3d::detail
{
	struct AudioStream::Decoder
	{
		std::variant<PCMReader, OggVorbisReader> reader;
		AudioResampler converter;
		bool loop;
		bool rewindPending = false;

		template <class Reader>
		Decoder(Reader&& input, const bool repeat)
			: reader{ std::move(input) }
			, converter{ std::get<Reader>(reader).info().sampleRate, AudioMixer::SampleRate }
			, loop{ repeat } {}

		[[nodiscard]]
		bool seek(const uint64 frame)
		{
			if (auto* pcm = std::get_if<PCMReader>(&reader))
			{
				return pcm->seekFrame(frame);
			}
			return std::get<OggVorbisReader>(reader).rewind();
		}

		[[nodiscard]]
		AudioReadResult readInput(const std::span<StereoSampleFloat32> dst)
		{
			for (;;)
			{
				if (rewindPending)
				{
					if (not seek(0))
					{
						return{ 0, AudioReadStatus::Error };
					}
					rewindPending = false;
				}

				const auto result = std::visit([&](auto& input)
				{
					auto block = input.readFrames(dst);
					// 空の音源はループせず終了する。連続する周回ではフィルタをリセットしない。
					if (loop && (block.status == AudioReadStatus::End) && input.positionFrames())
					{
						rewindPending = true;
						block.status = AudioReadStatus::Data;
					}
					return block;
				}, reader);

				// 最後の PCM の次の読み出しで初めて終端が判明した場合は、先頭から読み直す。
				if (result.frames || (not rewindPending))
				{
					return result;
				}
			}
		}
	};

	std::shared_ptr<AudioStream> AudioStream::Open(std::unique_ptr<IReader> reader, const AudioFormat format,
		const uint32 capacity, const bool loop)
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
					[this](const auto dst) { return m_decoder->readInput(dst); });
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

	bool AudioStream::seekFrame(const uint64 sourceFrame) noexcept
	{
		if (m_reserved || (status() == AudioReadStatus::Error))
		{
			return false;
		}
		const auto* pcm = std::get_if<PCMReader>(&m_decoder->reader);
		if (sourceFrame > (pcm ? *pcm->info().frameCount : 0))
		{
			return false;
		}

		try
		{
			if (m_decoder->seek(sourceFrame))
			{
				m_decoder->converter.reset();
				m_decoder->rewindPending = false;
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
