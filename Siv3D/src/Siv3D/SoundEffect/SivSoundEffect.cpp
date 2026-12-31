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

# include <Siv3D/SoundEffect.hpp>
# include <Siv3D/WaveProcessing.hpp>
# include <Siv3D/Audio/AudioPlaybackSystem.hpp>
# include <Siv3D/Audio/IAudio.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace detail
	{
		// ゲーム側だけが参照する。システムの終了とともに全ハンドルからの参照が切れる。
		struct AudioPlaybackContext
		{
			using EffectSettings = AudioPlayback::EffectSettings;
			using VoiceID = AudioPlayback::VoiceID;

			AudioPlaybackSystem& system;

			[[nodiscard]]
			Optional<VoiceID> play(const std::shared_ptr<const Wave>& wave, const AudioBus bus, const AudioPlaybackOptions& options) const
			{
				auto controls = AudioMixer::MakeControls(options);
				if (not controls)
				{
					return none;
				}

				controls->bus = bus.index();
				const auto id = system.playOneShot(wave, *controls);
				if (id)
				{
					system.m_playback->m_slots[id->slot].effect = EffectSettings{ options, bus };
				}

				return id;
			}

			[[nodiscard]]
			EffectSettings* find(const VoiceID id) const noexcept
			{
				if (not system.contains(id))
				{
					return nullptr;
				}

				auto& effect = system.m_playback->m_slots[id.slot].effect;
				return (effect ? &*effect : nullptr);
			}

			[[nodiscard]]
			EffectSettings* submit(const VoiceID id, const auto queue, const auto value) const noexcept
			{
				auto& player = *system.m_playback;
				auto* const settings = find(id);
				if ((not settings) || player.hasPending() || (not (player.*queue)(id, value)))
				{
					return nullptr;
				}

				player.submit();
				return settings;
			}

			[[nodiscard]]
			bool stop(const VoiceID id) const noexcept
			{
				if (not submit(id, &AudioPlayback::queueStop, uint64{ 0 }))
				{
					return false;
				}

				system.m_playback->m_slots[id.slot].effect.reset();
				return true;
			}

			[[nodiscard]]
			bool set(const VoiceID id, const double value, double AudioPlaybackOptions::* member,
				bool (AudioPlayback::*queue)(VoiceID, float) noexcept) const noexcept
			{
				if (auto* const settings = submit(id, queue, static_cast<float>(value)))
				{
					settings->options.*member = value;
					return true;
				}
				return false;
			}

			[[nodiscard]]
			bool setBus(const VoiceID id, const AudioBus bus) const noexcept
			{
				if (auto* const settings = submit(id, &AudioPlayback::queueBus, bus.index()))
				{
					settings->bus = bus;
					return true;
				}
				return false;
			}

			[[nodiscard]]
			size_t count(const std::shared_ptr<const Wave>& wave) const noexcept
			{
				const auto& player = system.m_playback;
				if (not player)
				{
					return 0;
				}

				size_t result = 0;
				for (uint32 i = 0; i < player->m_maxVoices; ++i)
				{
					const auto& slot = player->m_slots[i];
					if (slot.effect && (slot.track.wave == wave) && player->contains({ i, slot.generation }))
					{
						++result;
					}
				}

				return result;
			}

			[[nodiscard]]
			bool stopAll(const std::shared_ptr<const Wave>& wave) const noexcept
			{
				const auto& player = system.m_playback;
				if (not player)
				{
					return true;
				}

				// 自分の停止要求だけをまとめて公開する。容量不足なら今回の分をすべて取り消す。
				if (player->hasPending())
				{
					return (count(wave) == 0);
				}

				for (uint32 i = 0; i < player->m_maxVoices; ++i)
				{
					const auto& slot = player->m_slots[i];
					if (slot.effect && (slot.track.wave == wave))
					{
						const VoiceID id{ i, slot.generation };
						if ((not player->queueStop(id)) && player->contains(id))
						{
							player->discard();
							return false;
						}
					}
				}

				player->submit();
				for (uint32 i = 0; i < player->m_maxVoices; ++i)
				{
					auto& slot = player->m_slots[i];
					if (slot.track.wave == wave)
					{
						slot.effect.reset();
					}
				}
				return true;
			}
		};

		void AudioPlaybackSystem::initEffects()
		{
			if (not m_effects)
			{
				m_effects = std::make_shared<AudioPlaybackContext>(*this);
			}
		}

		void AudioPlaybackSystem::bindSoundEffect(SoundEffect& effect) const noexcept
		{
			effect.m_context = m_effects;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	SoundEffect::Voice
	//
	////////////////////////////////////////////////////////////////

	bool SoundEffect::Voice::isPlaying() const noexcept
	{
		const auto context = m_context.lock();
		return (context && context->find({ m_slot, m_generation }));
	}

	SoundEffect::Voice::operator bool() const noexcept
	{
		return isPlaying();
	}

	bool SoundEffect::Voice::stop() const noexcept
	{
		const auto context = m_context.lock();
		return (context && context->stop({ m_slot, m_generation }));
	}

	bool SoundEffect::Voice::setVolume(const double volume) const noexcept
	{
		const auto context = m_context.lock();
		return (context && detail::AudioMixer::ValidVolume(volume)
			&& context->set({ m_slot, m_generation }, volume, &Options::volume, &detail::AudioPlayback::queueVolume));
	}

	bool SoundEffect::Voice::setPan(const double pan) const noexcept
	{
		const auto context = m_context.lock();
		return (context && detail::AudioMixer::ValidPan(pan)
			&& context->set({ m_slot, m_generation }, pan, &Options::pan, &detail::AudioPlayback::queuePan));
	}

	bool SoundEffect::Voice::setSpeed(const double speed) const noexcept
	{
		const auto context = m_context.lock();
		return (context && detail::AudioMixer::ValidSpeed(speed)
			&& context->set({ m_slot, m_generation }, speed, &Options::speed, &detail::AudioPlayback::queueSpeed));
	}

	bool SoundEffect::Voice::setBus(const AudioBus bus) const noexcept
	{
		const auto context = m_context.lock();
		return (context && context->setBus({ m_slot, m_generation }, bus));
	}

	double SoundEffect::Voice::getVolume() const noexcept
	{
		return options().volume;
	}

	double SoundEffect::Voice::getPan() const noexcept
	{
		return options().pan;
	}

	double SoundEffect::Voice::getSpeed() const noexcept
	{
		return options().speed;
	}

	AudioBus SoundEffect::Voice::getBus() const noexcept
	{
		if (const auto context = m_context.lock())
		{
			if (const auto* const settings = context->find({ m_slot, m_generation }))
			{
				return settings->bus;
			}
		}

		return AudioMixer::Effects;
	}

	SoundEffect::Options SoundEffect::Voice::options() const noexcept
	{
		if (const auto context = m_context.lock())
		{
			if (const auto* const settings = context->find({ m_slot, m_generation }))
			{
				return settings->options;
			}
		}

		return { .volume = 0.0 };
	}

	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	SoundEffect::SoundEffect(const FilePathView path, const AudioFormat format)
		: SoundEffect{ Wave{ path, format } } {}

	SoundEffect::SoundEffect(std::unique_ptr<IReader> reader, const AudioFormat format)
		: SoundEffect{ Wave{ std::move(reader), format } } {}

	SoundEffect::SoundEffect(const WaveView wave)
	{
		init(WaveProcessing::Resample(wave, detail::AudioMixer::SampleRate), wave.duration());
	}

	SoundEffect::SoundEffect(Wave&& wave)
	{
		const Duration duration = wave.duration();
		init(WaveProcessing::Resample(std::move(wave), detail::AudioMixer::SampleRate), duration);
	}

	void SoundEffect::init(Wave&& prepared, const Duration duration)
	{
		if (prepared.isEmpty())
		{
			return;
		}

		m_wave = std::make_shared<const Wave>(std::move(prepared));
		m_duration = duration;
		if (Siv3DEngine::isAvailable())
		{
			SIV3D_ENGINE(Audio)->playback().bindSoundEffect(*this);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isEmpty, operator bool, release, duration
	//
	////////////////////////////////////////////////////////////////

	bool SoundEffect::isEmpty() const noexcept
	{
		return (not m_wave);
	}

	SoundEffect::operator bool() const noexcept
	{
		return (not isEmpty());
	}

	void SoundEffect::release() noexcept
	{
		*this = SoundEffect{};
	}

	Duration SoundEffect::duration() const noexcept
	{
		return (m_wave ? m_duration : Duration{});
	}

	////////////////////////////////////////////////////////////////
	//
	//	playOneShot
	//
	////////////////////////////////////////////////////////////////

	SoundEffect::Voice SoundEffect::playOneShot() const
	{
		return playOneShot(AudioMixer::Effects);
	}

	SoundEffect::Voice SoundEffect::playOneShot(const Options& options) const
	{
		return playOneShot(AudioMixer::Effects, options);
	}

	SoundEffect::Voice SoundEffect::playOneShot(const AudioBus bus, const Options& options) const
	{
		Voice voice;
		if (const auto context = m_context.lock())
		{
			if (const auto id = context->play(m_wave, bus, options))
			{
				voice.m_context = context;
				voice.m_slot = id->slot;
				voice.m_generation = id->generation;
			}
		}

		return voice;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isPlaying, activeVoiceCount, stopAll
	//
	////////////////////////////////////////////////////////////////

	bool SoundEffect::isPlaying() const noexcept
	{
		return (activeVoiceCount() != 0);
	}

	size_t SoundEffect::activeVoiceCount() const noexcept
	{
		const auto context = m_context.lock();
		return (context ? context->count(m_wave) : 0);
	}

	bool SoundEffect::stopAll() const noexcept
	{
		const auto context = m_context.lock();
		return (m_wave && ((not context) || context->stopAll(m_wave)));
	}
}
