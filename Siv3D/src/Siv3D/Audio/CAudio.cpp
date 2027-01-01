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

# include "CAudio.hpp"
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	CAudio::CAudio() = default;

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CAudio::~CAudio()
	{
		LOG_SCOPED_DEBUG("CAudio::~CAudio()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CAudio::init()
	{
		LOG_SCOPED_DEBUG("CAudio::init()");

		if (const ma_result result = m_playback.init(); result != MA_SUCCESS)
		{
			LOG_WARN(fmt::format("Audio devices unavailable ({}).", ma_result_description(result)));
		}
	}

	void CAudio::update()
	{
		if (const ma_result result = m_playback.update(); result != MA_SUCCESS)
		{
			LOG_WARN(fmt::format("Audio output reconnect failed ({}).", ma_result_description(result)));
		}
	}

	detail::AudioPlaybackSystem& CAudio::playback() noexcept
	{
		return m_playback;
	}

	////////////////////////////////////////////////////////////////
	//
	//	enumerateMicrophones
	//
	////////////////////////////////////////////////////////////////

	Array<MicrophoneInfo> CAudio::enumerateMicrophones() const
	{
		return m_playback.enumerateMicrophones();
	}
}
