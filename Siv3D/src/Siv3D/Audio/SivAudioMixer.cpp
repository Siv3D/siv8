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

# include <Siv3D/AudioMixer.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include "IAudio.hpp"
# include "AudioPlaybackSystem.hpp"

namespace s3d
{
	namespace
	{
		constexpr uint32 MasterBus = detail::AudioMixer::MasterBus;
		static_assert((AudioMixer::User3.index() + 1) == detail::AudioMixer::BusCount);

		[[nodiscard]]
		detail::AudioPlaybackSystem* Playback() noexcept
		{
			return (Siv3DEngine::isAvailable() ? &SIV3D_ENGINE(Audio)->playback() : nullptr);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	AudioBus
	//
	////////////////////////////////////////////////////////////////

	bool AudioBus::setVolume(const double volume, const Duration fadeTime) const noexcept
	{
		auto* const playback = Playback();
		return (playback && playback->setBusVolume(m_index, volume, fadeTime));
	}

	double AudioBus::getVolume() const noexcept
	{
		const auto* const playback = Playback();
		return (playback ? playback->getBusVolume(m_index) : 1.0);
	}

	bool AudioBus::setMuted(const bool muted) const noexcept
	{
		auto* const playback = Playback();
		return (playback && playback->setBusMuted(m_index, muted));
	}

	bool AudioBus::isMuted() const noexcept
	{
		const auto* const playback = Playback();
		return (playback && playback->isBusMuted(m_index));
	}

	bool AudioBus::isFading() const noexcept
	{
		const auto* const playback = Playback();
		return (playback && playback->isBusFading(m_index));
	}

	////////////////////////////////////////////////////////////////
	//
	//	AudioMaster
	//
	////////////////////////////////////////////////////////////////

	bool AudioMaster::setVolume(const double volume, const Duration fadeTime) const noexcept
	{
		auto* const playback = Playback();
		return (playback && playback->setBusVolume(MasterBus, volume, fadeTime));
	}

	double AudioMaster::getVolume() const noexcept
	{
		const auto* const playback = Playback();
		return (playback ? playback->getBusVolume(MasterBus) : 1.0);
	}

	bool AudioMaster::setMuted(const bool muted) const noexcept
	{
		auto* const playback = Playback();
		return (playback && playback->setBusMuted(MasterBus, muted));
	}

	bool AudioMaster::isMuted() const noexcept
	{
		const auto* const playback = Playback();
		return (playback && playback->isBusMuted(MasterBus));
	}

	bool AudioMaster::isFading() const noexcept
	{
		const auto* const playback = Playback();
		return (playback && playback->isBusFading(MasterBus));
	}

	////////////////////////////////////////////////////////////////
	//
	//	AudioMixer
	//
	////////////////////////////////////////////////////////////////

	bool AudioMixer::PrepareOutput()
	{
		auto* const playback = Playback();
		return (playback && (playback->prepareOutput() == MA_SUCCESS));
	}
}
