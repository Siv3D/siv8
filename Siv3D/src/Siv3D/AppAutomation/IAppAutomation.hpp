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
# include <string>
# include <Siv3D/Common.hpp>

namespace s3d
{
	enum class ScreenCaptureResult : uint8;

	enum class AutomationAction : uint8
	{
		Continue,
		Stop,
	};

	class SIV3D_NOVTABLE ISiv3DAppAutomation
	{
	public:

		[[nodiscard]]
		static ISiv3DAppAutomation* Create();

		virtual ~ISiv3DAppAutomation() = default;

		virtual void init() = 0;

		// アプリの画面取得後、次の Scene 更新より前に呼ぶ。
		[[nodiscard]]
		virtual AutomationAction onFrameBoundary(ScreenCaptureResult appCapture, bool exitAfterFrame) = 0;
	};

	// 動画を指定した実行ツールだけが、プラットフォーム別の実装をリンクする。
	class IAutomationVideoWriter
	{
	public:

		virtual ~IAutomationVideoWriter() = default;

		// RGBA の連続した画素。index は収録開始を 0 とする。
		virtual void write(const void* rgba, int32 index) = 0;

		virtual void finish() = 0;
	};

	namespace Internal
	{
		// 実行ツールが追加リンクする起動設定からのみ呼ぶ。
		void EnableAppAutomation() noexcept;

		using AutomationVideoWriterFactory = std::unique_ptr<IAutomationVideoWriter>(*)(const std::string& path, int32 width, int32 height, int32 fps);

		void RegisterAutomationVideoWriter(AutomationVideoWriterFactory factory) noexcept;
	}
}
