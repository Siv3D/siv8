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

# include <Siv3D/MicrophoneInfo.hpp>
# include <Siv3D/Audio/IAudio.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d::System
{
	Array<MicrophoneInfo> EnumerateMicrophones()
	{
		return SIV3D_ENGINE(Audio)->enumerateMicrophones();
	}
}
