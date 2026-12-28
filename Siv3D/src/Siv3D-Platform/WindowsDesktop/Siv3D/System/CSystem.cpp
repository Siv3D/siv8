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

# include "CSystem.hpp"
# include <Siv3D/LicenseManager/ILicenseManager.hpp>
# include <Siv3D/RegExp/IRegExp.hpp>
# include <Siv3D/EngineResource/IEngineResource.hpp>
# include <Siv3D/Profiler/IProfiler.hpp>
# include <Siv3D/AssetMonitor/IAssetMonitor.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>
# include <Siv3D/Window/CWindow.hpp>
# include <Siv3D/Scene/CScene.hpp>
# include <Siv3D/MediaTranscoder/IMediaTranscoder.hpp>
# include <Siv3D/ImageDecoder/IImageDecoder.hpp>
# include <Siv3D/ImageEncoder/IImageEncoder.hpp>
# include <Siv3D/PDFRenderer/IPDFRenderer.hpp>
# include <Siv3D/AudioDecoder/IAudioDecoder.hpp>
# include <Siv3D/AudioEncoder/IAudioEncoder.hpp>
# include <Siv3D/Cursor/ICursor.hpp>
# include <Siv3D/CursorStyle/ICursorStyle.hpp>
# include <Siv3D/Keyboard/IKeyboard.hpp>
# include <Siv3D/TextInput/ITextInput.hpp>
# include <Siv3D/Mouse/IMouse.hpp>
# include <Siv3D/Pentablet/IPentablet.hpp>
# include <Siv3D/Clipboard/IClipboard.hpp>
# include <Siv3D/DragDrop/IDragDrop.hpp>
# include <Siv3D/Audio/IAudio.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Shader/IShader.hpp>
# include <Siv3D/EngineShader/IEngineShader.hpp>
# include <Siv3D/Renderer2D/IRenderer2D.hpp>
# include <Siv3D/ScreenCapture/IScreenCapture.hpp>
# include <Siv3D/AppAutomation/IAppAutomation.hpp>
# include <Siv3D/Font/IFont.hpp>
# include <Siv3D/Emoji/IEmoji.hpp>
# include <Siv3D/Icon/IIcon.hpp>
# include <Siv3D/GUI/IGUI.hpp>
# include <Siv3D/Print/IPrint.hpp>
# include <Siv3D/EffectGroup/IEffectGroup.hpp>
# include <Siv3D/TextToSpeech/ITextToSpeech.hpp>
# include <Siv3D/NativeShare/INativeShare.hpp>
# include <Siv3D/Notifications/INotifications.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/CacheDirectory/CacheDirectory.hpp>
# include <Siv3D/EngineLog.hpp>

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CSystem::~CSystem()
	{
		LOG_SCOPED_DEBUG("CSystem::~CSystem()");
		FileSystem::Remove(CacheDirectory::Temporary());
	}

	////////////////////////////////////////////////////////////////
	//
	//	preInit
	//
	////////////////////////////////////////////////////////////////

	void CSystem::preInit()
	{
		LOG_SCOPED_DEBUG("CSystem::preInit()");

		SIV3D_ENGINE(EngineResource)->init();
		SIV3D_ENGINE(Profiler)->init();
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CSystem::init()
	{
		LOG_SCOPED_DEBUG("CSystem::init()");

		m_setupProgress = SetupProgress::EngineInitialized;

		SIV3D_ENGINE(RegExp)->init();
		SIV3D_ENGINE(MediaTranscoder)->init();
		SIV3D_ENGINE(ImageDecoder)->init();
		SIV3D_ENGINE(ImageEncoder)->init();
		SIV3D_ENGINE(PDFRenderer)->init();
		SIV3D_ENGINE(AudioDecoder)->init();
		SIV3D_ENGINE(AudioEncoder)->init();
		SIV3D_ENGINE(Cursor)->init();
		SIV3D_ENGINE(CursorStyle)->init();
		SIV3D_ENGINE(Keyboard)->init();
		SIV3D_ENGINE(Mouse)->init();
		SIV3D_ENGINE(Clipboard)->init();
		SIV3D_ENGINE(DragDrop)->init();
		SIV3D_ENGINE(Audio)->init();
		SIV3D_ENGINE(Renderer)->init();
		SIV3D_ENGINE(Shader)->init();
		SIV3D_ENGINE(EngineShader)->init();
		SIV3D_ENGINE(Renderer2D)->init();
		SIV3D_ENGINE(ScreenCapture)->init();
		SIV3D_ENGINE(Font)->init();
		SIV3D_ENGINE(Emoji)->init();
		SIV3D_ENGINE(Icon)->init();
		SIV3D_ENGINE(GUI)->init();
		SIV3D_ENGINE(Print)->init();
		SIV3D_ENGINE(EffectGroup)->init();
		SIV3D_ENGINE(TextToSpeech)->init();
		SIV3D_ENGINE(NativeShare)->init();
		SIV3D_ENGINE(Notifications)->init();

		SIV3D_ENGINE(AppAutomation)->init();
		if (const auto* input = SIV3D_ENGINE(AppAutomation)->getInput())
		{
			// Do not expose the initial desktop sample to Main() before frame 0.
			SIV3D_ENGINE(Cursor)->update(input);
		}

		LOG_INFO("✅ Siv3D engine has initialized");
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	bool CSystem::update()
	{
		SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::UserUpdate_End);

		{
			SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::EngineEnd_Start);

			if (m_shouldTerminate)
			{
				return false;
			}

			if (m_setupProgress == SetupProgress::EngineInitialized)
			{
				if (auto pWindow = static_cast<CWindow*>(SIV3D_ENGINE(Window)))
				{
					pWindow->show();
				}

				m_setupProgress = SetupProgress::WindowDisplayed;
			}

			const TerminationAction termination = SIV3D_ENGINE(UserAction)->pollTermination(SIV3D_ENGINE(TextInput)->ownsKeyboardThisFrame());

			if ((termination == TerminationAction::Immediate)
				|| ((termination == TerminationAction::AfterFrame) && (Scene::FrameCount() == 0)))
			{
				m_shouldTerminate = true;
				return false;
			}

			SIV3D_ENGINE(Print)->draw();
			SIV3D_ENGINE(Renderer)->flush();
			SIV3D_ENGINE(Profiler)->endFrame();

			if (not SIV3D_ENGINE(Renderer)->present())
			{
				m_shouldTerminate = true;
				return false;
			}

			const auto appCapture = SIV3D_ENGINE(ScreenCapture)->update();

			SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::EngineEnd_End);

			const bool exitAfterFrame = (termination == TerminationAction::AfterFrame);
			const auto action = SIV3D_ENGINE(AppAutomation)->onFrameBoundary(appCapture, exitAfterFrame);
			if (exitAfterFrame || (action == AutomationAction::Stop))
			{
				m_shouldTerminate = true;
				return false;
			}
		}

		//
		//	previous frame
		//
		//-----------------------------------
		//
		//	current frame
		//

		{
			SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::GPUWait_Start);
			SIV3D_ENGINE(Renderer)->waitForFrame();
			SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::GPUWait_End);
		}

		SIV3D_ENGINE(Profiler)->beginFrame();

		{
			SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::EngineBegin_Start);

			if (not SIV3D_ENGINE(AssetMonitor)->update())
			{
				m_shouldTerminate = true;
				return false;
			}

			SIV3D_ENGINE(Window)->update();
			SIV3D_ENGINE(Scene)->update();
			SIV3D_ENGINE(Renderer)->beginFrame();
			const auto* input = SIV3D_ENGINE(AppAutomation)->getInput();
			SIV3D_ENGINE(Cursor)->update(input);
			SIV3D_ENGINE(CursorStyle)->update();
			// Sample physical keys after draining text so an Esc that closes
			// editing is already covered by this frame's keyboard ownership.
			SIV3D_ENGINE(TextInput)->update();
			SIV3D_ENGINE(Keyboard)->update(input);
			SIV3D_ENGINE(Mouse)->update(input);
			SIV3D_ENGINE(Pentablet)->update();
			SIV3D_ENGINE(LicenseManager)->update();
			SIV3D_ENGINE(DragDrop)->update();

			SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::EngineBegin_End);
		}

		SIV3D_ENGINE(Profiler)->reportEvent(ProfilerEvent::UserUpdate_Start);

		return true;
	}
}
