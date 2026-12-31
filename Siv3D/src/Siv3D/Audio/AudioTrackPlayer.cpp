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

# include "AudioTrackPlayer.hpp"
# include "AudioPlaybackSystem.hpp"
# include "AudioStream.hpp"
# include <Siv3D/detail/WaveTime.hpp>

namespace s3d::detail
{
	// ゲーム側だけで共有する。出力システムの終了後に残ったハンドルは無効になる。
	struct AudioTrackPlayer::Context
	{
		AudioPlaybackSystem& system;
		Array<Detail*> waiting; // 登録解除または再スタートの受理を待つ間だけ登録する。
	};

	struct AudioTrackPlayer::Detail
	{
		using Control = AudioMixer::TrackControl;
		using Mode = Control::Mode;
		using VoiceState = AudioMixer::VoiceState;
		using Readiness = AudioPlaybackSystem::Readiness;

		enum class Wait : uint8 { None, Release, Restart };

		std::weak_ptr<Context> context;
		AudioPlayback::Track track;
		AudioPlaybackOptions options; // ゲーム側で最後に受理した double の値
		// 公開ハンドルの寿命とは独立に、合成が終了するまで再生枠も control を保持する。
		std::shared_ptr<Control> control = std::make_shared<Control>();
		Control::Request desired;
		Optional<AudioPlayback::VoiceID> voice;
		State intent = State::Stopped; // 合成側に未反映の操作も含む、ゲーム側の希望
		uint64 startFrame = 0;
		Optional<AudioLoop> streamLoop;
		bool loopChanged = false;
		bool exitOnStart = false;
		bool prepared = false; // 再生前の先読みを要求済み。補充の完了は別途確認する
		bool rewind = false; // 次の登録時に停止前の未再生 PCM を破棄する
		Wait wait = Wait::None;

		Detail(const std::shared_ptr<Context>& owner, AudioPlayback::Track source)
			: context{ owner }
			, track{ std::move(source) }
		{
			control->startupFrames = owner->system.m_config.startupFrames;
			if (track.stream)
			{
				streamLoop = track.stream->loop();
			}
		}

		~Detail()
		{
			stop();
		}

		void stop() noexcept
		{
			desired.mode = Mode::Stop;
			control->requests.publish(desired);
			if (const auto owner = context.lock())
			{
				if (wait != Wait::None)
				{
					owner->waiting.erase_all(this);
				}
				if (prepared)
				{
					(void)owner->system.cancelPreparation(*track.stream);
				}
			}
			intent = State::Stopped;
			startFrame = 0;
			exitOnStart = false;
			rewind = (rewind || prepared);
			prepared = false;
			wait = Wait::None;
		}

		[[nodiscard]]
		bool pending() const noexcept
		{
			if (wait != Wait::Restart)
			{
				return (wait == Wait::Release);
			}
			return (control->confirmedSeek.load(std::memory_order_acquire) < desired.restartSerial);
		}

		void watch(Context& owner, const Wait reason)
		{
			if (wait == Wait::None)
			{
				owner.waiting.push_back(this);
			}
			wait = reason;
		}

		void setPaused(const bool paused) noexcept
		{
			intent = (paused ? State::Paused : State::Starting);
			if (wait == Wait::Release)
			{
				return;
			}
			desired.mode = (paused ? Mode::Pause : Mode::Play);
			control->requests.publish(desired);
		}

		void moveTo(const uint64 frame, const bool restart) noexcept
		{
			if (restart)
			{
				intent = State::Starting;
			}
			if (wait == Wait::Release)
			{
				startFrame = frame;
				rewind = true;
				exitOnStart = false;
				return;
			}

			desired.frame = frame;
			++desired.seekSerial;
			desired.exitLoop = false;
			if (restart)
			{
				desired.mode = Mode::Play;
				desired.restartSerial = desired.seekSerial;
			}
			control->requests.publish(desired);
		}

		[[nodiscard]]
		AudioMixer::Snapshot progress() const noexcept
		{
			const auto owner = context.lock();
			if (not owner)
			{
				return{};
			}
			if ((intent == State::Stopped) || (wait == Wait::Release) || (not voice))
			{
				return { .sourceFrame = startFrame };
			}
			if (pending())
			{
				return { .sourceFrame = desired.frame };
			}
			auto result = owner->system.snapshot(*voice).value_or(control->last);
			// 初回の補充中はリングに前回の終了位置が残っていることがある。
			if (result.state == VoiceState::Pending)
			{
				result.sourceFrame = desired.frame;
			}
			return result;
		}

		[[nodiscard]]
		static bool IsPlaying(const State state) noexcept
		{
			return ((state == State::Starting) || (state == State::Playing) || (state == State::Seeking) || (state == State::Starved));
		}

		[[nodiscard]]
		State state() const noexcept
		{
			const auto owner = context.lock();
			if (not owner)
			{
				return State::Stopped;
			}
			if (prepared && (track.stream->status() == AudioReadStatus::Error))
			{
				return State::Failed;
			}
			if (pending() || (not voice) || (intent == State::Stopped) || (intent == State::Failed))
			{
				return intent;
			}

			const auto snapshot = owner->system.snapshot(*voice);
			const auto actual = (snapshot ? snapshot->state : control->last.state);
			switch (actual)
			{
			case VoiceState::Ended:
				return State::Ended;
			case VoiceState::Failed:
				return State::Failed;
			case VoiceState::Stopped:
				return State::Stopped;
			default:
				break;
			}
			if (intent == State::Paused)
			{
				return State::Paused;
			}
			switch (actual)
			{
			case VoiceState::Playing:
				return State::Playing;
			case VoiceState::Paused: // 再開要求の反映前
				return ((snapshot && snapshot->elapsedFrames) ? State::Playing : State::Starting);
			case VoiceState::Seeking:
				return State::Seeking;
			case VoiceState::Starved:
				return State::Starved;
			default:
				return State::Starting;
			}
		}

		// collect() の直後に合成が終わる場合もある。終了通知と登録の両方を確認する。
		[[nodiscard]]
		bool needsRelease(AudioPlaybackSystem& system) const
		{
			// 終了通知だけでは旧枠が後から control->last を上書きし得る。回収まで待つ。
			if (voice && (system.m_playback->m_slots[voice->slot].control == control))
			{
				return true;
			}
			if (not track.stream)
			{
				return false;
			}
			for (const auto& entry : system.m_streams)
			{
				if (entry.matches(track.stream.get()))
				{
					return (entry.retiring || (voice && (entry.voice == voice)));
				}
			}
			if (system.m_streams.size() < system.m_config.maxStreams)
			{
				return false;
			}

			// 未再生の先読みは PCM を残して登録枠を譲る。補充中は同期的に待たない。
			for (auto& entry : system.m_streams)
			{
				if (entry.retiring)
				{
					return true;
				}
				if (entry.preload && (not entry.voice))
				{
					const auto other = entry.stream.lock();
					if (other && other->startupStatus(control->startupFrames))
					{
						entry.retiring = true;
						system.collect();
						return (system.m_streams.size() == system.m_config.maxStreams);
					}
				}
			}
			return false;
		}

		bool start(AudioPlaybackSystem& system)
		{
			voice.reset();
			if (not track.isValid(true))
			{
				return false;
			}
			const bool explicitPreparation = (intent == State::Stopped);
			auto* const player = (explicitPreparation ? nullptr : system.ensurePlayback());
			if ((not explicitPreparation) && ((not player) || (not player->canReserve(1))))
			{
				return false;
			}

			AudioPlaybackSystem::Registration* entry = nullptr;
			if (track.stream)
			{
				if ((track.stream->status() == AudioReadStatus::Error) || (not track.stream->sourceFrameCount()))
				{
					return false;
				}
				if (system.readiness(*track.stream) == Readiness::Unregistered)
				{
					// 前回の再生や先読みが完全に離れてから復号側の設定を置き換える。
					if (loopChanged)
					{
						if (not track.stream->setLoop(streamLoop))
						{
							return false;
						}
						loopChanged = false;
					}
					if (not system.prepareStream(track.stream, (rewind ? Optional<uint64>{ startFrame } : none)))
					{
						return false;
					}
					system.m_streams.back().preload = true;
					prepared = true;
					rewind = false;
				}
				else if (not prepared)
				{
					return false;
				}

				if (explicitPreparation)
				{
					return true;
				}
				const auto it = std::ranges::find_if(system.m_streams, [&](const auto& item) { return item.matches(track.stream.get()); });
				if ((it == system.m_streams.end()) || (not it->preload) || it->voice || it->retiring)
				{
					return false;
				}
				entry = &*it;
			}

			desired = { .frame = startFrame, .mode = ((intent == State::Paused) ? Mode::Pause : Mode::Play),
				.exitLoop = exitOnStart, .controls = track.controls };
			control->initialFrame = startFrame;
			control->appliedSeek = 0;
			control->confirmedSeek.store(0, std::memory_order_relaxed);
			control->exited = false;
			control->requests.publish(desired);
			voice = player->reserve(track, 0, 0, control);
			if (not voice)
			{
				return false;
			}
			if (entry)
			{
				entry->voice = voice;
				entry->preload = prepared = false;
				rewind = true;
			}
			if (system.submit() != MA_SUCCESS)
			{
				system.discard();
				return false;
			}
			startFrame = 0;
			exitOnStart = false;
			return true;
		}

		bool request(const State target, const Optional<uint64> from = none)
		{
			const auto owner = context.lock();
			if (not owner)
			{
				return false;
			}
			auto& system = owner->system;
			if (system.m_playback && system.m_playback->hasPending())
			{
				return false;
			}
			if (from)
			{
				// 別のバッチとの競合を確認してから、以前の先読みを取り消す。
				stop();
				startFrame = *from;
				rewind = true;
			}
			intent = target;
			if (wait == Wait::Release)
			{
				return true;
			}
			if (wait == Wait::Restart)
			{
				owner->waiting.erase_all(this);
				wait = Wait::None;
			}
			system.collect();
			if (needsRelease(system))
			{
				watch(*owner, Wait::Release);
				return true;
			}
			if (not start(system))
			{
				intent = State::Failed;
				return false;
			}
			return true;
		}
	};

	void AudioPlaybackSystem::updatePlayers()
	{
		if (m_players->waiting.isEmpty() || (m_playback && m_playback->hasPending()))
		{
			return;
		}
		m_players->waiting.erase_all_if([this](AudioTrackPlayer::Detail* player)
		{
			using Wait = AudioTrackPlayer::Detail::Wait;
			if (player->wait == Wait::Restart)
			{
				// 直前のブロックで自然終了し、巻き戻しを受け取れなかった場合は新規に再生する。
				if (contains(*player->voice) && player->pending())
				{
					return false;
				}
				if (not player->pending())
				{
					player->wait = Wait::None;
					return true;
				}
				player->startFrame = player->desired.frame;
				player->exitOnStart = player->desired.exitLoop;
				player->wait = Wait::Release;
			}
			if (player->needsRelease(*this))
			{
				return false;
			}
			player->wait = Wait::None;
			if (not player->start(*this))
			{
				player->intent = AudioTrackPlayer::State::Failed;
			}
			return true;
		});
	}

	AudioTrackPlayer::AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<AudioStream> stream)
		: AudioTrackPlayer{ system, AudioPlayback::Track{ .stream = std::move(stream) } } {}

	AudioTrackPlayer::AudioTrackPlayer(AudioPlaybackSystem& system, std::shared_ptr<const Wave> wave)
		: AudioTrackPlayer{ system, ((wave && (wave->sampleRate() != AudioMixer::SampleRate))
			? AudioPlayback::Track{ .stream = AudioStream::FromWave(std::move(wave)) }
			: AudioPlayback::Track{ .wave = std::move(wave) }) } {}

	AudioTrackPlayer::AudioTrackPlayer(AudioPlaybackSystem& system, AudioPlayback::Track track)
	{
		if (not track.isValid())
		{
			return;
		}
		if (not system.m_players)
		{
			system.m_players = std::make_shared<Context>(system);
		}
		m_detail = std::make_shared<Detail>(system.m_players, std::move(track));
	}

	bool AudioTrackPlayer::prepare() const
	{
		if ((not m_detail) || m_detail->context.expired())
		{
			return false;
		}
		if (not m_detail->track.stream)
		{
			return true;
		}
		const auto current = state();
		if (m_detail->pending() || m_detail->prepared || Detail::IsPlaying(current) || (current == State::Paused))
		{
			return (current != State::Failed);
		}
		return m_detail->request(State::Stopped);
	}

	bool AudioTrackPlayer::play() const
	{
		if (not m_detail)
		{
			return false;
		}
		const auto current = state();
		if (current == State::Paused)
		{
			m_detail->setPaused(false);
			return true;
		}
		return (Detail::IsPlaying(current) || m_detail->request(State::Starting));
	}

	bool AudioTrackPlayer::pause() const noexcept
	{
		const auto current = state();
		if (not Detail::IsPlaying(current))
		{
			return (current == State::Paused);
		}
		m_detail->setPaused(true);
		return true;
	}

	bool AudioTrackPlayer::stop() const noexcept
	{
		if (not m_detail)
		{
			return false;
		}
		m_detail->stop();
		return true;
	}

	bool AudioTrackPlayer::restart() const
	{
		const auto current = state();
		if ((not Detail::IsPlaying(current)) && (current != State::Paused))
		{
			if (m_detail && m_detail->startFrame)
			{
				return m_detail->request(State::Starting, 0);
			}
			return play();
		}
		if (m_detail->wait != Detail::Wait::Release)
		{
			m_detail->watch(*m_detail->context.lock(), Detail::Wait::Restart);
		}
		m_detail->moveTo(0, true);
		return true;
	}

	bool AudioTrackPlayer::setOptions(const AudioPlaybackOptions& options) const noexcept
	{
		if ((not m_detail) || m_detail->context.expired())
		{
			return false;
		}
		const auto controls = AudioMixer::MakeControls(options);
		if ((not controls) || (not AudioMixer::SupportsSpeed(m_detail->track.stream.get(), options.speed)))
		{
			return false;
		}

		m_detail->options = options;
		m_detail->track.controls.applyOptions(*controls);
		if (m_detail->voice && (m_detail->wait != Detail::Wait::Release) && (m_detail->intent != State::Stopped))
		{
			m_detail->desired.controls = *controls;
			m_detail->control->requests.publish(m_detail->desired);
		}
		return true;
	}

	AudioPlaybackOptions AudioTrackPlayer::getOptions() const noexcept
	{
		return (m_detail ? m_detail->options : AudioPlaybackOptions{ .volume = 0.0 });
	}

	uint32 AudioTrackPlayer::sourceSampleRate() const noexcept
	{
		if (not m_detail)
		{
			return 0;
		}
		const auto& track = m_detail->track;
		return (track.stream ? track.stream->sourceSampleRate() : track.wave->sampleRate());
	}

	uint64 AudioTrackPlayer::sourceFrameCount() const noexcept
	{
		if (not m_detail)
		{
			return 0;
		}
		const auto& track = m_detail->track;
		return (track.stream ? track.stream->sourceFrameCount() : track.wave->size());
	}

	uint64 AudioTrackPlayer::sourcePositionFrames() const noexcept
	{
		return (m_detail ? m_detail->progress().sourceFrame : 0);
	}

	uint64 AudioTrackPlayer::elapsedFrames() const noexcept
	{
		return (m_detail ? m_detail->progress().elapsedFrames : 0);
	}

	Duration AudioTrackPlayer::duration() const noexcept
	{
		return (m_detail ? Duration{ static_cast<double>(sourceFrameCount()) / sourceSampleRate() } : Duration{});
	}

	Duration AudioTrackPlayer::position() const noexcept
	{
		return (m_detail ? Duration{ static_cast<double>(sourcePositionFrames()) / sourceSampleRate() } : Duration{});
	}

	Duration AudioTrackPlayer::elapsed() const noexcept
	{
		return Duration{ static_cast<double>(elapsedFrames()) / AudioMixer::SampleRate };
	}

	Optional<uint64> AudioTrackPlayer::sourceFrameAt(const Duration time) const noexcept
	{
		if (m_detail && (Duration{} <= time) && (time <= duration()))
		{
			return WaveSampleIndex(time, sourceSampleRate(), sourceFrameCount());
		}
		return none;
	}

	bool AudioTrackPlayer::seek(const Duration position) const
	{
		const auto frame = sourceFrameAt(position);
		return (frame && seekFrame(*frame));
	}

	bool AudioTrackPlayer::seekFrame(const uint64 sourceFrame) const
	{
		if ((not m_detail) || m_detail->context.expired() || (sourceFrameCount() < sourceFrame))
		{
			return false;
		}
		const auto current = state();
		if (Detail::IsPlaying(current) || (current == State::Paused))
		{
			m_detail->moveTo(sourceFrame, false);
			return true;
		}
		if (current == State::Failed)
		{
			return false;
		}

		// 準備済みなら古い先読みを取り消し、登録解除後に新しい位置から補充する。
		if (m_detail->prepared || (m_detail->wait == Detail::Wait::Release))
		{
			return m_detail->request(State::Stopped, sourceFrame);
		}
		m_detail->stop();
		m_detail->startFrame = sourceFrame;
		m_detail->rewind = true;
		return true;
	}

	bool AudioTrackPlayer::setLoop(const Optional<AudioLoop> loop) const noexcept
	{
		if ((not m_detail) || m_detail->context.expired() || m_detail->prepared || m_detail->pending()
			|| (loop && (not loop->isValid(sourceFrameCount()))))
		{
			return false;
		}
		const auto current = state();
		if ((current != State::Stopped) && (current != State::Ended))
		{
			return false;
		}
		if (m_detail->track.stream)
		{
			m_detail->streamLoop = loop;
			m_detail->loopChanged = true;
			m_detail->rewind = true;
		}
		else
		{
			m_detail->track.loop = loop;
		}
		return true;
	}

	bool AudioTrackPlayer::setLoop(const Duration begin, const Optional<Duration> end, const Optional<uint64> repeats) const noexcept
	{
		// 長さを足し戻すと境界がずれるため、両端をそれぞれ原音の先頭から丸める。
		const auto first = sourceFrameAt(begin);
		const auto last = (end ? sourceFrameAt(*end) : none);
		return (first && ((not end) || last) && setLoop(AudioLoop{ *first, last, repeats }));
	}

	Optional<AudioLoop> AudioTrackPlayer::loop() const noexcept
	{
		if (not m_detail)
		{
			return none;
		}
		return (m_detail->track.stream ? m_detail->streamLoop : m_detail->track.loop);
	}

	bool AudioTrackPlayer::exitLoop() const noexcept
	{
		const auto policy = loop();
		const auto current = state();
		if ((not policy) || (policy->repeats == 0) || ((not Detail::IsPlaying(current)) && (current != State::Paused)))
		{
			return false;
		}
		if (m_detail->wait == Detail::Wait::Release)
		{
			m_detail->exitOnStart = true;
			return true;
		}
		m_detail->desired.exitLoop = true;
		m_detail->control->requests.publish(m_detail->desired);
		return true;
	}

	bool AudioTrackPlayer::isReady() const
	{
		if ((not m_detail) || m_detail->context.expired() || m_detail->pending())
		{
			return false;
		}
		if (not m_detail->track.stream)
		{
			return true;
		}
		if ((not m_detail->prepared) && (m_detail->control->confirmedSeek.load(std::memory_order_acquire) != m_detail->desired.seekSerial))
		{
			// 移動要求を合成側がまだ読んでいない間、以前の先読みを準備完了とみなさない。
			return false;
		}
		const auto current = state();
		if (current == State::Playing)
		{
			return true;
		}
		if (m_detail->prepared || (current == State::Starting) || (current == State::Paused) || (current == State::Seeking))
		{
			const auto ready = m_detail->track.stream->startupStatus(m_detail->control->startupFrames);
			// 末尾への移動は、再生するフレームがなくても準備完了。
			return ((ready == AudioReadStatus::Data) || (ready == AudioReadStatus::End));
		}
		return false;
	}

	AudioTrackPlayer::State AudioTrackPlayer::state() const noexcept
	{
		return (m_detail ? m_detail->state() : State::Stopped);
	}

	bool AudioTrackPlayer::isPlaying() const noexcept
	{
		return Detail::IsPlaying(state());
	}
}
