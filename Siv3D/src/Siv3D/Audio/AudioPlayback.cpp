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
		if (stream)
		{
			stream->m_reserved = false;
			stream.reset();
		}
		source.reset();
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

	Optional<AudioPlayback::VoiceID> AudioPlayback::queuePlay(const std::shared_ptr<const Wave>& source, const AudioMixer::Playback playback) noexcept
	{
		if ((not source) || source->empty() || (source->sampleRate() != AudioMixer::SampleRate)
			|| (playback.loop && (not playback.loop->isValid(source->size()))))
		{
			return none;
		}

		const auto id = reserve({ Operation::Play, 0, playback.startFrame, 0, playback.gain, source.get() });
		if (id)
		{
			m_slots[id->slot].source = source;
			m_slots[id->slot].loop = playback.loop;
		}
		return id;
	}

	Optional<AudioPlayback::VoiceID> AudioPlayback::queueStream(const std::shared_ptr<AudioStream>& stream, const uint64 startFrame, const float gain) noexcept
	{
		if ((not stream) || stream->m_reserved || stream->seekPending())
		{
			return none;
		}

		const auto id = reserve({ Operation::Play, 0, startFrame, 0, gain, nullptr, stream.get() });
		if (id)
		{
			stream->m_reserved = true;
			m_slots[id->slot].stream = stream;
		}
		return id;
	}

	Optional<AudioPlayback::VoiceID> AudioPlayback::reserve(Command command) noexcept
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

			command.slot = index;
			if (not enqueue(command))
			{
				return none;
			}

			// submit() までは合成側に見えない。音源を保持してから公開する。
			slot.release();
			Snapshot pending;
			if (command.stream)
			{
				pending.sourceSampleRate = command.stream->sourceSampleRate();
				pending.sourceFrame = command.stream->sourcePositionFrames();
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
		const auto& slot = m_slots[id.slot];
		if (slot.stream ? (not slot.stream->canSeek(sourceFrame)) : (slot.source->size() < sourceFrame))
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
				auto& slot = m_slots[command.slot];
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
			if ((slot.source || slot.stream) && slot.progress.finished.load(std::memory_order_acquire))
			{
				slot.release();
			}
		}
	}

	bool AudioPlayback::apply(const Command& command) noexcept
	{
		auto& slot = m_slots[command.slot];
		const uint64 begin = Max(command.begin, m_mixer.positionFrames());

		// 枠の再利用後も、以前の停止・音量指示は次の Play より必ず先に届く。
		// 新しい Play を受け取るまでは、終了済みの ID をそのまま使う。
		switch (command.op)
		{
		case Operation::Play:
			slot.voice = (command.stream
				? m_mixer.playStream(*command.stream, begin, command.gain, &slot.progress)
				: m_mixer.play(*command.source, { begin, command.gain, slot.loop }, &slot.progress));
			if (slot.voice == AudioMixer::VoiceID::Invalid)
			{
				slot.progress.publish({ VoiceState::Failed });
				slot.progress.finished.store(true, std::memory_order_release);
				return false;
			}
			return true;
		case Operation::Seek:
		case Operation::Restart:
			return m_mixer.seek(slot.voice, command.begin, (command.op == Operation::Restart));
		case Operation::Pause:
			return m_mixer.pause(slot.voice, begin);
		case Operation::Resume:
			return m_mixer.resume(slot.voice, begin);
		case Operation::Mute:
		case Operation::Unmute:
			return m_mixer.mute(slot.voice, (command.op == Operation::Mute));
		case Operation::Stop:
			return m_mixer.stop(slot.voice, begin);
		case Operation::ExitLoop:
			return m_mixer.exitLoop(slot.voice);
		case Operation::Gain:
			return m_mixer.setGain(slot.voice, command.gain, begin, Max(begin, command.end));
		}
		return false;
	}

	void AudioPlayback::render(float* const output, const uint32 frames) noexcept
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

		m_mixer.render(output, frames);
		m_position.store(m_mixer.positionFrames(), std::memory_order_release);
	}
}
