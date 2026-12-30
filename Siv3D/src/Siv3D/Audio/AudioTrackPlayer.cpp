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
		using Request = Control::Request;
		using VoiceState = AudioMixer::VoiceState;
		using Readiness = AudioPlaybackSystem::Readiness;

		enum class Wait : uint8 { None, Release, Restart };

		std::weak_ptr<Context> context;
		AudioPlayback::Track track;
		// 公開ハンドルの寿命とは独立に、合成が終了するまで再生枠も control を保持する。
		std::shared_ptr<Control> control = std::make_shared<Control>();
		Optional<AudioPlayback::VoiceID> voice;
		State intent = State::Stopped; // 合成側に未反映の操作も含む、ゲーム側の希望
		bool prepared = false; // 再生前の先読みを要求済み。補充の完了は別途確認する
		bool rewind = false; // 次の登録時に停止前の未再生 PCM を破棄する
		Wait wait = Wait::None;

		Detail(const std::shared_ptr<Context>& owner, AudioPlayback::Track source)
			: context{ owner }
			, track{ std::move(source) }
		{
			control->startupFrames = owner->system.m_config.startupFrames;
		}

		~Detail()
		{
			stop();
		}

		void stop() noexcept
		{
			control->request.store(Request::Stop, std::memory_order_release);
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
			const auto request = control->request.load(std::memory_order_acquire);
			return ((request == Request::Restart) || (request == Request::RestartPaused));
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
			if (wait == Wait::Restart)
			{
				auto expected = (paused ? Request::Restart : Request::RestartPaused);
				const auto next = (paused ? Request::RestartPaused : Request::Restart);
				if (control->request.compare_exchange_strong(expected, next, std::memory_order_acq_rel))
				{
					return;
				}
			}
			control->request.store((paused ? Request::Pause : Request::Play), std::memory_order_release);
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
			const auto actual = (snapshot ? snapshot->state : control->lastState);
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
			if (voice && system.contains(*voice))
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
					if (not system.prepareStream(track.stream, (rewind ? Optional<uint64>{ 0 } : none)))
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

			control->request.store((intent == State::Paused) ? Request::Pause : Request::Play, std::memory_order_release);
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
			return true;
		}

		bool request(const State target)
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
		: AudioTrackPlayer{ system, AudioPlayback::Track{ .wave = std::move(wave) } } {}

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
		if (((not Detail::IsPlaying(current)) && (current != State::Paused)) || m_detail->pending())
		{
			return play();
		}
		const auto owner = m_detail->context.lock();
		m_detail->watch(*owner, Detail::Wait::Restart);
		m_detail->intent = State::Starting;
		m_detail->control->request.store(Detail::Request::Restart, std::memory_order_release);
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
		const auto current = state();
		if (current == State::Playing)
		{
			return true;
		}
		return ((m_detail->prepared || (current == State::Starting) || (current == State::Paused))
			&& (m_detail->track.stream->startupStatus(m_detail->control->startupFrames) == AudioReadStatus::Data));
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
