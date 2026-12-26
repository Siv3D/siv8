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

# include <algorithm>
# include <cmath>
# include <functional>
# include <memory>
# include <stdexcept>
# include <Siv3D/WaveProcessing.hpp>
# include <Siv3D/Error.hpp>
# include <Siv3D/Utility.hpp>
# include <ThirdParty/r8brain-free-src/CDSPResampler.h>

namespace s3d::WaveProcessing
{
	namespace
	{
		[[nodiscard]]
		size_t ResampledSize(const WaveView src, const uint32 newSampleRate, const size_t maxFrames)
		{
			// 秒数と余りに分けて、長い波形でも整数の積があふれないようにする。
			const uint32 rate = src.sampleRate();
			const size_t seconds = (src.size() / rate);
			const uint64 numerator = (static_cast<uint64>(src.size() % rate) * newSampleRate);
			const size_t fraction = static_cast<size_t>((numerator + rate / 2) / rate);
			if (seconds > ((maxFrames - fraction) / newSampleRate))
			{
				throw std::length_error{ "WaveProcessing::Resample(): output is too large." };
			}

			return Max(size_t{ 1 }, ((seconds * newSampleRate) + fraction));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	MeasureLevels, NormalizePeak
	//
	////////////////////////////////////////////////////////////////

	WaveLevels MeasureLevels(const WaveView src) noexcept
	{
		if (src.empty())
		{
			return{};
		}

		double peak = 0.0;
		double squares = 0.0;
		double absolute = 0.0;
		for (const auto frame : src)
		{
			const double left = std::abs(frame.left);
			const double right = std::abs(frame.right);
			peak = Max(peak, left, right);
			squares += ((left * left) + (right * right));
			absolute += (left + right);
		}

		const double count = (static_cast<double>(src.size()) * 2.0);
		return { peak, std::sqrt(squares / count), (absolute / count) };
	}

	Wave& NormalizePeak(Wave& wave, const double target) noexcept
	{
		float peak = 0.0f;
		for (const auto frame : wave)
		{
			peak = Max(peak, frame.peak());
		}

		if (peak > 0.0f)
		{
			const double scale = (Max(target, 0.0) / peak);
			for (auto& frame : wave)
			{
				frame.left = static_cast<float>(frame.left * scale);
				frame.right = static_cast<float>(frame.right * scale);
			}
		}
		return wave;
	}

	////////////////////////////////////////////////////////////////
	//
	//	NonSilentRange, Trimmed
	//
	////////////////////////////////////////////////////////////////

	Optional<WaveRange> NonSilentRange(const WaveView src, const double threshold, const Duration padding) noexcept
	{
		const double limit = Max(threshold, 0.0);
		size_t first = 0;
		while ((first < src.size()) && (src[first].peak() <= limit))
		{
			++first;
		}

		if (first == src.size())
		{
			return none;
		}

		size_t last = src.size();
		while (src[last - 1].peak() <= limit)
		{
			--last;
		}

		const size_t margin = src.sampleIndex(padding);
		return WaveRange{ (first - Min(first, margin)), (last + Min((src.size() - last), margin)) };
	}

	Wave Trimmed(const WaveView src, const double threshold, const Duration padding)
	{
		Wave dst;
		Trimmed(src, dst, threshold, padding);
		return dst;
	}

	void Trimmed(const WaveView src, Wave& dst, const double threshold, const Duration padding)
	{
		const auto range = NonSilentRange(src, threshold, padding).value_or(WaveRange{});
		src.subview(range.begin, (range.end - range.begin)).copyTo(dst);
	}

	////////////////////////////////////////////////////////////////
	//
	//	Mix
	//
	////////////////////////////////////////////////////////////////

	Wave& Mix(const WaveView src, Wave& dst, const size_t frame, const double gain)
	{
		if (src.sampleRate() != dst.sampleRate())
		{
			throw Error{ U"WaveProcessing::Mix(): sample rates must match." };
		}

		if (src.empty() || (frame >= dst.size()))
		{
			return dst;
		}

		const size_t count = Min(src.size(), (dst.size() - frame));
		const auto* input = src.data();
		auto* output = (dst.data() + frame);
		const float weight = static_cast<float>(gain);

		// 未処理の入力に書き込んでしまうときだけ、末尾から加算する。
		const auto less = std::less<const StereoSampleFloat32*>{};
		if (less(input, output) && less(output, (input + count)))
		{
			for (size_t i = count; i > 0; --i)
			{
				output[i - 1] += (input[i - 1] * weight);
			}
		}
		else
		{
			for (size_t i = 0; i < count; ++i)
			{
				output[i] += (input[i] * weight);
			}
		}
		return dst;
	}

	Wave& Mix(const WaveView src, Wave& dst, const Duration offset, const double gain)
	{
		return Mix(src, dst, dst.sampleIndex(offset), gain);
	}

	////////////////////////////////////////////////////////////////
	//
	//	ComputePeaks, ComputeEnvelope
	//
	////////////////////////////////////////////////////////////////

	Array<WavePeak> ComputePeaks(const WaveView src, const size_t columns)
	{
		Array<WavePeak> dst;
		ComputePeaks(src, dst, columns);
		return dst;
	}

	void ComputePeaks(const WaveView src, Array<WavePeak>& dst, const size_t columns)
	{
		const size_t count = Min(src.size(), columns);
		dst.resize(count);
		if (count == 0)
		{
			return;
		}

		// 列境界 floor(i * size / count) を乗算のオーバーフローなしで求める。
		const size_t width = (src.size() / count);
		const size_t extra = (src.size() % count);
		size_t remainder = 0;
		size_t pos = 0;
		for (auto& column : dst)
		{
			size_t end = (pos + width);
			remainder += extra;
			if (count <= remainder)
			{
				++end;
				remainder -= count;
			}

			WavePeak peak{ src[pos], src[pos] };
			for (++pos; pos < end; ++pos)
			{
				const auto frame = src[pos];
				peak.min.left = Min(peak.min.left, frame.left);
				peak.max.left = Max(peak.max.left, frame.left);
				peak.min.right = Min(peak.min.right, frame.right);
				peak.max.right = Max(peak.max.right, frame.right);
			}
			column = peak;
		}
	}

	Array<WaveLevels> ComputeEnvelope(const WaveView src, const Duration interval)
	{
		Array<WaveLevels> dst;
		ComputeEnvelope(src, dst, interval);
		return dst;
	}

	void ComputeEnvelope(const WaveView src, Array<WaveLevels>& dst, const Duration interval)
	{
		if (not (interval.count() > 0.0))
		{
			throw Error{ U"WaveProcessing::ComputeEnvelope(): interval must be positive." };
		}

		const Duration step = Max(interval, Duration{ 1.0 / src.sampleRate() });
		dst.clear();
		dst.reserve(static_cast<size_t>(std::ceil(src.duration() / step)));

		// 1 区間が整数フレームにならない場合も、各時刻を先頭から数えて丸める。
		size_t first = 0;
		for (size_t i = 1; first < src.size(); ++i)
		{
			const size_t last = Max((first + 1), src.sampleIndex(step * static_cast<double>(i)));
			dst.push_back(MeasureLevels(src.subview(first, (last - first))));
			first = last;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Resample
	//
	////////////////////////////////////////////////////////////////

	Wave Resample(const WaveView src, const uint32 newSampleRate)
	{
		Wave dst;
		Resample(src, dst, newSampleRate);
		return dst;
	}

	Wave Resample(const Wave& src, const uint32 newSampleRate)
	{
		return Resample(WaveView{ src }, newSampleRate);
	}

	Wave Resample(Wave&& src, const uint32 newSampleRate)
	{
		if (src.sampleRate() == newSampleRate)
		{
			return std::move(src);
		}
		return Resample(WaveView{ src }, newSampleRate);
	}

	void Resample(const WaveView src, Wave& dst, const uint32 newSampleRate)
	{
		if (not InRange(newSampleRate, Wave::MinSampleRate, Wave::MaxSampleRate))
		{
			throw Error{ U"WaveProcessing::Resample(): newSampleRate is out of range." };
		}

		if (src.empty())
		{
			dst.clear();
			dst.setSampleRate(newSampleRate);
			return;
		}

		if (src.sampleRate() == newSampleRate)
		{
			src.copyTo(dst);
			return;
		}

		const auto less = std::less<const StereoSampleFloat32*>{};
		if ((not dst.empty()) && (not less(src.data(), dst.data())) && less(src.data(), (dst.data() + dst.size())))
		{
			dst = Resample(src, newSampleRate);
			return;
		}

		const size_t frames = ResampledSize(src, newSampleRate, dst.asArray().max_size());
		// アップサンプリングのときは出力側の作業バッファも小さく保つ。
		constexpr size_t MaxBlock = 8192;
		const size_t block = Min(MaxBlock, ((MaxBlock * src.sampleRate()) / newSampleRate));
		const int32 blockSize = static_cast<int32>(block);
		r8b::CDSPResampler24 left(src.sampleRate(), newSampleRate, blockSize);
		r8b::CDSPResampler24 right(src.sampleRate(), newSampleRate, blockSize);
		const auto input = std::make_unique_for_overwrite<double[]>(block * 2);
		double* leftIn = input.get();
		double* rightIn = (leftIn + block);

		dst.resize(frames);
		dst.setSampleRate(newSampleRate);
		size_t read = 0;
		size_t written = 0;
		while (written < frames)
		{
			const size_t count = Min(block, (src.size() - read));
			for (size_t i = 0; i < count; ++i)
			{
				leftIn[i] = src[read + i].left;
				rightIn[i] = src[read + i].right;
			}
			read += count;

			// 入力の末尾以降も必要な出力が得られるまで無音を送り、フィルタの遅延分を回収する。
			std::fill(leftIn + count, leftIn + block, 0.0);
			std::fill(rightIn + count, rightIn + block, 0.0);
			double* leftOut = nullptr;
			double* rightOut = nullptr;
			const int32 produced = left.process(leftIn, blockSize, leftOut);
			if (right.process(rightIn, blockSize, rightOut) != produced)
			{
				throw Error{ U"WaveProcessing::Resample(): channel output length mismatch." };
			}

			const size_t n = Min(static_cast<size_t>(produced), (frames - written));
			for (size_t i = 0; i < n; ++i)
			{
				dst[written + i].set(static_cast<float>(leftOut[i]), static_cast<float>(rightOut[i]));
			}
			written += n;
		}
	}
}
