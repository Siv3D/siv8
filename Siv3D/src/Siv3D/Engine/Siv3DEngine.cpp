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

# include "Siv3DEngine.hpp"
# include <Siv3D/LicenseManager/ILicenseManager.hpp>
# include <Siv3D/Logger/ILogger.hpp>
# include <Siv3D/RegExp/IRegExp.hpp>
# include <Siv3D/System/ISystem.hpp>
# include <Siv3D/HTTP/IHTTP.hpp>
# include <Siv3D/EngineResource/IEngineResource.hpp>
# include <Siv3D/Profiler/IProfiler.hpp>
# include <Siv3D/AssetMonitor/IAssetMonitor.hpp>
# include <Siv3D/UserAction/IUserAction.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Scene/IScene.hpp>
# include <Siv3D/MediaTranscoder/IMediaTranscoder.hpp>
# include <Siv3D/ImageDecoder/IImageDecoder.hpp>
# include <Siv3D/ImageEncoder/IImageEncoder.hpp>
# include <Siv3D/PDFRenderer/IPDFRenderer.hpp>
# include <Siv3D/AudioDecoder/IAudioDecoder.hpp>
# include <Siv3D/AudioEncoder/IAudioEncoder.hpp>
# include <Siv3D/Console/IConsole.hpp>
# include <Siv3D/Cursor/ICursor.hpp>
# include <Siv3D/CursorStyle/ICursorStyle.hpp>
# include <Siv3D/Mouse/IMouse.hpp>
# include <Siv3D/Keyboard/IKeyboard.hpp>
# include <Siv3D/TextInput/ITextInput.hpp>
# include <Siv3D/Pentablet/IPentablet.hpp>
# include <Siv3D/Clipboard/IClipboard.hpp>
# include <Siv3D/DragDrop/IDragDrop.hpp>
# include <Siv3D/Audio/IAudio.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Texture/ITexture.hpp>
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

namespace s3d
{
	////////////////////////////////////////////////////////////////
	//
	//	(constructor)
	//
	////////////////////////////////////////////////////////////////

	Siv3DEngine::Siv3DEngine() noexcept
	{
		pEngine = this;
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	Siv3DEngine::~Siv3DEngine()
	{
		m_available = false;

		m_notifications.release();
		m_nativeShare.release();
		m_textToSpeech.release();
		m_effectGroup.release();
		m_print.release();
		m_gui.release();
		m_icon.release();
		m_emoji.release();
		m_font.release();
		m_appAutomation.release();
		m_screenCapture.release();
		m_renderer2D.release();
		m_engineShader.release();
		m_shader.release();
		m_texture.release();
		m_renderer.release();
		m_audio.release();
		m_dragDrop.release();
		m_clipboard.release();
		m_pentablet.release();
		m_mouse.release();
		m_textInput.release();
		m_keyboard.release();
		m_cursorStyle.release();
		m_cursor.release();
		m_console.release();
		m_audioEncoder.release();
		m_audioDecoder.release();
		m_pdfRenderer.release();
		m_imageEncoder.release();
		m_imageDecoder.release();
		m_mediaTranscoder.release();
		m_scene.release();
		m_window.release();
		m_userAction.release();
		m_assetMonitor.release();
		m_profiler.release();
		m_engineResource.release();
		m_http.release();
		m_system.release();
		m_regExp.release();
		m_licenseManager.release();
		m_logger.release();

		pEngine = nullptr;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isNull
	//
	////////////////////////////////////////////////////////////////

	bool Siv3DEngine::isNull() noexcept
	{
		return (pEngine == nullptr);
	}

	////////////////////////////////////////////////////////////////
	//
	//	isAvailable
	//
	////////////////////////////////////////////////////////////////

	bool Siv3DEngine::isAvailable() noexcept
	{
		return (pEngine && pEngine->m_available);
	}
}
