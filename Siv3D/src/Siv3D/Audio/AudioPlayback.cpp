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

# include "AudioPlayback.hpp"
# include "AudioStream.hpp"
# include <algorithm>
# include <type_traits>

namespace s3d::detail
{
	static_assert(std::atomic<bool>::is_always_lock_free);
	static_assert(std::atomic<size_t>::is_always_lock_free);
	static_assert(std::atomic<uint64>::is_always_lock_free);

	AudioPlayback::Slot::~Slot()
	{
		release();
	}

	void AudioPlayback::Slot::release() noexcept
	{
		if (control)
		{
			// 再生 ID が無効になった後も、トラックから終了時の位置と経過時間を取得できる。
			control->last = progress.read();
			control.reset();
		}
		if (track.stream)
		{
			track.stream->m_reserved = false;
			track.stream.reset();
		}
		track.wave.reset();
		effect.reset();
	}

	AudioPlayback::AudioPlayback(const uint32 maxVoices, const uint32 maxCommands)
		: m_slots{ std::make_unique<Slot[]>(maxVoices) }
		, m_maxVoices{ maxVoices }
		, m_commands{ std::make_unique_for_overwrite<Command[]>(size_t{ maxCommands } + 1) }
		, m_ringSize{ size_t{ maxCommands } + 1 }
		, m_mixer{ maxVoices }
	{
		static_assert(std::is_trivially_copyable_v<Command>);
	}

	bool AudioPlayback::enqueue(const Command& command) noexcept
	{
		const size_t after = next(m_write);
		if (after == m_read.load(std::memory_order_acquire))
		{
			return false;
		}

		m_commands[m_write] = command;
		m_write = after;
		return true;
	}

	bool AudioPlayback::Track::isValid(const bool allowPendingSeek) const noexcept
	{
		if ((not controls.isValid()) || (not AudioMixer::SupportsSpeed(stream.get(), controls.speed)))
		{
			return false;
		}
		if (stream)
		{
			return ((not wave) && (not loop) && (not stream->m_reserved) && (allowPendingSeek || (not stream->seekPending())));
		}
		return (wave && AudioMixer::ValidWave(*wave, loop));
	}

	Optional<AudioPlayback::VoiceID> AudioPlayback::queuePlay(const std::shared_ptr<const Wave>& source, const AudioMixer::Playback playback) noexcept
	{
		Track track{ .wave = source, .gain = playback.gain, .loop = playback.loop, .controls = playback.controls };
		return (track.isValid() ? reserve(std::move(track), playback.startFrame) : none);
	}

	Optional<AudioPlayback::VoiceID> AudioPlayback::queueStream(const std::shared_ptr<AudioStream>& stream, const uint64 startFrame,
		const float gain, const AudioMixer::Controls controls) noexcept
	{
		Track track{ .stream = stream, .gain = gain, .controls = controls };
		return (track.isValid() ? reserve(std::move(track), startFrame) : none);
	}

	bool AudioPlayback::canReserve(size_t count) const noexcept
	{
		const size_t read = m_read.load(std::memory_order_acquire);
		const size_t free = ((m_write < read) ? (read - m_write - 1) : (m_ringSize - m_write + read - 1));
		if ((count == 0) || (free < count) || (m_maxVoices < count))
		{
			return false;
		}
		for (uint32 i = 0; i < m_maxVoices; ++i)
		{
			if (m_slots[i].progress.finished.load(std::memory_order_acquire) && (--count == 0))
			{
				return true;
			}
		}
		return false;
	}

	bool AudioPlayback::queueSynchronized(const std::span<const Track> tracks, const uint64 startFrame, const std::span<VoiceID> ids) noexcept
	{
		if ((tracks.size() != ids.size()) || (not canReserve(tracks.size())))
		{
			return false;
		}
		for (size_t i = 0; i < tracks.size(); ++i)
		{
			const auto& track = tracks[i];
			if ((not track.isValid()) || (track.controls.speed != tracks.front().controls.speed))
			{
				return false;
			}
			if (track.stream)
			{
				if ((track.stream->status() == AudioReadStatus::Error) || (track.stream->bufferedFrames() == 0)
					|| std::ranges::contains(tracks.first(i), track.stream, &Track::stream))
				{
					return false;
				}
			}
		}

		// 予約するのはこのスレッドだけ。確認後に合成側が空き容量を減らすことはない。
		const uint64 group = ++m_lastGroup;
		for (size_t i = 0; i < tracks.size(); ++i)
		{
			ids[i] = *reserve(tracks[i], startFrame, group);
		}
		return true;
	}

	bool AudioPlayback::queuePauseGroup(const VoiceID member, const uint64 frame) noexcept
	{
		return (contains(member) && m_slots[member.slot].syncGroup && enqueue({ Operation::PauseGroup, member.slot, frame }));
	}

	bool AudioPlayback::queueResumeGroup(const VoiceID member, const uint64 frame) noexcept
	{
		return (contains(member) && m_slots[member.slot].syncGroup && enqueue({ Operation::ResumeGroup, member.slot, frame }));
	}

	bool AudioPlayback::queueStopGroup(const VoiceID member, const uint64 frame) noexcept
	{
		return (contains(member) && m_slots[member.slot].syncGroup && enqueue({ Operation::StopGroup, member.slot, frame }));
	}

	bool AudioPlayback::queueCrossfade(const VoiceID outgoing, const VoiceID incoming, const uint64 begin, const uint64 end,
		const float targetGain, const FadeOutAction action) noexcept
	{
		const auto op = ((action == FadeOutAction::Stop) ? Operation::CrossfadeAndStop : Operation::Crossfade);
		return ((outgoing != incoming) && (begin <= end) && contains(outgoing) && contains(incoming)
			&& enqueue({ op, outgoing.slot, begin, end, targetGain, incoming.slot }));
	}

	Optional<AudioPlayback::VoiceID> AudioPlayback::reserve(Track track, const uint64 startFrame, const uint64 syncGroup,
		std::shared_ptr<AudioMixer::TrackControl> control) noexcept
	{
		for (uint32 i = 0; i < m_maxVoices; ++i)
		{
			const uint32 index = m_nextSlot;
			m_nextSlot = ((index + 1 == m_maxVoices) ? 0 : (index + 1));
			auto& slot = m_slots[index];
			if (not slot.progress.finished.load(std::memory_order_acquire))
			{
				continue;
			}

			if (not enqueue({ Operation::Play, index, startFrame }))
			{
				return none;
			}

			// submit() までは合成側に見えない。音源を保持してから公開する。
			slot.release();
			slot.track = std::move(track);
			slot.control = std::move(control);
			slot.syncGroup = syncGroup;
			Snapshot pending;
			pending.controls = slot.track.controls;
			if (const auto& stream = slot.track.stream)
			{
				stream->m_reserved = true;
				pending.sourceSampleRate = stream->sourceSampleRate();
				if (not slot.control)
				{
					pending.sourceFrame = stream->sourcePositionFrames(stream->m_resumeFraction);
				}
			}
			if (slot.control)
			{
				pending.sourceFrame = slot.control->initialFrame;
			}
			slot.progress.publish(pending);
			slot.progress.finished.store(false, std::memory_order_relaxed);
			return VoiceID{ index, ++slot.generation };
		}

		return none;
	}

	bool AudioPlayback::queueSeek(const VoiceID id, const uint64 sourceFrame) noexcept
	{
		if (not contains(id))
		{
			return false;
		}
		const auto& track = m_slots[id.slot].track;
		if (track.stream ? (not track.stream->canSeek(sourceFrame)) : (track.wave->size() < sourceFrame))
		{
			return false;
		}
		return enqueue({ Operation::Seek, id.slot, sourceFrame });
	}

	bool AudioPlayback::queueRestart(const VoiceID id) noexcept
	{
		return (contains(id) && enqueue({ Operation::Restart, id.slot, 0 }));
	}

	bool AudioPlayback::queuePause(const VoiceID id, const uint64 frame) noexcept
	{
		return (contains(id) && enqueue({ Operation::Pause, id.slot, frame }));
	}

	bool AudioPlayback::queueResume(const VoiceID id, const uint64 frame) noexcept
	{
		return (contains(id) && enqueue({ Operation::Resume, id.slot, frame }));
	}

	bool AudioPlayback::queueMute(const VoiceID id, const bool muted) noexcept
	{
		return (contains(id) && enqueue({ (muted ? Operation::Mute : Operation::Unmute), id.slot, 0 }));
	}

	bool AudioPlayback::queueStop(const VoiceID id, const uint64 frame) noexcept
	{
		return (contains(id) && enqueue({ Operation::Stop, id.slot, frame }));
	}

	bool AudioPlayback::queueExitLoop(const VoiceID id) noexcept
	{
		return (contains(id) && enqueue({ Operation::ExitLoop, id.slot, 0 }));
	}

	bool AudioPlayback::queueGain(const VoiceID id, const float target, const uint64 begin, const uint64 end) noexcept
	{
		return ((begin <= end) && contains(id) && enqueue({ Operation::Gain, id.slot, begin, end, target }));
	}

	bool AudioPlayback::queueVolume(const VoiceID id, const float volume) noexcept
	{
		return (AudioMixer::ValidVolume(volume) && contains(id) && enqueue({ Operation::Volume, id.slot, 0, 0, volume }));
	}

	bool AudioPlayback::queuePan(const VoiceID id, const float pan) noexcept
	{
		return (AudioMixer::ValidPan(pan) && contains(id) && enqueue({ Operation::Pan, id.slot, 0, 0, pan }));
	}

	bool AudioPlayback::queueSpeed(const VoiceID id, const float speed) noexcept
	{
		return (AudioMixer::ValidSpeed(speed) && contains(id) && AudioMixer::SupportsSpeed(m_slots[id.slot].track.stream.get(), speed)
			&& enqueue({ Operation::Speed, id.slot, 0, 0, speed }));
	}

	bool AudioPlayback::queueBus(const VoiceID id, const uint32 bus) noexcept
	{
		return ((bus < AudioMixer::BusCount) && contains(id) && enqueue({ Operation::Bus, id.slot, 0, 0, 0, bus }));
	}

	bool AudioPlayback::queueBusGain(const uint32 bus, const float target, const uint64 begin, const uint64 end) noexcept
	{
		return ((bus <= AudioMixer::MasterBus) && AudioMixer::ValidVolume(target) && (begin <= end)
			&& enqueue({ Operation::BusGain, bus, begin, end, target }));
	}

	bool AudioPlayback::queueBusMute(const uint32 bus, const bool muted) noexcept
	{
		return ((bus <= AudioMixer::MasterBus) && enqueue({ (muted ? Operation::BusMute : Operation::BusUnmute), bus, 0 }));
	}

	void AudioPlayback::submit() noexcept
	{
		m_published.store(m_write, std::memory_order_release);
	}

	void AudioPlayback::discard() noexcept
	{
		const size_t first = m_published.load(std::memory_order_relaxed);
		for (size_t i = first; i != m_write; i = next(i))
		{
			const auto& command = m_commands[i];
			if (command.op == Operation::Play)
			{
				auto& slot = m_slots[command.target];
				auto cancelled = slot.progress.read();
				cancelled.state = VoiceState::Stopped;
				slot.progress.publish(cancelled);
				slot.progress.finished.store(true, std::memory_order_relaxed);
				slot.release();
			}
		}
		m_write = first;
	}

	Optional<AudioPlayback::Snapshot> AudioPlayback::snapshot(const VoiceID id) const noexcept
	{
		if ((id.slot >= m_maxVoices) || (id.generation == 0) || (m_slots[id.slot].generation != id.generation))
		{
			return none;
		}
		return m_slots[id.slot].progress.read();
	}

	bool AudioPlayback::contains(const VoiceID id) const noexcept
	{
		return ((id.slot < m_maxVoices) && (m_slots[id.slot].generation == id.generation)
			&& (not m_slots[id.slot].progress.finished.load(std::memory_order_acquire)));
	}

	void AudioPlayback::collect() noexcept
	{
		for (uint32 i = 0; i < m_maxVoices; ++i)
		{
			auto& slot = m_slots[i];
			if ((slot.track.wave || slot.track.stream) && slot.progress.finished.load(std::memory_order_acquire))
			{
				slot.release();
			}
		}
	}

	bool AudioPlayback::apply(const Command& command) noexcept
	{
		const uint64 begin = Max(command.begin, m_mixer.positionFrames());
		const auto voice = [&]() noexcept { return m_slots[command.target].voice; };

		// 枠の再利用後も、以前の停止・音量指示は次の Play より必ず先に届く。
		// 新しい Play を受け取るまでは、終了済みの ID をそのまま使う。
		switch (command.op)
		{
		case Operation::Play:
		{
			auto& slot = m_slots[command.target];
			const auto& track = slot.track;
			const WaveView wave = (track.wave ? WaveView{ *track.wave } : WaveView{});
			const AudioMixer::Playback playback{ begin, track.gain, track.loop, track.controls };
			// ここでミキサー ID を固定する。先読み中に元の枠が再利用されても別の音には遷移しない。
			const auto outgoing = ((slot.control && slot.control->transition)
				? m_slots[slot.control->transition->sourceSlot].voice : AudioMixer::VoiceID::Invalid);
			slot.voice = m_mixer.addVoice(wave, track.stream.get(), playback, &slot.progress, slot.syncGroup, slot.control.get(), outgoing);
			if (slot.voice == AudioMixer::VoiceID::Invalid)
			{
				slot.progress.publish({ VoiceState::Failed });
				slot.progress.finished.store(true, std::memory_order_release);
				return false;
			}
			return true;
		}
		case Operation::Crossfade:
		case Operation::CrossfadeAndStop:
			return m_mixer.crossfade(voice(), m_slots[command.destination].voice, begin, Max(begin, command.end), command.value,
				((command.op == Operation::CrossfadeAndStop) ? FadeOutAction::Stop : FadeOutAction::KeepPlaying));
		case Operation::Seek:
		case Operation::Restart:
			return m_mixer.seek(voice(), command.begin, (command.op == Operation::Restart));
		case Operation::Pause:
			return m_mixer.pause(voice(), begin);
		case Operation::Resume:
			return m_mixer.resume(voice(), begin);
		case Operation::PauseGroup:
		case Operation::ResumeGroup:
			return m_mixer.setGroupPaused(voice(), begin, (command.op == Operation::PauseGroup));
		case Operation::StopGroup:
			return m_mixer.stopGroup(voice(), begin);
		case Operation::Mute:
		case Operation::Unmute:
			return m_mixer.mute(voice(), (command.op == Operation::Mute));
		case Operation::Stop:
			return m_mixer.stop(voice(), begin);
		case Operation::ExitLoop:
			return m_mixer.exitLoop(voice());
		case Operation::Gain:
			return m_mixer.setGain(voice(), command.value, begin, Max(begin, command.end));
		case Operation::Volume:
			return m_mixer.setVolume(voice(), command.value);
		case Operation::Pan:
			return m_mixer.setPan(voice(), command.value);
		case Operation::Speed:
			return m_mixer.setSpeed(voice(), command.value);
		case Operation::Bus:
			return m_mixer.setBus(voice(), command.destination);
		case Operation::BusGain:
			return m_mixer.setBusGain(command.target, command.value, begin, Max(begin, command.end));
		case Operation::BusMute:
		case Operation::BusUnmute:
			return m_mixer.muteBus(command.target, (command.op == Operation::BusMute));
		}
		return false;
	}

	void AudioPlayback::render(float* const output, const uint32 frames, AudioMixer::BusControls* const buses) noexcept
	{
		if (frames == 0)
		{
			return;
		}

		size_t read = m_read.load(std::memory_order_relaxed);
		const size_t end = m_published.load(std::memory_order_acquire);
		if (read != end)
		{
			uint64 rejected = 0;
			do
			{
				if (not apply(m_commands[read]))
				{
					++rejected;
				}
				read = next(read);
			} while (read != end);
			if (rejected)
			{
				m_rejected.fetch_add(rejected, std::memory_order_relaxed);
			}
			m_read.store(read, std::memory_order_release);
		}

		if (buses)
		{
			m_mixer.applyBusControls(*buses);
		}
		m_mixer.render(output, frames);
		m_position.store(m_mixer.positionFrames(), std::memory_order_release);
	}
}
