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

		if (const ma_result result = m_device.init(); result != MA_SUCCESS)
		{
			LOG_WARN(fmt::format("Audio devices unavailable ({}).", ma_result_description(result)));
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	enumerateMicrophones
	//
	////////////////////////////////////////////////////////////////

	Array<MicrophoneInfo> CAudio::enumerateMicrophones() const
	{
		return m_device.enumerateMicrophones();
	}
}
