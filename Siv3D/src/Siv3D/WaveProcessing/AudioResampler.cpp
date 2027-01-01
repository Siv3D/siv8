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

# include "AudioResampler.hpp"
# include <algorithm>
# include <stdexcept>
# include <Siv3D/Error.hpp>
# include <Siv3D/Optional.hpp>
# include <Siv3D/Utility.hpp>
# include <ThirdParty/r8brain-free-src/CDSPResampler.h>

namespace s3d::detail
{
	namespace
	{
		using Frame = StereoSampleFloat32;

		// アップサンプリング時は出力側の作業バッファも小さく保つ。
		constexpr size_t MaxBlock = 8192;

		class StereoFilter
		{
		public:

			StereoFilter(const uint32 from, const uint32 to, const size_t maxInput)
				: m_block{ Min(maxInput, ((MaxBlock * from) / to)) }
				, m_left(from, to, static_cast<int32>(m_block))
				, m_right(from, to, static_cast<int32>(m_block))
				, m_input{ std::make_unique_for_overwrite<double[]>(m_block * 2) } {}

			[[nodiscard]]
			size_t blockSize() const noexcept
			{
				return m_block;
			}

			[[nodiscard]]
			bool hasOutput() const noexcept
			{
				return (m_pending != 0);
			}

			void clear()
			{
				m_left.clear();
				m_right.clear();
				m_pending = 0;
			}

			// 出力は次の process() まで r8brain から借りる。未出力分を使い切ってから呼ぶ。
			void process(const std::span<const Frame> src, const bool final)
			{
				double* const left = m_input.get();
				double* const right = (left + m_block);
				for (size_t i = 0; i < src.size(); ++i)
				{
					left[i] = src[i].left;
					right[i] = src[i].right;
				}

				// 実入力が尽きた後だけ無音を送り、フィルタの遅延分を回収する。
				if (final)
				{
					std::fill(left + src.size(), left + m_block, 0.0);
					std::fill(right + src.size(), right + m_block, 0.0);
				}

				const int32 count = static_cast<int32>(final ? m_block : src.size());
				const int32 produced = m_left.process(left, count, m_leftOut);
				if (m_right.process(right, count, m_rightOut) != produced)
				{
					throw Error{ U"WaveProcessing::Resample(): channel output length mismatch." };
				}
				m_pending = static_cast<size_t>(produced);
			}

			size_t copyTo(const std::span<Frame> dst) noexcept
			{
				const size_t count = Min(dst.size(), m_pending);
				for (size_t i = 0; i < count; ++i)
				{
					dst[i].set(static_cast<float>(m_leftOut[i]), static_cast<float>(m_rightOut[i]));
				}
				m_leftOut += count;
				m_rightOut += count;
				m_pending -= count;
				return count;
			}

		private:

			size_t m_block;
			r8b::CDSPResampler24 m_left, m_right;
			std::unique_ptr<double[]> m_input;
			double* m_leftOut = nullptr;
			double* m_rightOut = nullptr;
			size_t m_pending = 0;
		};

		// 空でない入力先に対して進捗のない Data は、読み出しを繰り返さずエラーにする。
		[[nodiscard]]
		AudioReadResult ReadInput(const std::span<Frame> dst, const AudioResampler::ReadFunction read)
		{
			const auto result = read(dst);
			if ((result.frames > dst.size()) || ((result.status == AudioReadStatus::Data) && (result.frames == 0)))
			{
				return{ 0, AudioReadStatus::Error };
			}
			return result;
		}
	}

	uint64 ResampledFrameCount(const uint64 frames, const uint32 from, const uint32 to, const uint64 maxFrames)
	{
		if (frames == 0)
		{
			return 0;
		}

		// 秒数と余りに分けて、長い波形でも整数の積があふれないようにする。
		const uint64 seconds = (frames / from);
		const uint64 fraction = (((frames % from) * to + from / 2) / from);
		if ((maxFrames == 0) || (maxFrames < fraction) || (seconds > ((maxFrames - fraction) / to)))
		{
			throw std::length_error{ "WaveProcessing::Resample(): output is too large." };
		}

		return Max(uint64{ 1 }, ((seconds * to) + fraction));
	}

	void ResampleWave(const WaveView src, Wave& dst, const uint32 newSampleRate)
	{
		const uint64 frames = ResampledFrameCount(src.size(), src.sampleRate(), newSampleRate, dst.asArray().max_size());
		StereoFilter filter{ src.sampleRate(), newSampleRate, MaxBlock };

		dst.resize(static_cast<size_t>(frames));
		dst.setSampleRate(newSampleRate);
		size_t read = 0;
		size_t written = 0;
		while (written < frames)
		{
			const size_t count = Min(filter.blockSize(), (src.size() - read));
			filter.process({ (src.data() + read), count }, ((read + count) == src.size()));
			read += count;
			written += filter.copyTo(dst.subspan(written));
		}
	}

	struct AudioResampler::State
	{
		// 逐次復号では 1 回に要求する入力を抑える。最初の出力までに複数回の入力が必要な場合がある。
		static constexpr size_t MaxInput = 1024;

		uint32 sourceRate;
		uint32 outputRate;
		StereoFilter filter;
		std::unique_ptr<Frame[]> input;
		uint64 inputFrames = 0;
		Optional<uint64> remaining;

		State(const uint32 from, const uint32 to)
			: sourceRate{ from }
			, outputRate{ to }
			, filter{ from, to, MaxInput }
			, input{ std::make_unique_for_overwrite<Frame[]>(filter.blockSize()) } {}

		// 入力が終わった時点で初めて、出力すべき残りのフレーム数が確定する。
		[[nodiscard]]
		AudioReadResult readSome(const std::span<Frame> dst, const ReadFunction read, const uint64 position)
		{
			while (not filter.hasOutput())
			{
				size_t count = 0;
				if (not remaining)
				{
					const auto result = ReadInput({ input.get(), filter.blockSize() }, read);
					if (result.status == AudioReadStatus::Error)
					{
						return result;
					}

					count = result.frames;
					inputFrames += count;
					if (result.status == AudioReadStatus::End)
					{
						const uint64 total = ResampledFrameCount(inputFrames, sourceRate, outputRate);
						if (total <= position)
						{
							return{ 0, AudioReadStatus::End };
						}
						remaining = (total - position);
					}
				}

				filter.process({ input.get(), count }, remaining.has_value());
			}

			if (not remaining)
			{
				return{ filter.copyTo(dst), AudioReadStatus::Data };
			}

			const size_t count = filter.copyTo(dst.first(static_cast<size_t>(Min<uint64>(*remaining, dst.size()))));
			*remaining -= count;
			return{ count, ((*remaining == 0) ? AudioReadStatus::End : AudioReadStatus::Data) };
		}
	};

	AudioResampler::AudioResampler(const uint32 sourceRate, const uint32 outputRate)
	{
		if ((not InRange(sourceRate, Wave::MinSampleRate, Wave::MaxSampleRate))
			|| (not InRange(outputRate, Wave::MinSampleRate, Wave::MaxSampleRate)))
		{
			throw Error{ U"AudioResampler: sample rate is out of range." };
		}

		if (sourceRate != outputRate)
		{
			m_state = std::make_unique<State>(sourceRate, outputRate);
		}
	}

	AudioResampler::AudioResampler(AudioResampler&&) noexcept = default;

	AudioResampler& AudioResampler::operator =(AudioResampler&&) noexcept = default;

	AudioResampler::~AudioResampler() = default;

	AudioReadResult AudioResampler::readFrames(const std::span<Frame> dst, const ReadFunction read)
	{
		size_t written = 0;
		while ((written < dst.size()) && (m_status == AudioReadStatus::Data))
		{
			const auto output = dst.subspan(written);
			const auto result = (m_state ? m_state->readSome(output, read, (m_position + written)) : ReadInput(output, read));
			m_status = result.status;
			if (m_status == AudioReadStatus::Error)
			{
				return{ 0, m_status };
			}
			written += result.frames;
		}

		m_position += written;
		return{ written, m_status };
	}

	void AudioResampler::reset()
	{
		if (m_state)
		{
			m_state->filter.clear();
			m_state->inputFrames = 0;
			m_state->remaining.reset();
		}

		m_position = 0;
		m_status = AudioReadStatus::Data;
	}
}
