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

# pragma once

namespace s3d
{
	template <ReaderObject Reader>
	AudioTrack::AudioTrack(Reader&& reader, const AudioFormat format)
		: AudioTrack{ std::make_unique<Reader>(std::forward<Reader>(reader)), format } {}

	inline bool AudioTrack::setLoop(const Concept::ExactlyBool auto enabled) const noexcept
	{
		return setWholeLoop(enabled);
	}
}
