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

# include "AudioPlaybackSystem.hpp"
# include "AudioStream.hpp"
# include <algorithm>

namespace s3d::detail
{
	static_assert(std::atomic<AudioPlayback*>::is_always_lock_free);

	AudioPlaybackSystem::AudioPlaybackSystem() noexcept
		: AudioPlaybackSystem{ Config{} } {}

	AudioPlaybackSystem::AudioPlaybackSystem(const Config config) noexcept
		: m_config{ config }
		, m_device{ [](void* userData, float* output, const uint32 frames) noexcept
		{
			// start() が失敗を返す前にも呼ばれる。開始成功までは機器側の無音を保つ。
			auto& system = *static_cast<AudioPlaybackSystem*>(userData);
			if (auto* const playback = system.m_output.load(std::memory_order_acquire))
			{
				playback->render(output, frames, &system.m_buses);
			}
		}, this } {}

	AudioPlaybackSystem::~AudioPlaybackSystem()
	{
		m_effects.reset();
		m_players.reset();
		m_output.store(nullptr, std::memory_order_release);
		m_device.shutdown();
		// コールバック終了後に復号を止め、最後にゲーム側で未送信分を含む再生枠を解放する。
		m_worker.reset();
	}

	ma_result AudioPlaybackSystem::init(const Optional<ma_backend> backend, const ma_context_config* const config)
	{
		initEffects();
		return m_device.init(backend, config);
	}

	Array<MicrophoneInfo> AudioPlaybackSystem::enumerateMicrophones() const
	{
		return m_device.enumerateMicrophones();
	}

	AudioDevice::State AudioPlaybackSystem::state() const
	{
		return m_device.state();
	}

	bool AudioPlaybackSystem::isWaitingForOutput() const
	{
		// 停止通知直後から自動復帰までを含む。再オープンに失敗した場合は Idle に戻る。
		return ((m_startup == Startup::Started) ? (state() != AudioDevice::State::Running)
			: (m_startup == Startup::DeferOneShots));
	}

	ma_result AudioPlaybackSystem::prepareOutput()
	{
		if (m_startup == Startup::Started)
		{
			// 再接続のタイミングは update() に任せる。
			return (isWaitingForOutput() ? MA_DEVICE_NOT_STARTED : MA_SUCCESS);
		}
		const ma_result result = m_device.prepare();
		if (result == MA_SUCCESS)
		{
			m_startup = Startup::Initial;
			m_retryAt.reset();
		}
		return result;
	}

	bool AudioPlaybackSystem::prepareStream(const std::shared_ptr<AudioStream>& stream, const Optional<uint64> sourceFrame)
	{
		if ((not stream) || (not m_config.maxStreams) || (state() == AudioDevice::State::Unavailable))
		{
			return false;
		}

		if (not m_worker)
		{
			m_streams.reserve(m_config.maxStreams);
			m_worker = std::make_unique<AudioStreamWorker>(m_config.maxStreams, m_config.decodeMode);
		}

		if (not m_worker->attach(stream, sourceFrame))
		{
			return false;
		}
		m_streams.push_back({ stream, none });
		return true;
	}

	AudioPlaybackSystem::Readiness AudioPlaybackSystem::readiness(const AudioStream& stream) const
	{
		return (m_worker ? m_worker->readiness(stream, m_config.startupFrames) : Readiness::Unregistered);
	}

	bool AudioPlaybackSystem::Registration::canYield(const uint32 startupFrames) const noexcept
	{
		if ((not preload) || voice || retiring)
		{
			return false;
		}
		const auto source = stream.lock();
		return (source && source->startupStatus(startupFrames));
	}

	bool AudioPlaybackSystem::cancelPreparation(AudioStream& stream)
	{
		const auto it = std::ranges::find_if(m_streams, [&](const Registration& entry) { return entry.matches(&stream); });
		if ((it == m_streams.end()) || it->voice || it->retiring)
		{
			return false;
		}
		it->retiring = true;
		collect();
		return true;
	}

	AudioPlayback* AudioPlaybackSystem::ensurePlayback()
	{
		if (not m_playback)
		{
			if (state() == AudioDevice::State::Unavailable)
			{
				return nullptr;
			}
			m_playback = std::make_unique<AudioPlayback>(m_config.maxVoices, m_config.maxCommands);
		}
		return m_playback.get();
	}

	Optional<AudioPlaybackSystem::VoiceID> AudioPlaybackSystem::playOneShot(const std::shared_ptr<const Wave>& source, const AudioMixer::Controls controls)
	{
		// 停止中の効果音を復帰直後にまとめて鳴らさない。発音枠の予約前に判定する。
		if ((m_playback && m_playback->hasPending()) || isWaitingForOutput())
		{
			return none;
		}
		const auto id = queuePlay(source, { .controls = controls });
		if (id && (submit() != MA_SUCCESS))
		{
			// 最初の失敗後はすぐに再試行できる。連打で機器を毎回開かないよう、以降は update() で間隔を空ける。
			m_startup = ((m_startup == Startup::Initial) ? Startup::RetryOneShot : Startup::DeferOneShots);
			discard();
			return none;
		}
		return id;
	}

	Optional<AudioPlaybackSystem::VoiceID> AudioPlaybackSystem::queuePlay(const std::shared_ptr<const Wave>& source, const AudioMixer::Playback playback)
	{
		auto* const player = ensurePlayback();
		return (player ? player->queuePlay(source, playback) : none);
	}

	AudioPlaybackSystem::Registration* AudioPlaybackSystem::availableStream(const AudioStream& stream)
	{
		const auto it = std::ranges::find_if(m_streams, [&](const Registration& entry) { return entry.matches(&stream); });
		if ((it == m_streams.end()) || it->voice || it->retiring || (readiness(stream) != Readiness::Ready))
		{
			return nullptr;
		}
		return &*it;
	}

	Optional<AudioPlaybackSystem::VoiceID> AudioPlaybackSystem::queueStream(const std::shared_ptr<AudioStream>& stream, const uint64 startFrame,
		const float gain, const AudioMixer::Controls controls)
	{
		auto* const entry = (stream ? availableStream(*stream) : nullptr);
		if (not entry)
		{
			return none;
		}
		if (auto* const player = ensurePlayback())
		{
			entry->voice = player->queueStream(stream, startFrame, gain, controls);
		}
		return entry->voice;
	}

	bool AudioPlaybackSystem::queueSynchronized(const std::span<const Track> tracks, const uint64 startFrame, const std::span<VoiceID> ids)
	{
		for (const auto& track : tracks)
		{
			if (track.stream && (not availableStream(*track.stream)))
			{
				return false;
			}
		}
		auto* const player = ensurePlayback();
		if ((not player) || (not player->queueSynchronized(tracks, startFrame, ids)))
		{
			return false;
		}

		// 登録の変更はゲーム側だけ。全枠を予約した後で準備済みストリームを再生 ID に結び付ける。
		for (auto& entry : m_streams)
		{
			if (not entry.voice)
			{
				const auto it = std::ranges::find(tracks, entry.stream.lock(), &Track::stream);
				if (it != tracks.end())
				{
					entry.voice = ids[static_cast<size_t>(it - tracks.begin())];
				}
			}
		}
		return true;
	}

	bool AudioPlaybackSystem::queuePauseGroup(const VoiceID member, const uint64 frame) noexcept
	{
		return (m_playback && m_playback->queuePauseGroup(member, frame));
	}

	bool AudioPlaybackSystem::queueResumeGroup(const VoiceID member, const uint64 frame) noexcept
	{
		return (m_playback && m_playback->queueResumeGroup(member, frame));
	}

	bool AudioPlaybackSystem::queueStopGroup(const VoiceID member, const uint64 frame) noexcept
	{
		return (m_playback && m_playback->queueStopGroup(member, frame));
	}

	bool AudioPlaybackSystem::queueCrossfade(const VoiceID outgoing, const VoiceID incoming, const uint64 begin, const uint64 end,
		const float targetGain, const FadeOutAction action) noexcept
	{
		return (m_playback && m_playback->queueCrossfade(outgoing, incoming, begin, end, targetGain, action));
	}

	bool AudioPlaybackSystem::queueSeek(const VoiceID id, const uint64 sourceFrame) noexcept
	{
		return (m_playback && m_playback->queueSeek(id, sourceFrame));
	}

	bool AudioPlaybackSystem::queueRestart(const VoiceID id) noexcept
	{
		return (m_playback && m_playback->queueRestart(id));
	}

	bool AudioPlaybackSystem::queuePause(const VoiceID id, const uint64 frame) noexcept
	{
		return (m_playback && m_playback->queuePause(id, frame));
	}

	bool AudioPlaybackSystem::queueResume(const VoiceID id, const uint64 frame) noexcept
	{
		return (m_playback && m_playback->queueResume(id, frame));
	}

	bool AudioPlaybackSystem::queueMute(const VoiceID id, const bool muted) noexcept
	{
		return (m_playback && m_playback->queueMute(id, muted));
	}

	bool AudioPlaybackSystem::queueStop(const VoiceID id, const uint64 frame) noexcept
	{
		return (m_playback && m_playback->queueStop(id, frame));
	}

	bool AudioPlaybackSystem::queueExitLoop(const VoiceID id) noexcept
	{
		return (m_playback && m_playback->queueExitLoop(id));
	}

	bool AudioPlaybackSystem::queueGain(const VoiceID id, const float target, const uint64 begin, const uint64 end) noexcept
	{
		return (m_playback && m_playback->queueGain(id, target, begin, end));
	}

	bool AudioPlaybackSystem::queueVolume(const VoiceID id, const float volume) noexcept
	{
		return (m_playback && m_playback->queueVolume(id, volume));
	}

	bool AudioPlaybackSystem::queuePan(const VoiceID id, const float pan) noexcept
	{
		return (m_playback && m_playback->queuePan(id, pan));
	}

	bool AudioPlaybackSystem::queueSpeed(const VoiceID id, const float speed) noexcept
	{
		return (m_playback && m_playback->queueSpeed(id, speed));
	}

	bool AudioPlaybackSystem::queueBus(const VoiceID id, const uint32 bus) noexcept
	{
		return (m_playback && m_playback->queueBus(id, bus));
	}

	bool AudioPlaybackSystem::queueBusGain(const uint32 bus, const float target, const uint64 begin, const uint64 end)
	{
		auto* const player = ensurePlayback();
		return (player && player->queueBusGain(bus, target, begin, end));
	}

	bool AudioPlaybackSystem::queueBusMute(const uint32 bus, const bool muted)
	{
		auto* const player = ensurePlayback();
		return (player && player->queueBusMute(bus, muted));
	}

	bool AudioPlaybackSystem::setBusVolume(const uint32 bus, const double volume, const Duration fadeTime) noexcept
	{
		const auto frames = AudioMixer::FadeFrames(fadeTime);
		if ((AudioMixer::MasterBus < bus) || (not AudioMixer::ValidVolume(volume)) || (not frames))
		{
			return false;
		}

		auto& control = m_buses[bus];
		auto& request = control.desired;
		control.volume = volume;
		request.target = static_cast<float>(volume);
		request.volume.set(request.target, *frames);
		control.requests.publish(request);
		return true;
	}

	double AudioPlaybackSystem::getBusVolume(const uint32 bus) const noexcept
	{
		return ((bus <= AudioMixer::MasterBus) ? m_buses[bus].volume : 0.0);
	}

	bool AudioPlaybackSystem::setBusMuted(const uint32 bus, const bool muted) noexcept
	{
		if (AudioMixer::MasterBus < bus)
		{
			return false;
		}
		auto& control = m_buses[bus];
		++control.desired.muteSerial;
		control.desired.muted = muted;
		control.requests.publish(control.desired);
		return true;
	}

	bool AudioPlaybackSystem::isBusMuted(const uint32 bus) const noexcept
	{
		return ((bus <= AudioMixer::MasterBus) && m_buses[bus].desired.muted);
	}

	bool AudioPlaybackSystem::isBusFading(const uint32 bus) const noexcept
	{
		if ((AudioMixer::MasterBus < bus) || (not m_buses[bus].desired.volume.frames))
		{
			return false;
		}
		const auto& control = m_buses[bus];
		const auto applied = control.applied.read();
		return ((applied.volumeSerial != control.desired.volume.serial) || (positionFrames() < applied.end));
	}

	ma_result AudioPlaybackSystem::submit()
	{
		if ((not m_playback) || (not m_playback->hasPending()))
		{
			return MA_SUCCESS;
		}

		if (const auto result = startOutputIfNeeded(); result != MA_SUCCESS)
		{
			return result;
		}
		publishBatch();
		return MA_SUCCESS;
	}

	ma_result AudioPlaybackSystem::startOutputIfNeeded()
	{
		// 再接続の待機中も順序を保ち、復帰後の最初のブロックに反映する。
		return ((m_startup == Startup::Started) ? MA_SUCCESS : m_device.start());
	}

	void AudioPlaybackSystem::publishBatch() noexcept
	{
		m_playback->submit();
		if (m_startup != Startup::Started)
		{
			m_startup = Startup::Started;
			m_retryAt.reset();
			m_output.store(m_playback.get(), std::memory_order_release);
		}
	}

	void AudioPlaybackSystem::discard()
	{
		if (m_playback)
		{
			m_playback->discard();
			collect();
		}
	}

	Optional<AudioPlaybackSystem::Snapshot> AudioPlaybackSystem::snapshot(const VoiceID id) const noexcept
	{
		return (m_playback ? m_playback->snapshot(id) : none);
	}

	bool AudioPlaybackSystem::contains(const VoiceID id) const noexcept
	{
		return (m_playback && m_playback->contains(id));
	}

	uint64 AudioPlaybackSystem::positionFrames() const noexcept
	{
		return (m_playback ? m_playback->positionFrames() : 0);
	}

	uint64 AudioPlaybackSystem::rejectedCommands() const noexcept
	{
		return (m_playback ? m_playback->rejectedCommands() : 0);
	}

	void AudioPlaybackSystem::collect()
	{
		// 枠が再利用されても世代で終了を検出する。進行中の I/O は待たず次回回収する。
		for (auto& entry : m_streams)
		{
			// 予約前に呼び出し側が音源を手放し、所有者がワーカーだけになった場合も回収する。
			if (entry.voice ? (not contains(*entry.voice)) : (entry.stream.use_count() == 1))
			{
				entry.retiring = true;
			}
		}
		m_streams.erase_all_if([this](const Registration& entry)
		{
			if (not entry.retiring)
			{
				return false;
			}
			const auto stream = entry.stream.lock();
			return ((not stream) || m_worker->tryDetach(*stream));
		});

		// 解除済みの音源が予約されたまま残らないよう、終了通知を確認した後で枠を解放する。
		if (m_playback)
		{
			m_playback->collect();
		}
	}

	ma_result AudioPlaybackSystem::update(const Optional<Clock::time_point> now)
	{
		if ((not m_playback) && (not m_worker))
		{
			return MA_SUCCESS;
		}
		collect();

		if (m_players)
		{
			updatePlayers();
		}

		if (not isWaitingForOutput())
		{
			m_retryAt.reset();
			return MA_SUCCESS;
		}

		// 既定出力の切替中に停止通知だけが先に届く場合がある。毎フレームの再オープンも避ける。
		constexpr auto Interval = std::chrono::seconds{ 1 };
		const auto current = (now ? *now : Clock::now());
		if (not m_retryAt)
		{
			m_retryAt = (current + Interval);
		}
		else if (*m_retryAt <= current)
		{
			if (m_startup == Startup::DeferOneShots)
			{
				// 初回の出力は新しい発音要求でだけ開始する。待機中に断った音は持ち越さない。
				m_startup = Startup::RetryOneShot;
				m_retryAt.reset();
				return MA_SUCCESS;
			}

			// 再オープン中の仮のコールバックに、保留した指示や PCM を消費させない。
			// nullptr の公開だけでは実行中のコールバックは止まらない。旧機器の終了は uninit が待つ。
			m_output.store(nullptr, std::memory_order_release);
			if (const auto result = m_device.start(); result != MA_SUCCESS)
			{
				m_retryAt = (current + Interval);
				return result;
			}
			m_output.store(m_playback.get(), std::memory_order_release);
			m_retryAt.reset();
		}
		return MA_SUCCESS;
	}
}
