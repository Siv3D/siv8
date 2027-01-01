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
# include <algorithm>
# include <cmath>
# include <Siv3D/2DShapes.hpp>
# include <Siv3D/AnimatedImage.hpp>
# include <Siv3D/AnimatedImageEncodeError.hpp>
# include <Siv3D/IWriter.hpp>
# include "../FileSystem/AtomicFileWriter.hpp"

namespace s3d::detail::Animation
{
	using Error = AnimatedImageEncodeError;

	[[nodiscard]]
	inline bool ValidDuration(const Duration duration, const double maxSeconds) noexcept
	{
		return ((0.0 <= duration.count()) && (duration.count() <= maxSeconds));
	}

	// 借用した出力先にも、全フレームの検査が終わるまでは書き込まない。
	[[nodiscard]]
	inline bool ValidFrames(const AnimatedImage& animation, const double maxSeconds) noexcept
	{
		if (not animation)
		{
			return false;
		}
		const Size size = animation.frames.front().image.size();
		for (const auto& frame : animation.frames)
		{
			if (not frame.image || (frame.image.size() != size) || not ValidDuration(frame.duration, maxSeconds))
			{
				return false;
			}
		}
		return true;
	}

	// 秒のまま補償加算する。各形式での丸めはその形式の時間単位に変換するときに行う。
	class FrameClock
	{
	public:

		double add(const double seconds) noexcept
		{
			const double increment = (seconds - m_correction);
			const double end = (m_elapsed + increment);
			m_correction = ((end - m_elapsed) - increment);
			m_elapsed = end;
			return end;
		}

		[[nodiscard]] Duration duration() const noexcept { return Duration{ m_elapsed }; }

	private:

		double m_elapsed = 0;
		double m_correction = 0;
	};

	// GIF は 1/100 秒、WebP は 1/1000 秒。各コマではなく終了時刻を丸めてドリフトを防ぐ。
	template <uint32 UnitsPerSecond, uint32 MaxDelay>
	class TickClock
	{
	public:

		[[nodiscard]]
		uint32 add(const Duration duration) noexcept
		{
			const double end = m_clock.add(duration.count());
			const double ticks = (std::round(end * UnitsPerSecond) - static_cast<double>(m_ticks));
			const auto delay = static_cast<uint32>(std::clamp(ticks, 0.0, static_cast<double>(MaxDelay)));
			m_ticks += delay;
			return delay;
		}

		[[nodiscard]]
		Duration duration() const noexcept
		{
			return Duration{ (static_cast<double>(m_ticks) / UnitsPerSecond) };
		}

	private:

		FrameClock m_clock;
		uint64 m_ticks = 0;
	};

	// 上下を確定してから、各行で既知の左右端より外側だけを調べる。
	template <class Predicate>
	[[nodiscard]]
	Rect FrameBounds(const Size size, Predicate include)
	{
		const int32 count = (size.x * size.y);
		int32 first = 0;
		while ((first < count) && not include(first))
		{
			++first;
		}
		if (first == count)
		{
			// 変化のないコマや全透明のコマも 1 画素を描き、枚数と個別の表示時間を保つ。
			return Rect{ 1, 1 };
		}

		int32 last = (count - 1);
		while (not include(last))
		{
			--last;
		}

		const int32 top = (first / size.x);
		const int32 bottom = (last / size.x);
		int32 left = Min((first % size.x), (last % size.x));
		int32 right = Max((first % size.x), (last % size.x));
		for (int32 y = top; y <= bottom; ++y)
		{
			if ((left == 0) && (right == (size.x - 1)))
			{
				break;
			}
			const int32 row = (y * size.x);
			for (int32 x = 0; x < left; ++x)
			{
				if (include(row + x))
				{
					left = x;
					break;
				}
			}
			for (int32 x = (size.x - 1); right < x; --x)
			{
				if (include(row + x))
				{
					right = x;
					break;
				}
			}
		}
		return Rect{ left, top, (right - left + 1), (bottom - top + 1) };
	}

	// 借用した出力先からの例外をコーデックのコールバックに持ち込まない。
	[[nodiscard]]
	inline bool Write(IWriter& writer, const uint8* data, const uint32 length) noexcept
	{
		try
		{
			return (writer.write(data, length) == length);
		}
		catch (...)
		{
			return false;
		}
	}

	[[nodiscard]]
	inline int64 GetPos(const IWriter& writer) noexcept
	{
		try
		{
			return writer.getPos();
		}
		catch (...)
		{
			return -1;
		}
	}

	[[nodiscard]]
	inline bool SetPos(IWriter& writer, const int64 pos) noexcept
	{
		try
		{
			return writer.setPos(pos);
		}
		catch (...)
		{
			return false;
		}
	}

	// ファイルは成功時だけ確定し、借用した IWriter は閉じない。
	// ムーブしても出力先やコールバックのアドレスが変わらないよう逐次出力では Detail 内に置く。
	template <class Sequence>
	class Output
	{
	private:

		AtomicFileWriter m_file;

	public:

		Sequence sequence;
		bool open = false;

		template <class... Args>
		[[nodiscard]]
		Error start(const FilePathView path, IWriter* writer, const Size size, const Args&... args)
		{
			if (not writer)
			{
				if (not m_file.open(path, true))
				{
					return Error::OpenFailed;
				}
				writer = &m_file;
			}
			if (not writer->isOpen())
			{
				return Error::OpenFailed;
			}

			const Error result = sequence.open(*writer, size, args...);
			open = (result == Error::None_);
			return result;
		}

		[[nodiscard]]
		Error finish()
		{
			open = false;
			if (const Error result = sequence.close(); result != Error::None_)
			{
				return result;
			}
			if (m_file.isOpen() && not m_file.commit())
			{
				return Error::WriteFailed;
			}
			return Error::None_;
		}
	};

	template <class Sequence, class... Args>
	[[nodiscard]]
	bool Encode(const AnimatedImage& animation, const FilePathView path, IWriter* writer, const Args&... args)
	{
		Output<Sequence> output;
		const Size size = animation.frames.front().image.size();
		if (output.start(path, writer, size, args...) != Error::None_)
		{
			return false;
		}
		for (const auto& frame : animation.frames)
		{
			if (output.sequence.write(frame.image, frame.duration) != Error::None_)
			{
				return false;
			}
		}
		return (output.finish() == Error::None_);
	}

	// 失敗時は未確定のファイルを破棄し、最初のエラーを次の open / cancel まで保持する。
	template <class Detail, class Operation>
	[[nodiscard]]
	bool Run(std::unique_ptr<Detail>& state, Error& error, Operation operation)
	{
		Error result;
		try
		{
			result = operation();
		}
		catch (const std::bad_alloc&)
		{
			result = Error::OutOfMemory;
		}
		if (result == Error::None_)
		{
			return true;
		}
		if (error == Error::None_)
		{
			error = result;
		}
		state.reset();
		return false;
	}

	template <class Detail, class Options>
	[[nodiscard]]
	bool Open(std::unique_ptr<Detail>& state, Error& error, const FilePathView path, IWriter* writer,
		const Size size, const Options& options, const bool validOptions,
		const Size maxSize = Size{ Image::MaxWidth, Image::MaxHeight })
	{
		state.reset();
		error = Error::None_;
		return Run(state, error, [&]
		{
			if ((size.x <= 0) || (maxSize.x < size.x) || (size.y <= 0) || (maxSize.y < size.y))
			{
				return Error::InvalidSize;
			}
			if (not validOptions)
			{
				return Error::InvalidOptions;
			}
			state = std::make_unique<Detail>();
			return state->start(path, writer, size, options);
		});
	}

	template <class Detail>
	[[nodiscard]]
	bool Write(std::unique_ptr<Detail>& state, Error& error, const ImageView image, const Duration duration)
	{
		return Run(state, error, [&]
		{
			return ((state && state->open) ? state->sequence.write(image, duration) : Error::NotOpen);
		});
	}

	template <class Detail>
	[[nodiscard]]
	bool Close(std::unique_ptr<Detail>& state, Error& error)
	{
		return Run(state, error, [&]
		{
			return ((state && state->open) ? state->finish() : Error::NotOpen);
		});
	}
}
