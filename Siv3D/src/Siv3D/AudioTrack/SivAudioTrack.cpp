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

# include <Siv3D/AudioTrack.hpp>
# include <Siv3D/AudioDecoder.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/MemoryReader.hpp>
# include <Siv3D/Audio/AudioPlaybackSystem.hpp>
# include <Siv3D/Audio/AudioStream.hpp>
# include <Siv3D/Audio/IAudio.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	struct AudioTrack::AudioTrackDetail
	{
		detail::AudioTrackPlayer player;
		bool streaming;

		[[nodiscard]]
		static AudioTrack Make(detail::AudioTrackPlayer source, const bool useStreaming)
		{
			AudioTrack result;
			if (source.sourceFrameCount())
			{
				result.pImpl = std::make_shared<AudioTrackDetail>(std::move(source), useStreaming);
			}
			return result;
		}
	};

	namespace detail
	{
		AudioTrack AudioPlaybackSystem::makeTrack(std::shared_ptr<const Wave> wave)
		{
			return AudioTrack::AudioTrackDetail::Make(AudioTrackPlayer{ *this, std::move(wave) }, false);
		}

		AudioTrack AudioPlaybackSystem::makeTrack(std::shared_ptr<AudioStream> stream)
		{
			return AudioTrack::AudioTrackDetail::Make(AudioTrackPlayer{ *this, std::move(stream) }, true);
		}
	}

	const detail::AudioTrackPlayer& AudioTrack::player() const noexcept
	{
		static const detail::AudioTrackPlayer Empty;
		return (pImpl ? pImpl->player : Empty);
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	AudioTrack::AudioTrack(const FilePathView path, const AudioFormat format)
		: AudioTrack{ Wave{ path, format } } {}

	AudioTrack::AudioTrack(std::unique_ptr<IReader> reader, const AudioFormat format)
		: AudioTrack{ Wave{ std::move(reader), format } } {}

	AudioTrack::AudioTrack(const WaveView wave)
		: AudioTrack{ wave.cloned() } {}

	AudioTrack::AudioTrack(Wave&& wave)
	{
		if (wave && Siv3DEngine::isAvailable())
		{
			*this = SIV3D_ENGINE(Audio)->playback().makeTrack(std::make_shared<const Wave>(std::move(wave)));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	Stream
	//
	////////////////////////////////////////////////////////////////

	AudioTrack AudioTrack::Stream(const FilePathView path, const AudioFormat format)
	{
		return OpenStream(std::make_unique<BinaryFileReader>(path), format);
	}

	AudioTrack AudioTrack::Stream(Blob data, const AudioFormat format)
	{
		return OpenStream(std::make_unique<MemoryReader>(std::move(data)), format);
	}

	AudioTrack AudioTrack::OpenStream(std::unique_ptr<IReader> reader, AudioFormat format)
	{
		if ((not Siv3DEngine::isAvailable()) || (not reader->isOpen()))
		{
			return{};
		}

		if (format == AudioFormat::Unspecified)
		{
			format = AudioDecoder::GetAudioFormat(*reader);
		}
		return SIV3D_ENGINE(Audio)->playback().makeTrack(detail::AudioStream::Open(std::move(reader), format));
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty, operator bool, release, isStreaming
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::isEmpty() const noexcept
	{
		return (not pImpl);
	}

	AudioTrack::operator bool() const noexcept
	{
		return (not isEmpty());
	}

	void AudioTrack::release() noexcept
	{
		pImpl.reset();
	}

	bool AudioTrack::isStreaming() const noexcept
	{
		return (pImpl && pImpl->streaming);
	}

	////////////////////////////////////////////////////////////////
	//
	//	sampleRate, frameCount, duration
	//
	////////////////////////////////////////////////////////////////

	uint32 AudioTrack::sampleRate() const noexcept
	{
		return player().sourceSampleRate();
	}

	uint64 AudioTrack::frameCount() const noexcept
	{
		return player().sourceFrameCount();
	}

	Duration AudioTrack::duration() const noexcept
	{
		return player().duration();
	}

	////////////////////////////////////////////////////////////////
	//
	//	prepare, play, pause, stop, restart
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::prepare() const&
	{
		return player().prepare();
	}

	bool AudioTrack::play() const&
	{
		return player().play();
	}

	bool AudioTrack::pause() const noexcept
	{
		return player().pause();
	}

	bool AudioTrack::stop() const noexcept
	{
		return player().stop();
	}

	bool AudioTrack::restart() const&
	{
		return player().restart();
	}

	////////////////////////////////////////////////////////////////
	//
	//	isReady, state, isPlaying, isPaused
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::isReady() const
	{
		return player().isReady();
	}

	AudioTrack::State AudioTrack::state() const noexcept
	{
		return player().state();
	}

	bool AudioTrack::isPlaying() const noexcept
	{
		return player().isPlaying();
	}

	bool AudioTrack::isPaused() const noexcept
	{
		return player().isPaused();
	}

	////////////////////////////////////////////////////////////////
	//
	//	positionFrames, position, elapsed, seekFrame, seek
	//
	////////////////////////////////////////////////////////////////

	uint64 AudioTrack::positionFrames() const noexcept
	{
		return player().sourcePositionFrames();
	}

	Duration AudioTrack::position() const noexcept
	{
		return player().position();
	}

	Duration AudioTrack::elapsed() const noexcept
	{
		return player().elapsed();
	}

	bool AudioTrack::seekFrame(const uint64 frame) const
	{
		return player().seekFrame(frame);
	}

	bool AudioTrack::seek(const Duration time) const
	{
		return player().seek(time);
	}

	////////////////////////////////////////////////////////////////
	//
	//	setLoop, setLoopFrames, getLoopFrames, exitLoop
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::setWholeLoop(const bool enabled) const noexcept
	{
		return player().setLoop(enabled ? Optional<detail::AudioLoop>{ detail::AudioLoop{} } : none);
	}

	bool AudioTrack::setLoop(const Duration begin, const Optional<Duration> end, const Optional<uint64> repeats) const noexcept
	{
		return player().setLoop(begin, end, repeats);
	}

	bool AudioTrack::setLoopFrames(const uint64 begin, const Optional<uint64> end, const Optional<uint64> repeats) const noexcept
	{
		return player().setLoop(detail::AudioLoop{ begin, end, repeats });
	}

	Optional<AudioTrack::Loop> AudioTrack::getLoopFrames() const noexcept
	{
		if (const auto loop = player().loop())
		{
			return Loop{ loop->begin, loop->end.value_or(frameCount()), loop->repeats };
		}
		return none;
	}

	bool AudioTrack::exitLoop() const noexcept
	{
		return player().exitLoop();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setOptions, getOptions, setVolume, getVolume, setPan, getPan, setSpeed, getSpeed
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::setOptions(const Options& options) const noexcept
	{
		return player().setOptions(options);
	}

	AudioTrack::Options AudioTrack::getOptions() const noexcept
	{
		return player().getOptions();
	}

	bool AudioTrack::setVolume(const double volume) const noexcept
	{
		auto options = getOptions();
		options.volume = volume;
		return setOptions(options);
	}

	double AudioTrack::getVolume() const noexcept
	{
		return getOptions().volume;
	}

	bool AudioTrack::setPan(const double pan) const noexcept
	{
		auto options = getOptions();
		options.pan = pan;
		return setOptions(options);
	}

	double AudioTrack::getPan() const noexcept
	{
		return getOptions().pan;
	}

	bool AudioTrack::setSpeed(const double speed) const noexcept
	{
		auto options = getOptions();
		options.speed = speed;
		return setOptions(options);
	}

	double AudioTrack::getSpeed() const noexcept
	{
		return getOptions().speed;
	}
}
