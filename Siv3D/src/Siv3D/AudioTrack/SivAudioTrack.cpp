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
# include <Siv3D/AudioTrackGroup.hpp>
# include <Siv3D/BinaryFileReader.hpp>
# include <Siv3D/MemoryReader.hpp>
# include <Siv3D/Audio/AudioPlaybackSystem.hpp>
# include <Siv3D/Audio/AudioStream.hpp>
# include <Siv3D/Audio/IAudio.hpp>
# include <Siv3D/AudioDecoder/IAudioDecoder.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	struct AudioTrack::AudioTrackDetail
	{
		detail::AudioTrackPlayer player;
		// 常駐 Wave でも 48 kHz 以外は原音でループしてから連続変換するため内部で AudioStream を使う。
		// isStreaming() には構築時に選んだ読み込み方法を返す。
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
		return OpenStream(std::make_unique<BinaryFileReader>(path), path, format);
	}

	AudioTrack AudioTrack::Stream(Blob data, const AudioFormat format)
	{
		return OpenStream(std::make_unique<MemoryReader>(std::move(data)), {}, format);
	}

	AudioTrack AudioTrack::OpenStream(std::unique_ptr<IReader> reader, const FilePathView pathHint, AudioFormat format)
	{
		if ((not Siv3DEngine::isAvailable()) || (not reader->isOpen()))
		{
			return{};
		}

		if (format == AudioFormat::Unspecified)
		{
			format = SIV3D_ENGINE(AudioDecoder)->getAudioFormat(*reader, pathHint, {});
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

	bool AudioTrack::play(const Duration fadeIn) const&
	{
		return player().play(fadeIn);
	}

	bool AudioTrack::pause() const noexcept
	{
		return player().pause();
	}

	bool AudioTrack::pause(const Duration fadeOut) const noexcept
	{
		return player().pause(fadeOut);
	}

	bool AudioTrack::stop() const noexcept
	{
		return player().stop();
	}

	bool AudioTrack::stop(const Duration fadeOut) const noexcept
	{
		return player().stop(fadeOut);
	}

	bool AudioTrack::restart() const&
	{
		return player().restart();
	}

	bool AudioTrack::restart(const Duration fadeIn) const&
	{
		return player().restart(fadeIn);
	}

	////////////////////////////////////////////////////////////////
	//
	//	crossfadeTo
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::crossfadeTo(const AudioTrack& next, const Duration duration, const AudioFadeCurve curve) const&
	{
		return player().crossfadeTo(next.player(), duration, curve);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isReady, state, isPlaying, isPaused, isFading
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

	bool AudioTrack::isFading() const noexcept
	{
		return player().isFading();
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
		return player().setVolume(volume, Duration{});
	}

	bool AudioTrack::setVolume(const double volume, const Duration fadeTime) const noexcept
	{
		return player().setVolume(volume, fadeTime);
	}

	double AudioTrack::getVolume() const noexcept
	{
		return getOptions().volume;
	}

	bool AudioTrack::setPan(const double pan) const noexcept
	{
		return player().setPan(pan);
	}

	double AudioTrack::getPan() const noexcept
	{
		return getOptions().pan;
	}

	bool AudioTrack::setSpeed(const double speed) const noexcept
	{
		return player().setSpeed(speed);
	}

	double AudioTrack::getSpeed() const noexcept
	{
		return getOptions().speed;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setBus, getBus
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrack::setBus(const AudioBus bus) const noexcept
	{
		return player().setBus(bus);
	}

	AudioBus AudioTrack::getBus() const noexcept
	{
		return player().getBus();
	}

	////////////////////////////////////////////////////////////////
	//
	//	AudioTrackGroup
	//
	////////////////////////////////////////////////////////////////

	struct AudioTrackGroup::AudioTrackGroupDetail
	{
		detail::AudioTrackPlayer::Group group;

		explicit AudioTrackGroupDetail(Array<detail::AudioTrackPlayer>&& players)
			: group{ std::move(players) } {}
	};

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	AudioTrackGroup::AudioTrackGroup(const std::initializer_list<AudioTrack> tracks)
	{
		Array<detail::AudioTrackPlayer> players;
		players.reserve(tracks.size());
		for (const auto& track : tracks)
		{
			players.push_back(track.player());
		}
		auto data = std::make_shared<AudioTrackGroupDetail>(std::move(players));
		if (data->group)
		{
			pImpl = std::move(data);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty, operator bool, release
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrackGroup::isEmpty() const noexcept
	{
		return (not pImpl);
	}

	AudioTrackGroup::operator bool() const noexcept
	{
		return (not isEmpty());
	}

	void AudioTrackGroup::release() noexcept
	{
		pImpl.reset();
	}

	////////////////////////////////////////////////////////////////
	//
	//	prepare, play, pause, stop, restart
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrackGroup::prepare() const&
	{
		return (pImpl && pImpl->group.prepare());
	}

	bool AudioTrackGroup::play(const Duration fadeIn) const&
	{
		return (pImpl && pImpl->group.play(fadeIn));
	}

	bool AudioTrackGroup::play(const AudioTrack& initial, const Duration fadeIn) const&
	{
		return (pImpl && pImpl->group.play(initial.player(), fadeIn));
	}

	bool AudioTrackGroup::pause(const Duration fadeOut) const
	{
		return (pImpl && pImpl->group.pause(fadeOut));
	}

	bool AudioTrackGroup::stop(const Duration fadeOut) const
	{
		return (pImpl && pImpl->group.stop(fadeOut));
	}

	bool AudioTrackGroup::restart(const Duration fadeIn) const&
	{
		return (pImpl && pImpl->group.restart(fadeIn));
	}

	////////////////////////////////////////////////////////////////
	//
	//	crossfadeTo
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrackGroup::crossfadeTo(const AudioTrack& next, const Duration duration, const AudioFadeCurve curve) const
	{
		return (pImpl && pImpl->group.crossfadeTo(next.player(), duration, curve));
	}

	////////////////////////////////////////////////////////////////
	//
	//	isReady, state, isPlaying, isPaused, isFading
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrackGroup::isReady() const
	{
		return (pImpl && pImpl->group.isReady());
	}

	AudioTrackGroup::State AudioTrackGroup::state() const noexcept
	{
		return (pImpl ? pImpl->group.state() : State::Stopped);
	}

	bool AudioTrackGroup::isPlaying() const noexcept
	{
		return (pImpl && pImpl->group.isPlaying());
	}

	bool AudioTrackGroup::isPaused() const noexcept
	{
		return (pImpl && pImpl->group.isPaused());
	}

	bool AudioTrackGroup::isFading() const noexcept
	{
		return (pImpl && pImpl->group.isFading());
	}

	////////////////////////////////////////////////////////////////
	//
	//	position, elapsed, seek
	//
	////////////////////////////////////////////////////////////////

	Duration AudioTrackGroup::position() const noexcept
	{
		return (pImpl ? pImpl->group.position() : Duration{});
	}

	Duration AudioTrackGroup::elapsed() const noexcept
	{
		return (pImpl ? pImpl->group.elapsed() : Duration{});
	}

	bool AudioTrackGroup::seek(const Duration time) const
	{
		return (pImpl && pImpl->group.seek(time));
	}

	////////////////////////////////////////////////////////////////
	//
	//	setVolume, getVolume, setSpeed, getSpeed
	//
	////////////////////////////////////////////////////////////////

	bool AudioTrackGroup::setVolume(const double volume) const
	{
		return (pImpl && pImpl->group.setVolume(volume));
	}

	double AudioTrackGroup::getVolume() const noexcept
	{
		return (pImpl ? pImpl->group.getVolume() : 0.0);
	}

	bool AudioTrackGroup::setSpeed(const double speed) const
	{
		return (pImpl && pImpl->group.setSpeed(speed));
	}

	double AudioTrackGroup::getSpeed() const noexcept
	{
		return (pImpl ? pImpl->group.getSpeed() : 1.0);
	}
}
