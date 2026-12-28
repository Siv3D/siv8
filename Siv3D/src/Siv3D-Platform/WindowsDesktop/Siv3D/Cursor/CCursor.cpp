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

# include "CCursor.hpp"
# include <Siv3D/Time.hpp>
# include <Siv3D/WindowState.hpp>
# include <Siv3D/EngineLog.hpp>
# include <Siv3D/AppAutomation/IAppAutomation.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Renderer/IRenderer.hpp>
# include <Siv3D/Scene/SceneUtility.hpp>
# include <Siv3D/Engine/Siv3DEngine.hpp>

namespace s3d
{
	namespace
	{
		/// @brief スクリーンカーソル座標を返します。
		/// @return スクリーンカーソル座標
		[[nodiscard]]
		static Point GetCursorScreenPos()
		{
			POINT screenPos;
			::GetCursorPos(&screenPos);
			return{ screenPos.x, screenPos.y };
		}

		/// @brief 補正前のクライアントカーソル座標を返します。
		/// @param screenPos スクリーンカーソル座標
		/// @param hWnd ウィンドウハンドル
		/// @return 補正前のクライアントカーソル座標
		[[nodiscard]]
		static Point GetCursorRawClientPos(const Point screenPos, const HWND hWnd)
		{
			POINT clientPos{ screenPos.x, screenPos.y };
			::ScreenToClient(hWnd, &clientPos);	
			return{ clientPos.x, clientPos.y };
		}

		static void ConfineCursor(const HWND hWnd)
		{
			RECT clientRect;
			POINT leftTop{};
			if ((not ::GetClientRect(hWnd, &clientRect)) || (not ::ClientToScreen(hWnd, &leftTop)))
			{
				return;
			}

			RECT clipRect{ leftTop.x, leftTop.y,
				leftTop.x + Max<int32>(clientRect.right - 1, 0),
				leftTop.y + Max<int32>(clientRect.bottom - 1, 0) };
			::ClipCursor(&clipRect);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	(destructor)
	//
	////////////////////////////////////////////////////////////////

	CCursor::~CCursor()
	{
		LOG_SCOPED_DEBUG("CCursor::~CCursor()");
	}

	////////////////////////////////////////////////////////////////
	//
	//	init
	//
	////////////////////////////////////////////////////////////////

	void CCursor::init()
	{
		LOG_SCOPED_DEBUG("CCursor::init()");

		m_hWnd = static_cast<HWND>(SIV3D_ENGINE(Window)->getHandle());

		{
			const Point screenPos = GetCursorScreenPos();
			const Point rawClientPos = GetCursorRawClientPos(screenPos, m_hWnd);
			updateHighTemporalResolutionCursorPos(rawClientPos);

			const double windowScaling = SIV3D_ENGINE(Window)->getState().scaling;		
			m_transform.setBaseWindow({ windowScaling, RectF{} });
			m_state.advanceRaw(screenPos, rawClientPos);
			m_state.refreshTransformed(m_transform);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	updateHighTemporalResolutionCursorPos
	//
	////////////////////////////////////////////////////////////////

	void CCursor::updateHighTemporalResolutionCursorPos(const Point rawClientPos)
	{
		m_highTemporalResolutionCursor.add(rawClientPos);
	}

	////////////////////////////////////////////////////////////////
	//
	//	update
	//
	////////////////////////////////////////////////////////////////

	void CCursor::update(const AutomationInput* input)
	{
		// The window thread can still enqueue physical samples during playback.
		m_highTemporalResolutionCursor.update();
		m_transform.setBaseWindow(SIV3D_ENGINE(Renderer)->getLetterboxComposition());

		if (input)
		{
			POINT origin{};
			::ClientToScreen(m_hWnd, &origin);
			m_state.advanceScene(input->cursor, (input->frame == 0), m_transform, Point{ origin.x, origin.y }, 1.0);
		}
		else
		{
			restoreClipping();
			Point screenPos;

			if (false/*const auto touchPos = static_cast<CMouse*>(SIV3D_ENGINE(Mouse))->getPrimaryTouchPos()*/)
			{
				//screenPos.x = touchPos->x;
				//screenPos.y = touchPos->y;
			}
			else
			{
				screenPos = GetCursorScreenPos();
			}

			const Point rawClientPos = GetCursorRawClientPos(screenPos, m_hWnd);
			updateHighTemporalResolutionCursorPos(rawClientPos);
			
			m_state.advanceRaw(screenPos, rawClientPos);
		}

		m_state.refreshTransformed(m_transform);
		m_captured = false;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getState
	//
	////////////////////////////////////////////////////////////////

	void CCursor::updateBaseWindowTransform()
	{
		if (m_transform.setBaseWindow(SIV3D_ENGINE(Renderer)->getLetterboxComposition()))
		{
			m_state.refreshTransformed(m_transform);
		}
	}

	const CursorState& CCursor::getState() const
	{
		return m_state;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getHighTemporalResolutionCursorPos
	//
	////////////////////////////////////////////////////////////////

	Array<std::pair<int64, Point>> CCursor::getHighTemporalResolutionCursorPos() const
	{
		if (m_state.isReplaying())
		{
			return{};
		}

		return m_highTemporalResolutionCursor.get();
	}

	////////////////////////////////////////////////////////////////
	//
	//	setPos
	//
	////////////////////////////////////////////////////////////////

	void CCursor::setPos(const Point pos)
	{
		if (m_state.isReplaying())
		{
			return;
		}

		const Vec2 rawPos = m_transform.all.transformPoint(Vec2{ pos });
		POINT point{ static_cast<int32>(rawPos.x), static_cast<int32>(rawPos.y) };
		
		::ClientToScreen(m_hWnd, &point);
		::SetCursorPos(point.x, point.y);

		update();
	}

	////////////////////////////////////////////////////////////////
	//
	//	getBaseWindowTransform
	//
	////////////////////////////////////////////////////////////////

	const Mat3x2& CCursor::getBaseWindowTransform() const noexcept
	{
		return m_transform.baseWindow;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getCameraTransform
	//
	////////////////////////////////////////////////////////////////

	const Mat3x2& CCursor::getCameraTransform() const noexcept
	{
		return m_transform.camera;
	}

	////////////////////////////////////////////////////////////////
	//
	//	getLocalTransform
	//
	////////////////////////////////////////////////////////////////

	const Mat3x2& CCursor::getLocalTransform() const noexcept
	{
		return m_transform.local;
	}

	////////////////////////////////////////////////////////////////
	//
	//	setCameraTransform
	//
	////////////////////////////////////////////////////////////////

	void CCursor::setCameraTransform(const Mat3x2& matrix)
	{
		if (m_transform.setCamera(matrix))
		{
			m_state.refreshTransformed(m_transform);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	setLocalTransform
	//
	////////////////////////////////////////////////////////////////

	void CCursor::setLocalTransform(const Mat3x2& matrix)
	{
		if (m_transform.setLocal(matrix))
		{
			m_state.refreshTransformed(m_transform);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	isClippedToWindow
	//
	////////////////////////////////////////////////////////////////

	bool CCursor::isClippedToWindow() const noexcept
	{
		return m_clippedToWindow;
	}

	////////////////////////////////////////////////////////////////
	//
	//	clipToWindow
	//
	////////////////////////////////////////////////////////////////

	void CCursor::clipToWindow(const bool clip)
	{
		if (m_state.isReplaying() || (clip == m_clippedToWindow))
		{
			return;
		}

		if (clip)
		{
			m_clippedToWindow = true;
			restoreClipping();
		}
		else
		{
			suspendClipping();
			m_clippedToWindow = false;
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	suspendClipping, restoreClipping
	//
	////////////////////////////////////////////////////////////////

	void CCursor::suspendClipping() const noexcept
	{
		if (m_clippedToWindow && (::GetForegroundWindow() == m_hWnd))
		{
			::ClipCursor(nullptr);
		}
	}

	void CCursor::restoreClipping() const noexcept
	{
		// ClipCursor is shared with other applications. If focus moved
		// elsewhere, the first foreground update will restore the clip.
		if (m_clippedToWindow && (::GetForegroundWindow() == m_hWnd) && (not ::IsIconic(m_hWnd)))
		{
			ConfineCursor(m_hWnd);
		}
	}

	////////////////////////////////////////////////////////////////
	//
	//	setCapture
	//
	////////////////////////////////////////////////////////////////

	void CCursor::setCapture(const bool captured) noexcept
	{
		m_captured = captured;
	}

	////////////////////////////////////////////////////////////////
	//
	//	isCaptured
	//
	////////////////////////////////////////////////////////////////

	bool CCursor::isCaptured() const noexcept
	{
		return m_captured;
	}
}
