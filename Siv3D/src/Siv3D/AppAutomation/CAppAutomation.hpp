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
# include <memory>
# include <Siv3D/StringView.hpp>
# include "IAppAutomation.hpp"

namespace s3d
{
	class ISiv3DRenderer;
	class SceneTime;

	class CAppAutomation final : public ISiv3DAppAutomation
	{
	public:

		static constexpr int32 Version = 5;

		CAppAutomation();

		~CAppAutomation() override;

		void init() override;

		void init(FilePathView directory, SceneTime& scene, ISiv3DRenderer& renderer);

		[[nodiscard]]
		AutomationAction onFrameBoundary(ScreenCaptureResult appCapture, bool exitAfterFrame) override;

	private:

		struct Session;

		std::unique_ptr<Session> m_session;
	};
}
