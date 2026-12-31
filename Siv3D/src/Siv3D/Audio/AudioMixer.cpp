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

# include "AudioMixer.hpp"
# include "AudioStream.hpp"
# include <Siv3D/detail/WaveTime.hpp>
# include <algorithm>
# include <cmath>
# include <numbers>

namespace s3d::detail
{
	static_assert(std::atomic<uint8>::is_always_lock_free);

	AudioMixer::AudioMixer(const size_t maxVoices, const uint64 firstFrame)
		: m_maxVoices{ maxVoices }
		, m_position{ firstFrame }
		, m_busStorage{ std::make_unique_for_overwrite<float[]>((BusCount - 1) * 2 * BlockFrames) }
	{
		m_voices.reserve(maxVoices);
	}

	bool AudioMixer::contains(const VoiceID id) const noexcept
	{
		return (std::ranges::find(m_voices, id, &Voice::id) != m_voices.end());
	}

	bool AudioMixer::ValidWave(const WaveView source, const Optional<AudioLoop>& loop) noexcept
	{
		return ((not source.empty()) && (source.sampleRate() == SampleRate) && ((not loop) || loop->isValid(source.size())));
	}

	bool AudioMixer::HasSpeedBuffer(const AudioStream& stream) noexcept
	{
		return (MinSpeedBuffer <= stream.capacity());
	}

	bool AudioMixer::Controls::isValid() const noexcept
	{
		return (ValidVolume(volume) && ValidPan(pan) && ValidSpeed(speed) && (bus < BusCount));
	}

	AudioMixer::VoiceID AudioMixer::play(const WaveView source, const Playback playback, Progress* const progress) noexcept
	{
		if ((not ValidWave(source, playback.loop)) || (not playback.controls.isValid()))
		{
			return VoiceID::Invalid;
		}
		return addVoice(source, nullptr, playback, progress, 0);
	}

	AudioMixer::VoiceID AudioMixer::addVoice(const WaveView source, AudioStream* const stream, const Playback playback,
		Progress* const progress, const uint64 syncGroup, TrackControl* const control) noexcept
	{
		if ((playback.startFrame < m_position) || (m_voices.size() == m_maxVoices))
		{
			return VoiceID::Invalid;
		}
		const auto id = static_cast<VoiceID>(++m_lastID);
		Voice voice{ id, source, playback.startFrame, { playback.gain, playback.gain }, progress, stream, syncGroup, playback.controls, control };
		if (control && control->transition)
		{
			// 元の枠に別の Play が届く前に、切り替え元の再生 ID を固定する。
			voice.outgoing = control->transition->source->voice;
			voice.transitionFailed = (voice.outgoing == VoiceID::Invalid);
		}
		voice.volume = { playback.controls.volume, playback.controls.volume };
		if (stream)
		{
			voice.fraction = static_cast<uint64>(stream->m_resumeFraction * Voice::Unit);
		}
		if (playback.loop)
		{
			voice.loop = *playback.loop;
		}
		if ((not stream) && (control || playback.loop))
		{
			voice.setCursor(control ? static_cast<size_t>(control->initialFrame) : 0);
		}
		m_voices.push_back(voice);
		return id;
	}

	bool AudioMixer::stop(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position))
		{
			return false;
		}

		stopVoice(it, frame);
		return true;
	}

	void AudioMixer::stopVoice(const Array<Voice>::iterator it, const uint64 frame) noexcept
	{
		if ((frame == m_position) || (frame <= it->start))
		{
			it->publish(VoiceState::Stopped, m_position);
			m_voices.erase(it);
		}
		else
		{
			it->stop = Min(it->stop, frame);
		}
	}

	bool AudioMixer::stopGroup(const VoiceID member, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, member, &Voice::id);
		if ((it == m_voices.end()) || (not it->linkedGroup()) || (frame < m_position))
		{
			return false;
		}

		// 同期メンバーの開始時刻は共通。即時停止・開始前の取り消しでも一度だけ詰める。
		const uint64 group = it->linkedGroup();
		if ((frame == m_position) || (frame <= it->start))
		{
			m_voices.erase_all_if([group, frame](const Voice& voice)
			{
				if (voice.linkedGroup() != group)
				{
					return false;
				}
				voice.publish(VoiceState::Stopped, frame);
				return true;
			});
		}
		else
		{
			for (auto& voice : m_voices)
			{
				if (voice.linkedGroup() == group)
				{
					voice.stop = Min(voice.stop, frame);
				}
			}
		}
		return true;
	}

	bool AudioMixer::Voice::canPause(const uint64 frame) const noexcept
	{
		return ((frame < stopFrame()) && ((pauseAt == Never) || ((pauseAt <= frame) && (frame < resumeAt))));
	}

	void AudioMixer::Voice::clearPause() noexcept
	{
		pauseAt = resumeAt = Never;
		groupPause = false;
	}

	void AudioMixer::Voice::resume(const uint64 now, const uint64 frame) noexcept
	{
		// 現在位置までの一時停止時間は合成済み。以降の予約を同じバッチで受け付ける。
		if ((frame == now) || (frame <= pauseAt))
		{
			clearPause();
		}
		else
		{
			resumeAt = frame;
		}
	}

	bool AudioMixer::pause(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position) || it->groupPause || (not it->canPause(frame)))
		{
			return false;
		}
		it->pauseAt = Min(it->pauseAt, frame);
		return true;
	}

	bool AudioMixer::resume(const VoiceID id, const uint64 frame) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (frame < m_position) || it->groupPause || (it->stopFrame() <= frame))
		{
			return false;
		}
		it->resume(m_position, frame);
		return true;
	}

	bool AudioMixer::setGroupPaused(const VoiceID member, const uint64 frame, const bool paused) noexcept
	{
		const auto it = std::ranges::find(m_voices, member, &Voice::id);
		if ((it == m_voices.end()) || (not it->linkedGroup()) || (frame < m_position))
		{
			return false;
		}

		// 個別の一時停止予約を上書きしない。離脱済みの音源は検査にも適用にも含めない。
		const uint64 group = it->linkedGroup();
		for (const auto& voice : m_voices)
		{
			if (voice.linkedGroup() != group)
			{
				continue;
			}
			const bool individual = ((voice.pauseAt != Voice::Never) && (not voice.groupPause));
			if (individual || (paused && (not voice.canPause(frame))))
			{
				return false;
			}
		}
		for (auto& voice : m_voices)
		{
			if (voice.linkedGroup() != group)
			{
				continue;
			}
			if (paused)
			{
				voice.pauseAt = Min(voice.pauseAt, frame);
				voice.groupPause = true;
			}
			else
			{
				voice.resume(m_position, frame);
			}
		}
		return true;
	}

	bool AudioMixer::mute(const VoiceID id, const bool muted) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it == m_voices.end())
		{
			return false;
		}
		it->muted = muted;
		return true;
	}

	bool AudioMixer::setVolume(const VoiceID id, const float volume) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (not ValidVolume(volume)))
		{
			return false;
		}
		it->controls.volume = volume;
		return true;
	}

	bool AudioMixer::setPan(const VoiceID id, const float pan) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (not ValidPan(pan)))
		{
			return false;
		}
		it->controls.pan = pan;
		return true;
	}

	bool AudioMixer::setSpeed(const VoiceID id, const float speed) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (not ValidSpeed(speed)))
		{
			return false;
		}

		const uint64 group = it->linkedGroup();
		if (not group)
		{
			if (not SupportsSpeed(it->stream, speed))
			{
				return false;
			}
			it->controls.speed = speed;
			return true;
		}

		// 同期中の全員が対応するときだけ変更する。個別操作で離脱した音源は除く。
		for (const auto& voice : m_voices)
		{
			if ((voice.linkedGroup() == group) && (not SupportsSpeed(voice.stream, speed)))
			{
				return false;
			}
		}
		for (auto& voice : m_voices)
		{
			if (voice.linkedGroup() == group)
			{
				voice.controls.speed = speed;
			}
		}
		return true;
	}

	bool AudioMixer::setBus(const VoiceID id, const uint32 bus) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (BusCount <= bus))
		{
			return false;
		}
		it->controls.bus = bus;
		return true;
	}

	bool AudioMixer::setBusGain(const uint32 bus, const float target, const uint64 begin, const uint64 end) noexcept
	{
		if ((MasterBus < bus) || (not ValidVolume(target)))
		{
			return false;
		}
		if (const auto gain = m_buses[bus].gain.plan(target, m_position, begin, end))
		{
			m_buses[bus].gain = *gain;
			return true;
		}
		return false;
	}

	bool AudioMixer::muteBus(const uint32 bus, const bool muted) noexcept
	{
		if (MasterBus < bus)
		{
			return false;
		}
		m_buses[bus].muted = muted;
		return true;
	}

	Optional<uint64> AudioMixer::FadeFrames(const Duration duration) noexcept
	{
		const double frames = (duration.count() * SampleRate);
		if ((0 <= frames) && (frames < static_cast<double>(std::numeric_limits<int64>::max())))
		{
			return RoundWaveFrames(frames);
		}
		return none;
	}

	void AudioMixer::applyBusControls(BusControls& controls) noexcept
	{
		for (size_t i = 0; i < controls.size(); ++i)
		{
			auto& control = controls[i];
			if (const auto* request = control.requests.readUpdate())
			{
				auto& bus = m_buses[i];
				// 明示的なコマンドで設定したもう一方の値やフェードを上書きしない。
				if (bus.muteSerial != request->muteSerial)
				{
					bus.muted = request->muted;
					bus.muteSerial = request->muteSerial;
				}
				if (bus.gain.applyVolume(request->volume, request->target, m_position, bus.volumeSerial))
				{
					control.applied.publish({ bus.volumeSerial, bus.gain.end });
				}
			}
		}
	}

	bool AudioMixer::seek(const VoiceID id, const uint64 sourceFrame, const bool restart) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if ((it == m_voices.end()) || (it->stream ? (not it->stream->canSeek(sourceFrame)) : (it->source.size() < sourceFrame)))
		{
			return false;
		}
		it->seek(sourceFrame, restart);
		return true;
	}

	void AudioMixer::Voice::seek(const uint64 sourceFrame, const bool restart) noexcept
	{
		if (stream)
		{
			// 同じバッチ内の再移動・ループ解除を反映してから、最後の要求だけを復号側へ渡す。
			submitSeek = true;
			exitAfterSeek = false;
			seekTarget = sourceFrame;
		}
		else
		{
			setCursor(static_cast<size_t>(sourceFrame));
		}
		fraction = 0;
		if ((not control) || (not control->group))
		{
			detach();
		}
		if (restart)
		{
			elapsed = 0;
			clearPause();
		}
	}

	bool AudioMixer::exitLoop(const VoiceID id) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it == m_voices.end())
		{
			return false;
		}

		it->exitLoop();
		if ((not it->stream) && (it->cursor == it->source.size()))
		{
			it->publish(VoiceState::Ended, m_position);
			m_voices.erase(it);
		}
		return true;
	}

	void AudioMixer::Voice::exitLoop() noexcept
	{
		if (submitSeek)
		{
			exitAfterSeek = true;
		}
		else if (stream)
		{
			stream->requestLoopExit();
		}
		else
		{
			boundary = source.size();
			repeats = 0;
		}
	}

	bool AudioMixer::Gain::applyVolume(const VolumeChange& change, const float target, const uint64 now, uint64& applied) noexcept
	{
		if (applied == change.serial)
		{
			return false;
		}
		if ((applied < change.stepSerial) && change.frames)
		{
			*this = { change.step, change.step };
		}
		fade(target, now, change.frames);
		applied = change.serial;
		return true;
	}

	float AudioMixer::Gain::interpolate(const uint64 frame) const noexcept
	{
		const double offset = (step * static_cast<double>(frame - begin));
		if (curve == AudioFadeCurve::EqualPower)
		{
			// 途中で別の層へ切り替えるときも、既存の各層のパワーから連続して補間する。
			if (to == 0)
			{
				return static_cast<float>(from * std::cos(offset));
			}
			const double s = std::sin(offset);
			const double a = (from * from);
			return static_cast<float>(std::sqrt(a + (to * to - a) * s * s));
		}
		return static_cast<float>(from + offset);
	}

	void AudioMixer::Gain::fade(const float target, const uint64 now, const uint64 duration, const AudioFadeCurve shape) noexcept
	{
		const float initial = at(now);
		if ((not duration) || (initial == target))
		{
			*this = { target, target };
			return;
		}
		const double range = ((shape == AudioFadeCurve::EqualPower) ? (std::numbers::pi / 2) : (static_cast<double>(target) - initial));
		*this = { initial, target, now, now + duration, range / static_cast<double>(duration), shape };
	}

	float AudioMixer::Gain::at(const uint64 frame) const noexcept
	{
		if (frame < begin)
		{
			return from;
		}
		if (end <= frame)
		{
			return to;
		}
		return interpolate(frame);
	}

	void AudioMixer::Gain::hold(const uint64 beginFrame, const uint64 endFrame) noexcept
	{
		const uint64 first = Max(beginFrame, begin);
		if ((first < end) && (first < endFrame))
		{
			const uint64 duration = (endFrame - first);
			begin += duration;
			end += duration;
		}
	}

	Optional<AudioMixer::Gain> AudioMixer::Gain::plan(const float target, const uint64 now, const uint64 beginFrame, const uint64 endFrame) const noexcept
	{
		if ((beginFrame < now) || (endFrame < beginFrame) || ((now < end) && (beginFrame != now)))
		{
			return none;
		}
		const float initial = at(now);
		const double slope = ((beginFrame == endFrame) ? 0.0 : ((static_cast<double>(target) - initial) / static_cast<double>(endFrame - beginFrame)));
		return Gain{ initial, target, beginFrame, endFrame, slope };
	}

	Optional<AudioMixer::Gain> AudioMixer::Voice::planGain(const float target, const uint64 now, const uint64 begin, const uint64 end) const noexcept
	{
		if ((begin < Max(start, now)) || (stopFrame() <= begin))
		{
			return none;
		}

		if ((not stream) && (repeats == 0))
		{
			const uint64 first = Max(start, now);
			if ((boundary - cursor) <= sourceOffset(begin - first - pausedBetween(first, begin)))
			{
				return none;
			}
		}

		return gain.plan(target, now, begin, end);
	}

	void AudioMixer::Voice::replaceGain(const Gain next, const bool stopAtEnd) noexcept
	{
		// 予約済みの停止は新しいフェードに付け替えず、置き換え時点の終端に残す。
		stop = stopFrame();
		gain = next;
		stopAfterFade = stopAtEnd;
	}

	void AudioMixer::Voice::detach() noexcept
	{
		stop = stopFrame();
		stopAfterFade = false;
		groupPause = false;
		detached = true;
	}

	bool AudioMixer::setGain(const VoiceID id, const float target, const uint64 begin, const uint64 end) noexcept
	{
		const auto it = std::ranges::find(m_voices, id, &Voice::id);
		if (it != m_voices.end())
		{
			if (const auto gain = it->planGain(target, m_position, begin, end))
			{
				it->replaceGain(*gain);
				return true;
			}
		}
		return false;
	}

	bool AudioMixer::crossfade(const VoiceID outgoing, const VoiceID incoming, const uint64 begin, const uint64 end,
		const float targetGain, const FadeOutAction action) noexcept
	{
		const auto out = std::ranges::find(m_voices, outgoing, &Voice::id);
		const auto in = std::ranges::find(m_voices, incoming, &Voice::id);
		if ((out == in) || (out == m_voices.end()) || (in == m_voices.end()))
		{
			return false;
		}

		// 既存の予約と片側だけが競合しても、もう一方のゲインや停止時刻を変更しない。
		const auto fadeOut = out->planGain(0.0f, m_position, begin, end);
		const auto fadeIn = in->planGain(targetGain, m_position, begin, end);
		if ((not fadeOut) || (not fadeIn) || (not out->canTransition(m_position, begin, end))
			|| (not in->canTransition(m_position, begin, end)))
		{
			return false;
		}

		const bool stopAtEnd = (action == FadeOutAction::Stop);
		const bool followFade = (stopAtEnd && out->linkedGroup() && (begin < end));
		out->replaceGain(*fadeOut, followFade);
		in->replaceGain(*fadeIn);
		if (stopAtEnd && (not followFade))
		{
			stopVoice(out, end);
		}
		return true;
	}

	bool AudioMixer::Voice::canTransition(const uint64 now, const uint64 begin, const uint64 end) const noexcept
	{
		// 即時切り替えでも切り替え先の最初の 1 フレームが必要。
		const uint64 until = (end + (begin == end));
		if ((stopFrame() < until) || (seekTarget != Never) || ((pauseAt < until) && (begin < resumeAt)))
		{
			return false;
		}

		// 既知の終端を越える切り替えを避ける。反復回数との積は取らない。
		const uint64 first = Max(now, start);
		const uint64 last = sourceOffset(until - first - pausedBetween(first, until) - 1);
		if (stream)
		{
			const auto status = stream->status();
			return ((status == AudioReadStatus::Data)
				|| ((status == AudioReadStatus::End) && (last < stream->bufferedFrames())));
		}
		const uint64 remaining = (source.size() - cursor);
		if ((last < remaining) || (not repeats))
		{
			return true;
		}
		return (*repeats && (((last - remaining) / (boundary - loop.begin)) < *repeats));
	}

	void AudioMixer::Voice::setCursor(const size_t frame) noexcept
	{
		cursor = frame;
		const auto loopEnd = static_cast<size_t>(loop.end.value_or(source.size()));
		repeats = ((frame < loopEnd) ? loop.repeats : Optional<uint64>{ 0 });
		boundary = ((repeats == 0) ? source.size() : loopEnd);
	}

	uint64 AudioMixer::Voice::pausedBetween(const uint64 begin, const uint64 end) const noexcept
	{
		const uint64 from = Max(begin, pauseAt);
		const uint64 to = Min(end, resumeAt);
		return ((from < to) ? (to - from) : 0);
	}

	uint64 AudioMixer::Voice::sourceOffset(const uint64 frames) const noexcept
	{
		// 長い予約時刻を固定小数点に変換するときは、積を上位と下位に分ける。
		const uint64 step = static_cast<uint64>(controls.speed * Unit);
		const uint64 low = (((frames % Unit) * step + fraction) / Unit);
		const uint64 high = (frames / Unit);
		return (((Never - low) / step < high) ? Never : (high * step + low));
	}

	uint32 AudioMixer::Voice::outputFrames(const size_t ready, const uint32 requested, const bool terminal) const noexcept
	{
		if ((controls.speed == 1.0f) && (fraction == 0))
		{
			return static_cast<uint32>(Min<size_t>(ready, requested));
		}
		if ((not ready) || (not requested))
		{
			return 0;
		}
		if (requested * MinSpeedBuffer < ready)
		{
			return requested;
		}

		const uint64 step = static_cast<uint64>(controls.speed * Unit);
		const uint64 length = (ready * Unit - fraction);
		if (terminal)
		{
			// 末尾では最後の値を保持し、残りの端数まで出力する。
			return static_cast<uint32>(Min<uint64>(requested, ((length + step - 1) / step)));
		}

		// 補間に必要な右隣と、出力後に読み飛ばす入力の両方が届くまで待つ。
		const uint64 samples = ((length + step < Unit) ? 0 : ((length + step - Unit) / step));
		const uint64 advances = ((length + Unit - 1) / step);
		return static_cast<uint32>(Min<uint64>(requested, Min(samples, advances)));
	}

	AudioMixer::Voice::GroupFrames AudioMixer::Voice::groupFrames(const uint32 requested, const bool selected) const noexcept
	{
		size_t remaining;
		if (stream)
		{
			const auto buffer = stream->readBuffer();
			if (buffer.status == AudioReadStatus::Data)
			{
				const uint32 count = outputFrames(buffer.size(), requested, false);
				if (count < requested)
				{
					stream->countUnderrun(requested - count);
				}
				return{ count };
			}
			if (not selected)
			{
				return{ requested };
			}
			remaining = buffer.size();
		}
		else
		{
			if ((not selected) || (not repeats))
			{
				return{ requested };
			}
			remaining = (source.size() - cursor);
			if (*repeats)
			{
				// このブロックで消費し切れる反復だけを足す。大きな回数との積は取らない。
				const size_t length = (boundary - loop.begin);
				const size_t maxInput = (requested * MinSpeedBuffer);
				if ((maxInput < remaining) || (((maxInput - remaining) / length) < *repeats))
				{
					return{ requested };
				}
				remaining += (length * *repeats);
			}
		}

		// ちょうどブロックの末尾で終わる場合と、次のフレームもある場合を区別する。
		const uint32 count = outputFrames(remaining, (requested + 1), true);
		return{ Min(count, requested), (count <= requested) };
	}

	AudioMixer::VoiceState AudioMixer::Voice::mix(float* output, uint64 begin, const uint64 end) noexcept
	{
		const StereoSampleFloat32 balance{ (1 - Max(controls.pan, 0.0f)), (1 + Min(controls.pan, 0.0f)) };
		const bool changing = (control && ((begin < volume.end) || (begin < transport.end)));
		const auto levels = (balance * (controls.volume * transport.to * groupVolume));
		const uint64 step = static_cast<uint64>(controls.speed * Unit);
		const auto mixFrames = [&](const size_t count, const auto sample)
		{
			const uint64 first = begin;
			const uint64 limit = (first + count);
			elapsed += count;
			if (muted || ((not changing) && (controls.volume == 0.0f)))
			{
				begin = limit;
				output += (2 * count);
				return;
			}
			size_t i = 0;
			const auto mixUntil = [&](const uint64 until, const auto weight)
			{
				const size_t last = (until - first);
				for (; i < last; ++i)
				{
					const auto value = sample(i);
					const auto g = weight(first + i);
					output[2 * i] += (value.left * g.left);
					output[2 * i + 1] += (value.right * g.right);
				}
				begin = until;
			};
			if (changing)
			{
				mixUntil(limit, [&](const uint64 frame)
				{
					return (balance * (volume.at(frame) * transport.at(frame) * groupVolume * gain.at(frame)));
				});
				output += (2 * count);
				return;
			}
			// フェードの前後は左右の係数を区間ごとに一度だけ計算する。
			if (begin < gain.begin)
			{
				mixUntil(Min(limit, gain.begin), [g = (levels * gain.from)](uint64) { return g; });
			}
			if (begin < gain.end)
			{
				mixUntil(Min(limit, gain.end), [this, levels](const uint64 frame) { return (levels * gain.interpolate(frame)); });
			}
			mixUntil(limit, [g = (levels * gain.to)](uint64) { return g; });
			output += (2 * count);
		};

		const auto mixSpan = [&](const std::span<const StereoSampleFloat32> input)
		{
			mixFrames(input.size(), [input](const size_t i) { return input[i]; });
		};
		const auto mixVariable = [&](const uint32 count, const auto& input, const size_t size, const StereoSampleFloat32& next)
		{
			mixFrames(count, [&](const size_t i)
			{
				const uint64 phase = (fraction + i * step);
				const size_t index = (phase / Unit);
				const auto a = input[index];
				if ((phase % Unit) == 0)
				{
					return a;
				}
				const auto b = ((index + 1 < size) ? input[index + 1] : next);
				return a.lerp(b, (static_cast<float>(phase % Unit) / Unit));
			});
			const uint64 advanced = (fraction + count * step);
			fraction = (advanced % Unit);
			return (advanced / Unit);
		};

		if (stream)
		{
			const auto buffer = stream->readBuffer();
			const bool terminal = (buffer.status != AudioReadStatus::Data);
			const auto requested = static_cast<uint32>(end - begin);
			const uint32 count = outputFrames(buffer.size(), requested, terminal);
			size_t consumed = count;
			if (count)
			{
				if ((step == Unit) && (fraction == 0))
				{
					const size_t first = Min<size_t>(count, buffer.first.size());
					mixSpan(buffer.first.first(first));
					if (first < count)
					{
						mixSpan(buffer.second.first(count - first));
					}
				}
				else
				{
					consumed = Min<size_t>(buffer.size(), mixVariable(count, buffer, buffer.size(), buffer[buffer.size() - 1]));
				}
				stream->consume(buffer, consumed);
			}
			if (terminal && (consumed == buffer.size()))
			{
				return ((buffer.status == AudioReadStatus::Error) ? VoiceState::Failed : VoiceState::Ended);
			}
			if (count < requested)
			{
				stream->countUnderrun(requested - count);
				return VoiceState::Starved;
			}
			return VoiceState::Playing;
		}

		const auto wrap = [&]()
		{
			cursor = (static_cast<size_t>(loop.begin) + (cursor - boundary));
			if (repeats && (--*repeats == 0))
			{
				boundary = source.size();
			}
		};
		while (begin < end)
		{
			if (cursor == boundary)
			{
				wrap();
			}
			const size_t ready = (boundary - cursor);
			const auto count = outputFrames(ready, static_cast<uint32>(end - begin), true);
			if ((step == Unit) && (fraction == 0))
			{
				mixSpan({ source.data() + cursor, count });
				cursor += count;
			}
			else
			{
				// 折り返しをまたぐ補間では次周の先頭、最終周では末尾の値を使う。
				const size_t next = ((repeats != 0) ? static_cast<size_t>(loop.begin) : (boundary - 1));
				const auto samples = std::span{ (source.data() + cursor), ready };
				cursor += mixVariable(count, samples, ready, source[next]);
			}
			// 正確に境界に着いたときは次回の合成までループ解除を受け付ける。
			while (((boundary < cursor) || ((cursor == boundary) && fraction)) && (repeats != 0))
			{
				wrap();
			}
			if ((boundary <= cursor) && (repeats == 0))
			{
				cursor = boundary;
				return VoiceState::Ended;
			}
		}
		return VoiceState::Playing;
	}

	void AudioMixer::Voice::applyTrack(const uint64 now, const TrackControl::GroupRequest* const group) noexcept
	{
		const auto local = control->requests.read();
		const auto& request = (group ? group->transport : local);
		const bool restart = (control->appliedSeek < request.restartSerial);
		if (request.seekSerial != control->appliedSeek)
		{
			const uint64 frame = (group ? WaveSampleIndex(group->position,
				(stream ? stream->sourceSampleRate() : SampleRate), (stream ? stream->sourceFrameCount() : source.size())) : request.frame);
			seek(frame, restart);
			control->appliedSeek = request.seekSerial;
			control->confirmSeek = true;
			control->exited = false;
		}
		if (request.exitLoop && (not control->exited))
		{
			exitLoop();
			control->exited = true;
		}

		controls = local.controls;
		volume.applyVolume(local.volume, controls.volume, now, volumeSerial);
		if (group)
		{
			groupVolume = request.controls.volume;
			controls.speed = request.controls.speed;
			if (layerSerial != group->layerSerial)
			{
				gain.fade((control->layer == group->selected) ? 1.0f : 0.0f, now, group->layerFrames, group->curve);
				layerSerial = group->layerSerial;
			}
		}
		if (fadeSerial != request.fadeSerial)
		{
			mode = request.mode;
			if ((mode == TrackControl::Mode::Play) && (restart || (not fadeSerial)))
			{
				transport = { 0, 0 };
			}
			transport.fade((mode == TrackControl::Mode::Play) ? 1.0f : 0.0f, now, request.fadeFrames);
			fadeSerial = request.fadeSerial;
		}
	}

	void AudioMixer::Voice::holdFades(const uint64 from, const uint64 to) noexcept
	{
		gain.hold(from, to);
		transport.hold(from, to);
		volume.hold(from, to);
	}

	void AudioMixer::Voice::submitStreamSeek() noexcept
	{
		if (submitSeek)
		{
			stream->requestSeek(seekTarget, exitAfterSeek);
			submitSeek = false;
		}
	}

	// 切り替え先の最初の PCM が揃うまで、現在の音は一切変更しない。
	void AudioMixer::beginTransition(Voice& incoming) noexcept
	{
		using Mode = TrackControl::Mode;
		const auto& transition = *incoming.control->transition;
		// 先読みや一時停止中も毎ブロック確認する。再利用された枠で次の曲が終わっても結果を保つ。
		incoming.outgoingEnded |= ((transition.source->lastNaturalEnd == incoming.outgoing)
			&& (transition.source->lastNaturalEndSerial == transition.fadeSerial));
		// 切り替え待ちの間は通常の合成に入らない。一時停止中も移動先の先読みは進める。
		if (incoming.mode != Mode::Stop)
		{
			incoming.submitStreamSeek();
		}
		if (incoming.mode != Mode::Play)
		{
			// 未開始の音にはフェードアウトする PCM がない。停止は先読みを待たない。
			incoming.transport = { 0, 0 };
			return;
		}
		if (incoming.stream)
		{
			const auto ready = incoming.stream->startupStatus(incoming.control->startupFrames);
			if (not ready)
			{
				return;
			}
			if (*ready == AudioReadStatus::End)
			{
				incoming.outgoing = VoiceID::Invalid;
				return;
			}
			if (*ready == AudioReadStatus::Error)
			{
				incoming.transitionFailed = true;
				return;
			}
		}
		else if (incoming.cursor == incoming.source.size())
		{
			// 終端へのシークは次曲だけを自然終了させる。
			incoming.outgoing = VoiceID::Invalid;
			return;
		}
		if (not incoming.outgoingEnded)
		{
			const auto it = std::ranges::find(m_voices, incoming.outgoing, &Voice::id);
			// 準備中に一時停止して再開した同じ曲に、古い切り替えを適用しない。
			if ((it == m_voices.end()) || (it->mode != Mode::Play) || (it->fadeSerial != transition.fadeSerial))
			{
				incoming.transitionFailed = true;
				return;
			}
			if ((it->outgoing != VoiceID::Invalid) || (it->seekTarget != Voice::Never)
				|| (it->stream && (not it->elapsed) && (it->stream->startupStatus(it->control->startupFrames) != AudioReadStatus::Data)))
			{
				return;
			}
			it->mode = Mode::Stop;
			it->transport.fade(0, m_position, transition.frames, transition.curve);
		}

		incoming.outgoing = VoiceID::Invalid;
		incoming.transport = { 0, 0 };
		incoming.transport.fade(1, m_position, transition.frames, transition.curve);
	}

	AudioMixer::VoiceState AudioMixer::Voice::render(float* const output, const uint64 begin, const uint64 limit) noexcept
	{
		const auto mixRange = [&](const uint64 from, const uint64 to)
		{
			return mix((output + 2 * (from - begin)), from, (stopAfterFade ? Min(to, gain.end) : to));
		};

		const uint64 first = Max(begin, start);
		using Mode = TrackControl::Mode;
		if ((mode == Mode::Stop) && ((transport.end <= first) || (stream && (not elapsed)
			&& (not stream->startupStatus(control->startupFrames)))))
		{
			return VoiceState::Stopped;
		}
		if (transitionFailed)
		{
			return VoiceState::Failed;
		}
		if (outgoing != VoiceID::Invalid)
		{
			holdFades(first, limit);
			return ((mode == Mode::Pause) ? VoiceState::Paused : VoiceState::Pending);
		}
		if (resumeAt <= first)
		{
			clearPause();
		}
		const bool seeking = (seekTarget != Never);
		if (seeking || (control && stream && (not elapsed)))
		{
			submitStreamSeek();
			// トラックはシーク後も初回と同じ量を待つ。短い末尾は残りの PCM だけで再開する。
			const auto status = stream->startupStatus(control ? control->startupFrames : 0);
			if (not status)
			{
				holdFades(first, limit);
				if (resumeAt <= limit)
				{
					clearPause();
				}
				return (seeking ? VoiceState::Seeking : VoiceState::Pending);
			}
			// 低レベルのストリーム再生はエラー前に公開した PCM を使い切る。
			if ((*status == AudioReadStatus::Error) && (control || (stream->bufferedFrames() == 0)))
			{
				return VoiceState::Failed;
			}
			seekTarget = Never;
			if (*status == AudioReadStatus::End)
			{
				return VoiceState::Ended;
			}
		}
		if ((not stream) && (cursor == source.size()) && (repeats == 0))
		{
			return VoiceState::Ended;
		}
		if ((mode == Mode::Pause) && (transport.end <= first))
		{
			holdFades(first, limit);
			return VoiceState::Paused;
		}
		// 待機中はブロック全体でフェードを保留し、合成するときだけ停止・一時停止の終点で区切る。
		const uint64 end = ((mode == Mode::Play) ? limit : Min(limit, transport.end));
		if (end <= start)
		{
			return VoiceState::Scheduled;
		}
		if (end < pauseAt)
		{
			return mixRange(first, end);
		}

		if (first < pauseAt)
		{
			const auto state = mixRange(first, pauseAt);
			if ((state == VoiceState::Ended) || (state == VoiceState::Failed))
			{
				return state;
			}
		}
		// 開始予約までの待ち時間は進め、進行中のフェードだけを一時停止分だけ後ろにずらす。
		gain.hold(Max(first, pauseAt), Min(end, resumeAt));
		if (end < resumeAt)
		{
			return VoiceState::Paused;
		}
		const auto resume = resumeAt;
		clearPause();
		return ((resume == end) ? VoiceState::Playing : mixRange(resume, end));
	}

	void AudioMixer::Voice::publish(const VoiceState state, const uint64 end) const noexcept
	{
		if (progress)
		{
			const double phase = (static_cast<double>(fraction) / Unit);
			if (stream && (state == VoiceState::Stopped))
			{
				stream->m_resumeFraction = phase;
			}
			const uint64 position = (stream ? ((seekTarget == Never) ? stream->sourcePositionFrames(phase) : seekTarget)
				: (((cursor == boundary) && (repeats != 0)) ? loop.begin : cursor));
			// 同期開始やシークで合成を保留したブロックも、保持したフェードの残り時間を反映する。
			const bool fading = ((end < transport.end) || (end < gain.end) || (end < volume.end));
			progress->publish({ state, muted, (stream ? stream->sourceSampleRate() : SampleRate), elapsed, position, controls,
				fadeSerial, volumeSerial, layerSerial, fading, (mode == TrackControl::Mode::Stop) });
			// 確認後にゲーム側が巻き戻し前の位置や経過時間を読み戻さないようにする。
			if (control && control->confirmSeek)
			{
				control->confirmedSeek.store(control->appliedSeek, std::memory_order_release);
				control->confirmSeek = false;
			}
			if ((state == VoiceState::Ended) || (state == VoiceState::Stopped) || (state == VoiceState::Failed))
			{
				if (control && (state == VoiceState::Ended) && (mode == TrackControl::Mode::Play))
				{
					progress->lastNaturalEnd = id;
					progress->lastNaturalEndSerial = fadeSerial;
				}
				// この公開でゲーム側は再生枠を再利用できる。以後、この Voice から枠の音源や制御情報を参照しない。
				progress->finished.store(true, std::memory_order_release);
			}
		}
	}

	bool AudioMixer::Voice::renderUntil(float* const output, const uint64 begin, const uint64 end, const uint64 limit,
		const bool groupEnds) noexcept
	{
		using Mode = TrackControl::Mode;
		const bool ending = ((mode != Mode::Play) && (begin < transport.end));
		auto state = render(output, begin, Min(limit, stop));
		if ((state == VoiceState::Ended) || (groupEnds && (state != VoiceState::Failed)))
		{
			// 停止は末尾でも位置を戻す。一時停止では再開する音がなければ自然終了とする。
			state = ((mode == Mode::Stop) ? VoiceState::Stopped : VoiceState::Ended);
		}
		else if (ending && (transport.end <= end) && (state != VoiceState::Failed))
		{
			state = ((mode == Mode::Stop) ? VoiceState::Stopped : VoiceState::Paused);
			holdFades(transport.end, end);
		}
		if ((state == VoiceState::Stopped) || (state == VoiceState::Ended) || (state == VoiceState::Failed))
		{
			stop = end;
		}
		else if (stopFrame() <= end)
		{
			stop = end;
			state = VoiceState::Stopped;
		}
		else if ((limit < end) && (state != VoiceState::Paused))
		{
			state = ((pauseAt == end) ? VoiceState::Paused : VoiceState::Starved);
		}
		if ((state == VoiceState::Paused) && (not control) && (not groupPause) && (not detached))
		{
			detach();
		}
	# if defined(SIV3D_AUDIO_MIX_PROBE)
		if (stream && control)
		{
			SIV3D_AUDIO_MIX_PROBE(*stream, control->appliedSeek, state, begin, end, elapsed);
		}
	# endif
		publish(state, end);
		return (stop <= end);
	}

	void AudioMixer::Bus::apply(float* const output, const float* const input, const uint64 begin, const uint32 frames) const noexcept
	{
		// バス 0 とマスターは出力先自体に作用し、それ以外は別領域から加算する。
		const bool inplace = (input == output);
		if (muted)
		{
			if (inplace)
			{
				std::fill_n(output, (2 * frames), 0.0f);
			}
			return;
		}
		if ((gain.end <= begin) || (begin + frames <= gain.begin))
		{
			const float g = gain.at(begin);
			if ((not inplace) || (g != 1.0f))
			{
				for (uint32 i = 0; i < 2 * frames; ++i)
				{
					output[i] = ((inplace ? 0.0f : output[i]) + input[i] * g);
				}
			}
			return;
		}
		for (uint32 i = 0; i < frames; ++i)
		{
			const float g = gain.at(begin + i);
			output[2 * i] = ((inplace ? 0.0f : output[2 * i]) + input[2 * i] * g);
			output[2 * i + 1] = ((inplace ? 0.0f : output[2 * i + 1]) + input[2 * i + 1] * g);
		}
	}

	float* AudioMixer::busOutput(float* const output, const uint32 bus, const uint32 frames) noexcept
	{
		if (bus == 0)
		{
			return output;
		}
		float* const buffer = (m_busStorage.get() + (bus - 1) * 2 * BlockFrames);
		if (not m_buses[bus].active)
		{
			std::fill_n(buffer, (2 * frames), 0.0f);
			m_buses[bus].active = true;
		}
		return buffer;
	}

	bool AudioMixer::renderTrackGroup(const std::span<Voice> voices, float* const output, const uint64 end) noexcept
	{
		const auto request = voices.front().control->group->requests.read();
		bool waiting = false;
		bool failed = false;
		bool seeking = false;
		bool ended = false;
		const Voice* selected = nullptr;
		for (auto& voice : voices)
		{
			voice.applyTrack(m_position, &request);
			const bool isSelected = (voice.control->layer == request.selected);
			if (isSelected)
			{
				selected = &voice;
			}
			if (voice.stream)
			{
				voice.submitStreamSeek();
				seeking |= (voice.seekTarget != Voice::Never);
				if ((not voice.elapsed) || (voice.seekTarget != Voice::Never))
				{
					const auto ready = voice.stream->startupStatus(voice.control->startupFrames);
					waiting |= (not ready);
					failed |= (ready == AudioReadStatus::Error);
					ended |= (isSelected && (ready == AudioReadStatus::End));
				}
			}
			else if (isSelected)
			{
				ended = ((voice.cursor == voice.source.size()) && (voice.repeats == 0));
			}
		}

		// 先読み・移動中は常駐音も含めて位置とフェードを保持する。即時停止は復号を待たない。
		using Mode = TrackControl::Mode;
		const auto& first = voices.front();
		const bool stopped = ((first.mode == Mode::Stop)
			&& ((first.transport.end <= m_position) || (waiting && (not first.elapsed)) || (ended && (not failed))));
		if (stopped || failed || ended || waiting || (not selected))
		{
			const auto state = (stopped ? VoiceState::Stopped : failed ? VoiceState::Failed :
				((ended || (not selected)) ? VoiceState::Ended : (seeking ? VoiceState::Seeking : VoiceState::Pending)));
			const bool retire = ((state != VoiceState::Seeking) && (state != VoiceState::Pending));
			for (auto& voice : voices)
			{
				voice.holdFades(m_position, end);
				if (retire)
				{
					voice.stop = end;
				}
				voice.publish(state, end);
			}
			return retire;
		}
		if ((first.mode == Mode::Pause) && (first.transport.end <= m_position))
		{
			for (auto& voice : voices)
			{
				voice.holdFades(m_position, end);
				voice.publish(VoiceState::Paused, end);
			}
			return false;
		}
		// 選択曲の末尾で全員を終了する。ほかの曲の先読みが足りなければ、末尾への到達も待つ。
		const uint64 until = ((first.mode == Mode::Play) ? end : Min(end, first.transport.end));
		const uint32 requested = static_cast<uint32>(until - m_position);
		const auto target = selected->groupFrames(requested, true);
		// 各曲の不足数は同じ必要量に対して数える。選択曲の先読み不足では必要量を縮めない。
		const uint32 needed = (target.ends ? target.count : requested);
		// 再生中の先読み不足では、消音中の曲も含めて原音の進みを揃える。フェードや停止の時刻は進める。
		uint32 available = target.count;
		for (const auto& voice : voices)
		{
			if (voice.stream && (&voice != selected))
			{
				available = Min(available, voice.groupFrames(needed, false).count);
			}
		}

		bool finished = false;
		const bool groupEnds = (target.ends && (available == target.count));
		for (auto& voice : voices)
		{
			float* const bus = busOutput(output, voice.controls.bus, static_cast<uint32>(end - m_position));
			finished |= voice.renderUntil(bus, m_position, end, (m_position + available), groupEnds);
		}
		return finished;
	}

	bool AudioMixer::renderGroup(const std::span<Voice> voices, float* const output, const uint64 end) noexcept
	{
		bool finished = false;
		uint64 begin = m_position;
		while (begin < end)
		{
			// 先読み不足の音がブロック途中で停止・離脱する場合は、その時点で共通区間を求め直す。
			const uint64 start = Max(begin, voices.front().start);
			uint64 until = end;
			bool holdingGroup = false;
			for (auto& voice : voices)
			{
				if (voice.detached || (voice.stop <= begin))
				{
					continue;
				}
				if ((start < end) && (voice.pauseAt <= start) && (start < voice.resumeAt))
				{
					if (voice.groupPause)
					{
						// 全員の再開時刻は同じ。再開するまで先読み量を調べず、欠落にも数えない。
						holdingGroup = true;
						until = Min(until, voice.resumeAt);
						break;
					}
					voice.detach();
					continue;
				}
				if (start < voice.pauseAt)
				{
					until = Min(until, voice.pauseAt);
				}
				if (voice.stream)
				{
					until = Min(until, voice.stopFrame());
				}
			}

			uint64 limit = until;
			if ((not holdingGroup) && (start < until))
			{
				const auto requested = static_cast<uint32>(until - start);
				for (const auto& voice : voices)
				{
					if ((begin < voice.stop) && voice.stream && (not voice.detached))
					{
						limit = Min(limit, (start + voice.groupFrames(requested, false).count));
					}
				}
			}

			for (auto& voice : voices)
			{
				if (begin < voice.stop)
				{
					float* const bus = busOutput(output, voice.controls.bus, static_cast<uint32>(end - m_position));
					finished |= voice.renderUntil(bus + 2 * (begin - m_position), begin, until, (voice.detached ? until : limit));
				}
			}
			begin = until;
		}
		return finished;
	}

	void AudioMixer::render(float* output, uint32 frames) noexcept
	{
		while (frames)
		{
			const uint32 count = Min(frames, BlockFrames);
			renderBlock(output, count);
			output += (2 * count);
			frames -= count;
		}
	}

	void AudioMixer::renderBlock(float* const output, const uint32 frames) noexcept
	{
		std::fill_n(output, (size_t{ 2 } * frames), 0.0f);
		const uint64 end = (m_position + frames);
		bool finished = false;
		// 単曲の要求は各ブロックで一度だけ確定する。送出側を合成する前に切り替え先も確認する。
		for (auto& voice : m_voices)
		{
			if (voice.syncGroup)
			{
				continue;
			}
			if (voice.control)
			{
				voice.applyTrack(m_position);
				if (voice.outgoing != VoiceID::Invalid)
				{
					beginTransition(voice);
				}
			}
			else if (voice.progress)
			{
				if (const auto* const changes = voice.progress->effectChanges.readUpdate())
				{
					voice.controls = *changes;
				}
			}
		}
		for (size_t i = 0; i < m_voices.size();)
		{
			auto& voice = m_voices[i];
			if (not voice.syncGroup)
			{
				finished |= voice.renderUntil(busOutput(output, voice.controls.bus, frames), m_position, end, end);
				++i;
				continue;
			}

			// 同じ一括予約の音源は連続し、終了時の詰め替えでも順序を維持する。
			const size_t first = i++;
			while ((i < m_voices.size()) && (m_voices[i].syncGroup == voice.syncGroup))
			{
				++i;
			}
			const std::span group{ m_voices.data() + first, (i - first) };
			finished |= (voice.control ? renderTrackGroup(group, output, end) : renderGroup(group, output, end));
		}

		m_buses[0].apply(output, output, m_position, frames);
		for (uint32 i = 1; i < BusCount; ++i)
		{
			auto& bus = m_buses[i];
			if (bus.active)
			{
				bus.apply(output, busOutput(output, i, frames), m_position, frames);
				bus.active = false;
			}
		}
		m_buses[MasterBus].apply(output, output, m_position, frames);

		if (finished)
		{
			// 分割位置によって残る音の加算順が変わらないように詰める。
			m_voices.erase_all_if([end](const Voice& voice)
			{
				return (voice.stop <= end);
			});
		}
		m_position = end;
	}
}
