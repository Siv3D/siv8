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
		// 切り替え元のハンドルがなくても、切り替え失敗、完了、別操作のいずれかまで保持する。
		struct Handoff
		{
			std::shared_ptr<Detail> outgoing;
			AudioPlayback::VoiceID from;
			AudioPlayback::VoiceID to;
			uint64 fadeSerial;

			[[nodiscard]]
			bool active(const AudioPlaybackSystem& system) const noexcept;
		};

		AudioPlaybackSystem& system;
		uint64 lastGroupID = 0;
		Array<Detail*> waiting; // 登録解除または再スタートの受理を待つ間だけ登録する。
		Array<Handoff> handoffs;

		[[nodiscard]]
		bool isOutgoing(const AudioPlayback::VoiceID voice) const noexcept
		{
			return std::ranges::any_of(handoffs, [&](const Handoff& handoff)
			{
				return ((handoff.from == voice) && handoff.active(system));
			});
		}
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
		uint64 startFade = 0;
		Optional<AudioPlayback::VoiceID> voice;
		State intent = State::Stopped; // 合成側に未反映の操作も含む、ゲーム側の希望
		uint64 startFrame = 0;
		uint64 groupOwner = 0; // 停止中の開始位置や先読みを最後に指定したグループ。0 は単独での操作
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
			// 停止フェードは再生枠が保持する音源と制御情報だけで最後まで処理できる。
			if (voice && ((transport().mode == Mode::Stop) && transport().fadeFrames) && (wait != Wait::Release))
			{
				if (const auto owner = context.lock(); owner && (wait != Wait::None))
				{
					owner->waiting.erase_all(this);
				}
				return;
			}
			stop();
		}

		[[nodiscard]]
		const Control::Request& transport() const noexcept
		{
			return (control->group ? control->group->desired.transport : desired);
		}

		[[nodiscard]]
		bool linked() const noexcept
		{
			if ((not control->group) || (wait == Wait::Release))
			{
				return false;
			}
			const auto current = state();
			return (IsPlaying(current) || (current == State::Paused));
		}

		void stop() noexcept
		{
			desired.mode = Mode::Stop;
			desired.fadeFrames = 0;
			++desired.fadeSerial;
			startFade = 0;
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
			groupOwner = 0;
			exitOnStart = false;
			rewind = (rewind || prepared);
			prepared = false;
			wait = Wait::None;
		}

		void resetStartFrame(const uint64 frame) noexcept
		{
			stop();
			startFrame = frame;
			rewind = true;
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
			if (reason == Wait::Release)
			{
				// 旧枠には停止要求を残し、新しい再生の音量変更は登録時にまとめて渡す。
				desired.volume = {};
				desired.volume.set(track.controls.volume, 0);
			}
		}

		void publishControls(const Optional<uint64> volumeFrames) noexcept
		{
			if (intent == State::Stopped)
			{
				return;
			}
			if (volumeFrames)
			{
				desired.volume.set(track.controls.volume, *volumeFrames);
			}
			if ((not voice) || (wait == Wait::Release))
			{
				return;
			}
			desired.controls = track.controls;
			control->requests.publish(desired);
		}

		void changeMode(const Mode mode, const uint64 frames) noexcept
		{
			intent = (((mode == Mode::Pause) && (not frames)) ? State::Paused : State::Starting);
			if (wait == Wait::Release)
			{
				startFade = frames;
				return;
			}
			desired.mode = mode;
			desired.fadeFrames = frames;
			++desired.fadeSerial;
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
				desired.fadeFrames = startFade;
				++desired.fadeSerial;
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
			// 同期グループの残りの曲が停止しても、先に自然終了した曲の位置は保持する。
			if (result.state == VoiceState::Ended)
			{
				return result;
			}
			if ((result.state == VoiceState::Stopped) || ((transport().mode == Mode::Stop) && (not transport().fadeFrames)))
			{
				return {};
			}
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
			const auto& applied = (snapshot ? *snapshot : control->last);
			const auto actual = applied.state;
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
			const auto& command = transport();
			if ((command.mode == Mode::Stop) && (not command.fadeFrames))
			{
				return State::Stopped;
			}
			if ((intent == State::Paused) || ((command.mode == Mode::Pause) && ((not command.fadeFrames)
				|| ((actual == VoiceState::Paused) && (applied.fadeSerial == command.fadeSerial)))))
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
				if (entry.canYield(control->startupFrames))
				{
					entry.retiring = true;
					system.collect();
					return (system.m_streams.size() == system.m_config.maxStreams);
				}
			}
			return false;
		}

		[[nodiscard]]
		bool attachPreload(AudioPlaybackSystem& system, const Optional<uint64> frame = none) const
		{
			if (not system.prepareStream(track.stream, frame))
			{
				return false;
			}
			system.m_streams.back().preload = true;
			return true;
		}

		void cancelStart(AudioPlaybackSystem& system)
		{
			// 今回新しく登録した音源だけを discard() で回収し、既存の先読みは再生前の登録に戻す。
			if (prepared)
			{
				auto& entry = *std::ranges::find(system.m_streams, voice, &AudioPlaybackSystem::Registration::voice);
				entry.voice.reset();
				entry.preload = true;
				rewind = false;
			}
			voice.reset();
			control->group.reset();
			intent = State::Stopped;
		}

		void commitStart(const uint64 owner) noexcept
		{
			// 出力開始の失敗時は元の位置から再試行できるよう、成功後にだけ先読みを移動する。
			// publishBatch() より後では、合成側が移動前の PCM を読み始める可能性がある。
			if (prepared && (startFrame != desired.frame))
			{
				track.stream->requestSeek(desired.frame);
			}
			startFrame = 0;
			prepared = false;
			exitOnStart = false;
			groupOwner = owner;
		}

		bool start(AudioPlaybackSystem& system, const uint64 frame, const std::shared_ptr<Control::Group>& group = {},
			const size_t layer = 0, const Optional<Control::Transition> transition = none)
		{
			const bool coordinated = (group || transition);
			if (not track.isValid(true))
			{
				return false;
			}
			const bool explicitPreparation = ((not coordinated) && (intent == State::Stopped));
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
					// 未準備の曲は今回の開始位置から補充する。登録を譲った曲の先読みは送信直前まで残す。
					const bool seek = (rewind || ((not prepared) && (frame != startFrame)));
					if (not attachPreload(system, (seek ? Optional<uint64>{ frame } : none)))
					{
						return false;
					}
					rewind = false;
				}
				else if (not prepared)
				{
					return false;
				}

				if (explicitPreparation)
				{
					if (prepared && (frame != startFrame))
					{
						track.stream->requestSeek(frame);
					}
					startFrame = frame;
					voice.reset();
					prepared = true;
					return true;
				}
				const auto it = std::ranges::find_if(system.m_streams, [&](const auto& item) { return item.matches(track.stream.get()); });
				if ((it == system.m_streams.end()) || (not it->preload) || it->voice || it->retiring)
				{
					return false;
				}
				entry = &*it;
			}

			// 交代先と同期メンバーは、発音・コマンド・先読みの各枠を確保できるまで前回の状態を保つ。
			if (coordinated)
			{
				intent = State::Starting;
				startFade = 0;
			}
			desired = { .frame = frame, .mode = ((intent == State::Paused) ? Mode::Pause : Mode::Play),
				.exitLoop = exitOnStart, .controls = track.controls, .fadeSerial = 1, .fadeFrames = startFade,
				.volume = ((wait == Wait::Release) ? desired.volume : AudioMixer::VolumeChange{}) };
			control->group = group;
			control->layer = layer;
			control->transition = transition;
			control->initialFrame = frame;
			control->appliedSeek = 0;
			control->confirmedSeek.store(0, std::memory_order_relaxed);
			control->exited = false;
			control->requests.publish(desired);
			auto source = track;
			if (group)
			{
				source.gain = ((layer == group->desired.selected) ? 1.0f : 0.0f);
			}
			voice = player->reserve(std::move(source), 0, (group ? group->id : 0), control);
			if (not voice)
			{
				return false;
			}
			if (entry)
			{
				entry->voice = voice;
				entry->preload = false;
				rewind = true;
			}
			if (group)
			{
				// グループ全員の予約と出力開始が成功するまで、元の開始位置を保持する。
				return true;
			}
			if (system.startOutputIfNeeded() != MA_SUCCESS)
			{
				cancelStart(system);
				system.discard();
				return false;
			}
			commitStart(0);
			system.publishBatch();
			return true;
		}

		bool request(const State target, const Optional<uint64> from = none, const uint64 fade = 0)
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
			if (wait == Wait::Restart)
			{
				owner->waiting.erase_all(this);
				wait = Wait::None;
			}
			if (wait != Wait::Release)
			{
				system.collect();
			}
			if ((wait == Wait::Release) || needsRelease(system))
			{
				if (from)
				{
					resetStartFrame(*from);
				}
				intent = target;
				startFade = fade;
				watch(*owner, Wait::Release);
				return true;
			}

			// 受理前の枠不足や出力開始失敗では、停止中の位置や自然終了時の最終状態を保つ。
			const State previous = intent;
			intent = target;
			startFade = fade;
			if (not start(system, from.value_or(startFrame)))
			{
				intent = ((track.stream && (track.stream->status() == AudioReadStatus::Error)) ? State::Failed : previous);
				return false;
			}
			if (from)
			{
				groupOwner = 0;
			}
			return true;
		}
	};

	bool AudioTrackPlayer::Context::Handoff::active(const AudioPlaybackSystem& system) const noexcept
	{
		// 曲交代による停止は合成側で始まる。短い次曲の終了時に元曲の最後の参照を放すと、
		// ~Detail() が即時停止を送り、残りのフェードが途切れるため、元曲の停止まで保持する。
		return (system.contains(from) && (fadeSerial == outgoing->desired.fadeSerial)
			&& (system.contains(to) || outgoing->progress().stopping));
	}

	void AudioPlaybackSystem::updatePlayers()
	{
		m_players->handoffs.erase_all_if([this](const auto& handoff)
		{
			return (not handoff.active(*this));
		});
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
				player->watch(*m_players, Wait::Release);
			}
			if (player->needsRelease(*this))
			{
				return false;
			}
			if (not player->start(*this, player->startFrame))
			{
				player->voice.reset();
				player->intent = AudioTrackPlayer::State::Failed;
			}
			player->wait = Wait::None;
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

	bool AudioTrackPlayer::play(const Duration fade) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((not frames) || (not m_detail) || m_detail->linked())
		{
			return false;
		}
		const auto current = state();
		if ((current == State::Paused) || (Detail::IsPlaying(current) && (m_detail->wait != Detail::Wait::Release)
			&& (m_detail->desired.mode != Detail::Mode::Play)))
		{
			m_detail->changeMode(Detail::Mode::Play, *frames);
			return true;
		}
		if (Detail::IsPlaying(current))
		{
			const auto owner = m_detail->context.lock();
			return (owner && ((not m_detail->voice) || (not owner->isOutgoing(*m_detail->voice))));
		}
		return m_detail->request(State::Starting, none, *frames);
	}

	bool AudioTrackPlayer::pause(const Duration fade) const noexcept
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((not frames) || (not m_detail) || m_detail->linked())
		{
			return false;
		}
		const auto current = state();
		if (not Detail::IsPlaying(current))
		{
			return (current == State::Paused);
		}
		m_detail->changeMode(Detail::Mode::Pause, (m_detail->wait == Detail::Wait::Release) ? 0 : *frames);
		return true;
	}

	bool AudioTrackPlayer::stop(const Duration fade) const noexcept
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((not m_detail) || (not frames) || m_detail->linked())
		{
			return false;
		}
		if (*frames && isPlaying() && (m_detail->wait != Detail::Wait::Release))
		{
			m_detail->changeMode(Detail::Mode::Stop, *frames);
		}
		else
		{
			m_detail->stop();
		}
		return true;
	}

	bool AudioTrackPlayer::restart(const Duration fade) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((not frames) || (not m_detail) || m_detail->linked())
		{
			return false;
		}
		const auto current = state();
		if ((not Detail::IsPlaying(current)) && (current != State::Paused))
		{
			return (m_detail->startFrame ? m_detail->request(State::Starting, 0, *frames) : play(fade));
		}
		if (m_detail->wait != Detail::Wait::Release)
		{
			m_detail->watch(*m_detail->context.lock(), Detail::Wait::Restart);
		}
		m_detail->startFade = *frames;
		m_detail->moveTo(0, true);
		return true;
	}

	bool AudioTrackPlayer::crossfadeTo(const AudioTrackPlayer& next, const Duration fade, const AudioFadeCurve curve) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((not frames) || (not m_detail) || (not next.m_detail) || (m_detail == next.m_detail)
			|| m_detail->linked() || (not isPlaying()) || (not m_detail->voice) || m_detail->pending()
			|| (m_detail->desired.mode != Detail::Mode::Play))
		{
			return false;
		}
		const auto owner = m_detail->context.lock();
		auto& incoming = *next.m_detail;
		const auto current = next.state();
		if ((not owner) || (owner != incoming.context.lock()) || ((current != State::Stopped) && (current != State::Ended))
			|| (incoming.startFrame == next.sourceFrameCount()) || incoming.pending())
		{
			return false;
		}
		if (owner->isOutgoing(*m_detail->voice))
		{
			return false;
		}
		auto& system = owner->system;
		system.collect();
		if (system.m_playback->hasPending() || incoming.needsRelease(system) || (not system.contains(*m_detail->voice)))
		{
			return false;
		}
		const auto& source = system.m_playback->m_slots[m_detail->voice->slot].progress;
		const Detail::Control::Transition transition{ &source, m_detail->desired.fadeSerial, *frames, curve };
		if (not incoming.start(system, incoming.startFrame, {}, 0, transition))
		{
			return false;
		}
		owner->handoffs.push_back({ m_detail, *m_detail->voice, *incoming.voice, m_detail->desired.fadeSerial });
		return true;
	}

	bool AudioTrackPlayer::isFading() const noexcept
	{
		if (not isPlaying())
		{
			return false;
		}
		if (m_detail->wait == Detail::Wait::Release)
		{
			return (m_detail->startFade || m_detail->desired.volume.frames);
		}
		const auto& request = m_detail->transport();
		const auto snapshot = m_detail->progress();
		const auto& group = m_detail->control->group;
		return (snapshot.fading || (request.fadeFrames && (request.fadeSerial != snapshot.fadeSerial))
			|| (m_detail->desired.volume.frames && (m_detail->desired.volume.serial != snapshot.volumeSerial))
			|| (group && group->desired.layerFrames && (snapshot.layerSerial != group->desired.layerSerial)));
	}

	bool AudioTrackPlayer::setVolume(const double volume, const Duration fade) const noexcept
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		auto options = getOptions();
		options.volume = volume;
		return (frames && changeOptions(options, frames));
	}

	bool AudioTrackPlayer::setPan(const double pan) const noexcept
	{
		auto options = getOptions();
		options.pan = pan;
		return changeOptions(options, none);
	}

	bool AudioTrackPlayer::setSpeed(const double speed) const noexcept
	{
		if (m_detail && m_detail->linked())
		{
			return false;
		}
		auto options = getOptions();
		options.speed = speed;
		return changeOptions(options, none);
	}

	bool AudioTrackPlayer::setOptions(const AudioPlaybackOptions& options) const noexcept
	{
		return changeOptions(options, 0);
	}

	bool AudioTrackPlayer::changeOptions(const AudioPlaybackOptions& options, const Optional<uint64> volumeFrames) const noexcept
	{
		if ((not m_detail) || m_detail->context.expired() || (m_detail->linked() && (options.speed != m_detail->options.speed)))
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
		m_detail->publishControls(volumeFrames);
		return true;
	}

	AudioPlaybackOptions AudioTrackPlayer::getOptions() const noexcept
	{
		return (m_detail ? m_detail->options : AudioPlaybackOptions{ .volume = 0.0 });
	}

	bool AudioTrackPlayer::setBus(const AudioBus bus) const noexcept
	{
		if ((not m_detail) || m_detail->context.expired())
		{
			return false;
		}
		m_detail->track.controls.bus = bus.index();
		m_detail->publishControls(none);
		return true;
	}

	AudioBus AudioTrackPlayer::getBus() const noexcept
	{
		return (m_detail ? AudioBus{ m_detail->track.controls.bus } : s3d::AudioMixer::Music);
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
		if ((not m_detail) || m_detail->context.expired() || m_detail->linked() || (sourceFrameCount() < sourceFrame))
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

		// 準備済みなら登録枠を確保してから新しい位置へ先読みを移動する。
		if (m_detail->prepared || (m_detail->wait == Detail::Wait::Release))
		{
			return m_detail->request(State::Stopped, sourceFrame);
		}
		m_detail->resetStartFrame(sourceFrame);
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
		if ((not policy) || m_detail->linked() || (policy->repeats == 0) || ((not Detail::IsPlaying(current)) && (current != State::Paused)))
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
		if ((not m_detail->prepared) && (m_detail->control->confirmedSeek.load(std::memory_order_acquire) != m_detail->transport().seekSerial))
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
	////////////////////////////////////////////////////////////////
	//
	//	AudioTrackPlayer::Group
	//
	////////////////////////////////////////////////////////////////

	AudioTrackPlayer::Group::Group(Array<AudioTrackPlayer> tracks)
	{
		if (tracks.isEmpty() || (not tracks.front().m_detail))
		{
			return;
		}
		const auto owner = tracks.front().m_detail->context.lock();
		if (not owner)
		{
			return;
		}
		for (size_t i = 1; i < tracks.size(); ++i)
		{
			const auto& item = tracks[i].m_detail;
			if ((not item) || (item->context.lock() != owner)
				|| std::ranges::contains(std::span{ tracks }.first(i), item, &AudioTrackPlayer::m_detail))
			{
				return;
			}
		}
		m_id = ++owner->lastGroupID;
		m_tracks = std::move(tracks);
	}

	AudioTrackPlayer::Group::~Group()
	{
		if (m_group && (m_group->desired.transport.mode != Control::Mode::Stop) && active())
		{
			changeMode(Control::Mode::Stop, 0);
		}
	}

	size_t AudioTrackPlayer::Group::index(const AudioTrackPlayer& track) const noexcept
	{
		const auto it = std::ranges::find(m_tracks, track.m_detail, &AudioTrackPlayer::m_detail);
		return static_cast<size_t>(it - m_tracks.begin());
	}

	bool AudioTrackPlayer::Group::active() const noexcept
	{
		const auto current = state();
		return (Detail::IsPlaying(current) || (current == State::Paused));
	}

	uint64 AudioTrackPlayer::Group::StartFrame(const AudioTrackPlayer& track, const Optional<Duration> time) noexcept
	{
		// 共通時刻は seek() で全曲の範囲を確認済み。先頭の曲で丸めず、各曲の原音位置に変換する。
		return (time ? WaveSampleIndex(*time, track.sourceSampleRate(), track.sourceFrameCount()) : track.m_detail->startFrame);
	}

	bool AudioTrackPlayer::Group::prepare() const
	{
		if (active())
		{
			return true;
		}
		const auto owner = m_tracks.front().m_detail->context.lock();
		if ((not owner) || (not makeRoomForStreams(owner->system)))
		{
			return false;
		}
		m_staged = true;
		return std::ranges::all_of(m_tracks, [&](const auto& track)
		{
			// 単独で使った曲だけを戻し、ほかの曲の先読みは残す。
			const uint64 frame = StartFrame(track, m_startTime);
			if (((frame != track.m_detail->startFrame) && (not track.seekFrame(frame))) || (not track.prepare()))
			{
				return false;
			}
			track.m_detail->groupOwner = m_id;
			return true;
		});
	}

	bool AudioTrackPlayer::Group::makeRoomForStreams(AudioPlaybackSystem& system, const Optional<Duration> seekTime) const
	{
		system.collect();
		size_t missing = 0;
		for (const auto& track : m_tracks)
		{
			const auto& item = *track.m_detail;
			if (seekTime)
			{
				// 停止中の位置指定では、既存の先読みを移動する曲にだけ登録が必要。
				if ((not item.prepared) || (item.startFrame == StartFrame(track, seekTime)))
				{
					continue;
				}
				// 登録を譲る途中のワーカーは、処理中の読み取りを終えても新しいシークを受け取れない。
				if (item.track.stream->m_attached && item.needsRelease(system))
				{
					return false;
				}
			}
			else
			{
				const auto current = track.state();
				if (Detail::IsPlaying(current) || (current == State::Paused) || item.pending()
					|| (item.track.stream && (item.track.stream->status() == AudioReadStatus::Error)))
				{
					return false;
				}
			}
			// 先読み済みでも登録をほかの曲に譲っている場合がある。
			if (item.track.stream && (not item.track.stream->m_attached))
			{
				++missing;
			}
		}
		const size_t freeSlots = (system.m_config.maxStreams - system.m_streams.size());
		if (missing <= freeSlots)
		{
			return true;
		}

		const auto member = [&](const std::shared_ptr<AudioStream>& stream)
		{
			return std::ranges::any_of(m_tracks, [&](const auto& track) { return (track.m_detail->track.stream == stream); });
		};
		size_t needed = (missing - freeSlots);
		size_t candidates = 0;
		for (const auto& entry : system.m_streams)
		{
			if (entry.canYield(system.m_config.startupFrames) && (not member(entry.stream.lock())))
			{
				++candidates;
			}
		}
		if (candidates < needed)
		{
			return false;
		}

		// グループ外の曲から不足分だけ譲り受ける。補充中の曲は待たず次の候補を試す。
		system.m_streams.erase_all_if([&](const auto& entry)
		{
			if ((not needed) || (not entry.canYield(system.m_config.startupFrames)))
			{
				return false;
			}
			const auto stream = entry.stream.lock();
			if (member(stream) || (not system.m_worker->tryDetachIdle(*stream)))
			{
				return false;
			}
			--needed;
			return true;
		});
		return (needed == 0);
	}

	bool AudioTrackPlayer::Group::start(const size_t selected, const uint64 frames, const Optional<Duration> time) const
	{
		const auto owner = m_tracks.front().m_detail->context.lock();
		if (not owner)
		{
			return false;
		}
		auto& system = owner->system;
		auto* const playback = system.ensurePlayback();
		if ((not playback) || playback->hasPending() || (not playback->canReserve(m_tracks.size())))
		{
			return false;
		}

		// 先に全員の登録状態を確認する。予約途中で失敗しても一部の曲だけを開始しない。
		for (const auto& track : m_tracks)
		{
			const auto& item = *track.m_detail;
			if ((StartFrame(track, time) == track.sourceFrameCount()) || (item.track.stream && (not AudioMixer::SupportsSpeed(item.track.stream.get(), m_speed))))
			{
				return false;
			}
		}
		if (not makeRoomForStreams(system))
		{
			return false;
		}
		for (const auto& track : m_tracks)
		{
			if (track.m_detail->needsRelease(system))
			{
				return false;
			}
		}

		auto group = std::make_shared<Control::Group>();
		group->id = ++playback->m_lastGroup;
		auto& request = group->desired;
		request.selected = selected;
		request.transport.fadeSerial = 1;
		request.transport.fadeFrames = frames;
		request.transport.controls.volume = static_cast<float>(m_volume);
		request.transport.controls.speed = static_cast<float>(m_speed);
		group->requests.publish(request);

		size_t reserved = 0;
		for (; reserved < m_tracks.size(); ++reserved)
		{
			const auto& track = m_tracks[reserved];
			if (not track.m_detail->start(system, StartFrame(track, time), group, reserved))
			{
				break;
			}
		}
		if ((reserved != m_tracks.size()) || (system.startOutputIfNeeded() != MA_SUCCESS))
		{
			for (const auto& track : std::span{ m_tracks }.first(reserved))
			{
				track.m_detail->cancelStart(system);
			}
			system.discard();
			return false;
		}
		for (const auto& track : m_tracks)
		{
			track.m_detail->commitStart(m_id);
		}
		system.publishBatch();
		m_group = std::move(group);
		m_staged = false;
		m_startTime.reset();
		return true;
	}

	bool AudioTrackPlayer::Group::changeMode(const Control::Mode mode, const uint64 frames) const noexcept
	{
		auto& request = m_group->desired;
		request.transport.mode = mode;
		request.transport.fadeFrames = frames;
		++request.transport.fadeSerial;
		m_group->requests.publish(request);
		return true;
	}

	bool AudioTrackPlayer::Group::play(const Duration fade) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if (not frames)
		{
			return false;
		}
		if (not active())
		{
			return start(0, *frames, m_startTime);
		}
		return ((m_group->desired.transport.mode == Control::Mode::Play) || changeMode(Control::Mode::Play, *frames));
	}

	bool AudioTrackPlayer::Group::play(const AudioTrackPlayer& initial, const Duration fade) const
	{
		const auto selected = index(initial);
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((selected == m_tracks.size()) || (not frames))
		{
			return false;
		}
		if (active())
		{
			return ((selected == m_group->desired.selected) && play(fade));
		}
		return start(selected, *frames, m_startTime);
	}

	bool AudioTrackPlayer::Group::pause(const Duration fade) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		return (frames && (isPaused() || (isPlaying() && changeMode(Control::Mode::Pause, *frames))));
	}

	bool AudioTrackPlayer::Group::stop(const Duration fade) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if (not frames)
		{
			return false;
		}
		if (active())
		{
			return changeMode(Control::Mode::Stop, (isPaused() ? 0 : *frames));
		}
		if (m_staged || m_group)
		{
			for (const auto& track : m_tracks)
			{
				// 同じ位置でも、あとから単独または別グループで指定した先読みは残す。
				const auto& item = *track.m_detail;
				if (item.groupOwner != m_id)
				{
					continue;
				}
				const auto current = track.state();
				const bool staged = (m_staged && ((current == State::Stopped) || (current == State::Failed)));
				const bool finished = (m_group && (item.control->group == m_group)
					&& ((current == State::Ended) || (current == State::Failed)));
				if (staged || finished)
				{
					track.stop();
				}
			}
			m_staged = false;
			m_startTime.reset();
		}
		return true;
	}

	bool AudioTrackPlayer::Group::restart(const Duration fade) const
	{
		const auto frames = AudioMixer::FadeFrames(fade);
		if (not frames)
		{
			return false;
		}
		if (not active())
		{
			return start((m_group ? m_group->desired.selected : 0), *frames, Duration{});
		}
		if (not allLinked())
		{
			return false;
		}
		auto& request = m_group->desired;
		request.position = {};
		request.transport.restartSerial = ++request.transport.seekSerial;
		return changeMode(Control::Mode::Play, *frames);
	}

	bool AudioTrackPlayer::Group::crossfadeTo(const AudioTrackPlayer& next, const Duration fade, const AudioFadeCurve curve) const
	{
		const auto selected = index(next);
		const auto frames = AudioMixer::FadeFrames(fade);
		if ((not frames) || (selected == m_tracks.size()) || (not isPlaying()) || (not next.isPlaying())
			|| (next.m_detail->control->group != m_group) || (m_group->desired.transport.mode != Control::Mode::Play))
		{
			return false;
		}
		auto& request = m_group->desired;
		if (request.selected != selected)
		{
			request.selected = selected;
			request.layerFrames = *frames;
			request.curve = curve;
			++request.layerSerial;
			m_group->requests.publish(request);
		}
		return true;
	}

	bool AudioTrackPlayer::Group::allLinked() const noexcept
	{
		return std::ranges::all_of(m_tracks, [&](const auto& track)
		{
			return ((track.m_detail->control->group == m_group) && track.m_detail->linked());
		});
	}

	bool AudioTrackPlayer::Group::seek(const Duration time) const
	{
		const bool playing = active();
		if (playing && (not allLinked()))
		{
			return false;
		}
		for (const auto& track : m_tracks)
		{
			const auto current = track.state();
			if ((not track.sourceFrameAt(time)) || (current == State::Failed)
				|| ((not playing) && (Detail::IsPlaying(current) || (current == State::Paused))))
			{
				return false;
			}
		}
		if (not playing)
		{
			const auto owner = m_tracks.front().m_detail->context.lock();
			if ((not owner) || (owner->system.m_playback && owner->system.m_playback->hasPending())
				|| (not makeRoomForStreams(owner->system, time)))
			{
				return false;
			}
			// 枠を譲った曲は以前の位置のまま再登録する。全曲が揃うまで開始位置・先読み・所有者を変えない。
			auto& system = owner->system;
			for (const auto& track : m_tracks)
			{
				const auto& item = *track.m_detail;
				if (item.prepared && (not item.track.stream->m_attached) && (item.startFrame != StartFrame(track, time))
					&& (not item.attachPreload(system)))
				{
					return false;
				}
			}
			for (const auto& track : m_tracks)
			{
				auto& item = *track.m_detail;
				const uint64 frame = StartFrame(track, time);
				if (item.prepared)
				{
					if (item.startFrame != frame)
					{
						item.track.stream->requestSeek(frame);
						item.startFrame = frame;
					}
				}
				else if (item.wait == Detail::Wait::Release)
				{
					item.moveTo(frame, false);
				}
				else
				{
					item.resetStartFrame(frame);
				}
				item.groupOwner = m_id;
			}
			m_staged = true;
			m_startTime = time;
			return true;
		}
		auto& request = m_group->desired;
		request.position = time;
		++request.transport.seekSerial;
		m_group->requests.publish(request);
		return true;
	}

	bool AudioTrackPlayer::Group::setVolume(const double volume) const
	{
		if (not AudioMixer::ValidVolume(volume))
		{
			return false;
		}
		m_volume = volume;
		if (m_group)
		{
			m_group->desired.transport.controls.volume = static_cast<float>(volume);
			m_group->requests.publish(m_group->desired);
		}
		return true;
	}

	bool AudioTrackPlayer::Group::setSpeed(const double speed) const
	{
		if (not AudioMixer::ValidSpeed(speed))
		{
			return false;
		}
		for (const auto& track : m_tracks)
		{
			if (not AudioMixer::SupportsSpeed(track.m_detail->track.stream.get(), speed))
			{
				return false;
			}
		}
		m_speed = speed;
		if (m_group)
		{
			m_group->desired.transport.controls.speed = static_cast<float>(speed);
			m_group->requests.publish(m_group->desired);
		}
		return true;
	}

	bool AudioTrackPlayer::Group::isReady() const
	{
		return std::ranges::all_of(m_tracks, [&](const auto& track)
		{
			const auto& item = *track.m_detail;
			return (track.isReady() && ((not m_startTime) || (not item.track.stream)
				|| (item.prepared && (item.startFrame == StartFrame(track, m_startTime)))));
		});
	}

	AudioTrackPlayer::State AudioTrackPlayer::Group::state() const noexcept
	{
		if (m_staged)
		{
			return (std::ranges::any_of(m_tracks, [](const auto& track) { return (track.state() == State::Failed); })
				? State::Failed : State::Stopped);
		}
		if (m_group)
		{
			const auto& selected = m_tracks[m_group->desired.selected];
			if ((selected.m_detail->control->group == m_group) && (selected.m_detail->wait != Detail::Wait::Release))
			{
				return selected.state();
			}
		}
		return State::Stopped;
	}

	bool AudioTrackPlayer::Group::isPlaying() const noexcept
	{
		return Detail::IsPlaying(state());
	}

	bool AudioTrackPlayer::Group::isFading() const noexcept
	{
		return (isPlaying() && std::ranges::any_of(m_tracks, [&](const auto& track)
		{
			return ((track.m_detail->control->group == m_group) && track.isFading());
		}));
	}

	Duration AudioTrackPlayer::Group::position() const noexcept
	{
		if (m_staged)
		{
			const auto& first = m_tracks.front();
			return (m_startTime ? *m_startTime : Duration{ static_cast<double>(first.m_detail->startFrame) / first.sourceSampleRate() });
		}
		return ((state() == State::Stopped) ? Duration{} : m_tracks[m_group->desired.selected].position());
	}

	Duration AudioTrackPlayer::Group::elapsed() const noexcept
	{
		return ((m_staged || (state() == State::Stopped)) ? Duration{} : m_tracks[m_group->desired.selected].elapsed());
	}
}
