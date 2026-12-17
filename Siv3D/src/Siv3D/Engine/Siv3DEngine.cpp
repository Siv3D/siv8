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
	namespace
	{
		template <class Tuple, size_t Index = (std::tuple_size_v<Tuple> -1)>
		void ReleaseTupleReverse(Tuple& tuple)
		{
			if constexpr (Index != static_cast<size_t>(-1))
			{
				std::get<Index>(tuple).release();
				ReleaseTupleReverse<Tuple, (Index - 1)>(tuple);
			}
		}
	}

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
		ReleaseTupleReverse(m_components);	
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
		constexpr auto LastIndex = (std::tuple_size<decltype(m_components)>::value - 1);	
		return (pEngine && (std::get<LastIndex>(pEngine->m_components).get() != nullptr));
	}
}
