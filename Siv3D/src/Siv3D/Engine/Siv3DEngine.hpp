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
# include "Siv3DComponent.hpp"

namespace s3d
{
	class ISiv3DLogger;
	class ISiv3DLicenseManager;
	class ISiv3DRegExp;
	class ISiv3DSystem;
	class ISiv3DHTTP;
	class ISiv3DEngineResource;
	class ISiv3DProfiler;
	class ISiv3DAssetMonitor;
	class ISiv3DUserAction;
	class ISiv3DWindow;
	class ISiv3DScene;
	class ISiv3DMediaTranscoder;
	class ISiv3DImageDecoder;
	class ISiv3DImageEncoder;
	class ISiv3DPDFRenderer;
	class ISiv3DAudioDecoder;
	class ISiv3DAudioEncoder;
	class ISiv3DConsole;
	class ISiv3DCursor;
	class ISiv3DCursorStyle;
	class ISiv3DKeyboard;
	class ISiv3DTextInput;
	class ISiv3DMouse;
	class ISiv3DPentablet;
	class ISiv3DClipboard;
	class ISiv3DDragDrop;
	class ISiv3DAudio;
	class ISiv3DRenderer;
	class ISiv3DTexture;
	class ISiv3DShader;
	class ISiv3DEngineShader;
	class ISiv3DRenderer2D;
	class ISiv3DScreenCapture;
	class ISiv3DAppAutomation;
	class ISiv3DFont;
	class ISiv3DEmoji;
	class ISiv3DIcon;
	class ISiv3DGUI;
	class ISiv3DPrint;
	class ISiv3DEffectGroup;
	class ISiv3DTextToSpeech;
	class ISiv3DNativeShare;
	class ISiv3DNotifications;

	class Siv3DEngine
	{
	private:

		inline static Siv3DEngine* pEngine = nullptr;

		// Construct in declaration order. Release in reverse order so logging remains available.
		Siv3DComponent<ISiv3DLogger> m_logger;
		Siv3DComponent<ISiv3DLicenseManager> m_licenseManager;
		Siv3DComponent<ISiv3DRegExp> m_regExp;
		Siv3DComponent<ISiv3DSystem> m_system;
		Siv3DComponent<ISiv3DHTTP> m_http;
		Siv3DComponent<ISiv3DEngineResource> m_engineResource;
		Siv3DComponent<ISiv3DProfiler> m_profiler;
		Siv3DComponent<ISiv3DAssetMonitor> m_assetMonitor;
		Siv3DComponent<ISiv3DUserAction> m_userAction;
		Siv3DComponent<ISiv3DWindow> m_window;
		Siv3DComponent<ISiv3DScene> m_scene;
		Siv3DComponent<ISiv3DMediaTranscoder> m_mediaTranscoder;
		Siv3DComponent<ISiv3DImageDecoder> m_imageDecoder;
		Siv3DComponent<ISiv3DImageEncoder> m_imageEncoder;
		Siv3DComponent<ISiv3DPDFRenderer> m_pdfRenderer;
		Siv3DComponent<ISiv3DAudioDecoder> m_audioDecoder;
		Siv3DComponent<ISiv3DAudioEncoder> m_audioEncoder;
		Siv3DComponent<ISiv3DConsole> m_console;
		Siv3DComponent<ISiv3DCursor> m_cursor;
		Siv3DComponent<ISiv3DCursorStyle> m_cursorStyle;
		Siv3DComponent<ISiv3DKeyboard> m_keyboard;
		Siv3DComponent<ISiv3DTextInput> m_textInput;
		Siv3DComponent<ISiv3DMouse> m_mouse;
		Siv3DComponent<ISiv3DPentablet> m_pentablet;
		Siv3DComponent<ISiv3DClipboard> m_clipboard;
		Siv3DComponent<ISiv3DDragDrop> m_dragDrop;
		Siv3DComponent<ISiv3DAudio> m_audio;
		Siv3DComponent<ISiv3DRenderer> m_renderer;
		Siv3DComponent<ISiv3DTexture> m_texture;
		Siv3DComponent<ISiv3DShader> m_shader;
		Siv3DComponent<ISiv3DEngineShader> m_engineShader;
		Siv3DComponent<ISiv3DRenderer2D> m_renderer2D;
		Siv3DComponent<ISiv3DScreenCapture> m_screenCapture;
		Siv3DComponent<ISiv3DAppAutomation> m_appAutomation;
		Siv3DComponent<ISiv3DFont> m_font;
		Siv3DComponent<ISiv3DEmoji> m_emoji;
		Siv3DComponent<ISiv3DIcon> m_icon;
		Siv3DComponent<ISiv3DGUI> m_gui;
		Siv3DComponent<ISiv3DPrint> m_print;
		Siv3DComponent<ISiv3DEffectGroup> m_effectGroup;
		Siv3DComponent<ISiv3DTextToSpeech> m_textToSpeech;
		Siv3DComponent<ISiv3DNativeShare> m_nativeShare;
		Siv3DComponent<ISiv3DNotifications> m_notifications;

		bool m_available = true;

	public:

		Siv3DEngine() noexcept;

		~Siv3DEngine();

		// The engine stays published for logging until the last component is released.
		[[nodiscard]]
		static bool isNull() noexcept;

		// True once all components are constructed, even before init, until teardown begins.
		// This check does not synchronize component lifetimes across threads.
		[[nodiscard]]
		static bool isAvailable() noexcept;

		[[nodiscard]] static ISiv3DLogger* GetLogger() noexcept { return pEngine->m_logger.get(); }
		[[nodiscard]] static ISiv3DLicenseManager* GetLicenseManager() noexcept { return pEngine->m_licenseManager.get(); }
		[[nodiscard]] static ISiv3DRegExp* GetRegExp() noexcept { return pEngine->m_regExp.get(); }
		[[nodiscard]] static ISiv3DSystem* GetSystem() noexcept { return pEngine->m_system.get(); }
		[[nodiscard]] static ISiv3DHTTP* GetHTTP() noexcept { return pEngine->m_http.get(); }
		[[nodiscard]] static ISiv3DEngineResource* GetEngineResource() noexcept { return pEngine->m_engineResource.get(); }
		[[nodiscard]] static ISiv3DProfiler* GetProfiler() noexcept { return pEngine->m_profiler.get(); }
		[[nodiscard]] static ISiv3DAssetMonitor* GetAssetMonitor() noexcept { return pEngine->m_assetMonitor.get(); }
		[[nodiscard]] static ISiv3DUserAction* GetUserAction() noexcept { return pEngine->m_userAction.get(); }
		[[nodiscard]] static ISiv3DWindow* GetWindow() noexcept { return pEngine->m_window.get(); }
		[[nodiscard]] static ISiv3DScene* GetScene() noexcept { return pEngine->m_scene.get(); }
		[[nodiscard]] static ISiv3DMediaTranscoder* GetMediaTranscoder() noexcept { return pEngine->m_mediaTranscoder.get(); }
		[[nodiscard]] static ISiv3DImageDecoder* GetImageDecoder() noexcept { return pEngine->m_imageDecoder.get(); }
		[[nodiscard]] static ISiv3DImageEncoder* GetImageEncoder() noexcept { return pEngine->m_imageEncoder.get(); }
		[[nodiscard]] static ISiv3DPDFRenderer* GetPDFRenderer() noexcept { return pEngine->m_pdfRenderer.get(); }
		[[nodiscard]] static ISiv3DAudioDecoder* GetAudioDecoder() noexcept { return pEngine->m_audioDecoder.get(); }
		[[nodiscard]] static ISiv3DAudioEncoder* GetAudioEncoder() noexcept { return pEngine->m_audioEncoder.get(); }
		[[nodiscard]] static ISiv3DConsole* GetConsole() noexcept { return pEngine->m_console.get(); }
		[[nodiscard]] static ISiv3DCursor* GetCursor() noexcept { return pEngine->m_cursor.get(); }
		[[nodiscard]] static ISiv3DCursorStyle* GetCursorStyle() noexcept { return pEngine->m_cursorStyle.get(); }
		[[nodiscard]] static ISiv3DKeyboard* GetKeyboard() noexcept { return pEngine->m_keyboard.get(); }
		[[nodiscard]] static ISiv3DTextInput* GetTextInput() noexcept { return pEngine->m_textInput.get(); }
		[[nodiscard]] static ISiv3DMouse* GetMouse() noexcept { return pEngine->m_mouse.get(); }
		[[nodiscard]] static ISiv3DPentablet* GetPentablet() noexcept { return pEngine->m_pentablet.get(); }
		[[nodiscard]] static ISiv3DClipboard* GetClipboard() noexcept { return pEngine->m_clipboard.get(); }
		[[nodiscard]] static ISiv3DDragDrop* GetDragDrop() noexcept { return pEngine->m_dragDrop.get(); }
		[[nodiscard]] static ISiv3DAudio* GetAudio() noexcept { return pEngine->m_audio.get(); }
		[[nodiscard]] static ISiv3DRenderer* GetRenderer() noexcept { return pEngine->m_renderer.get(); }
		[[nodiscard]] static ISiv3DTexture* GetTexture() noexcept { return pEngine->m_texture.get(); }
		[[nodiscard]] static ISiv3DShader* GetShader() noexcept { return pEngine->m_shader.get(); }
		[[nodiscard]] static ISiv3DEngineShader* GetEngineShader() noexcept { return pEngine->m_engineShader.get(); }
		[[nodiscard]] static ISiv3DRenderer2D* GetRenderer2D() noexcept { return pEngine->m_renderer2D.get(); }
		[[nodiscard]] static ISiv3DScreenCapture* GetScreenCapture() noexcept { return pEngine->m_screenCapture.get(); }
		[[nodiscard]] static ISiv3DAppAutomation* GetAppAutomation() noexcept { return pEngine->m_appAutomation.get(); }
		[[nodiscard]] static ISiv3DFont* GetFont() noexcept { return pEngine->m_font.get(); }
		[[nodiscard]] static ISiv3DEmoji* GetEmoji() noexcept { return pEngine->m_emoji.get(); }
		[[nodiscard]] static ISiv3DIcon* GetIcon() noexcept { return pEngine->m_icon.get(); }
		[[nodiscard]] static ISiv3DGUI* GetGUI() noexcept { return pEngine->m_gui.get(); }
		[[nodiscard]] static ISiv3DPrint* GetPrint() noexcept { return pEngine->m_print.get(); }
		[[nodiscard]] static ISiv3DEffectGroup* GetEffectGroup() noexcept { return pEngine->m_effectGroup.get(); }
		[[nodiscard]] static ISiv3DTextToSpeech* GetTextToSpeech() noexcept { return pEngine->m_textToSpeech.get(); }
		[[nodiscard]] static ISiv3DNativeShare* GetNativeShare() noexcept { return pEngine->m_nativeShare.get(); }
		[[nodiscard]] static ISiv3DNotifications* GetNotifications() noexcept { return pEngine->m_notifications.get(); }
	};

	# define SIV3D_ENGINE(COMPONENT) Siv3DEngine::Get##COMPONENT()
}
