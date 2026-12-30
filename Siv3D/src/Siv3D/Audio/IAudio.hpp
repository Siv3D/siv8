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
# include <Siv3D/MicrophoneInfo.hpp>

namespace s3d
{
	namespace detail
	{
		class AudioPlaybackSystem;
	}

	class SIV3D_NOVTABLE ISiv3DAudio
	{
	public:

		[[nodiscard]]
		static ISiv3DAudio* Create();

		virtual ~ISiv3DAudio() = default;

		virtual void init() = 0;

		virtual void update() = 0;

		[[nodiscard]]
		virtual detail::AudioPlaybackSystem& playback() noexcept = 0;

		////////////////////////////////////////////////////////////////
		//
		//	enumerateMicrophones
		//
		////////////////////////////////////////////////////////////////

		[[nodiscard]]
		virtual Array<MicrophoneInfo> enumerateMicrophones() const = 0;
	};
}
