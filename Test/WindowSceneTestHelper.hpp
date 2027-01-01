//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# pragma once
# include "Siv3DTest.hpp"

namespace s3d::Test
{
	// Capture values only; each test owns its restoration sequence.
	struct WindowSceneSnapshot
	{
		const WindowState window = Window::GetState();
		const SceneConfig config = Scene::GetConfig();
	};

	inline void PauseForWindowTransition()
	{
		// Avoid rapid desktop flashing without advancing another frame.
		System::Sleep(500);
	}

	inline void SetFullscreenWithPause(const bool fullscreen, const size_t monitorIndex = System::GetCurrentMonitorIndex())
	{
		Window::SetFullscreen(fullscreen, monitorIndex);
		PauseForWindowTransition();
	}

	inline void UpdateWithPause()
	{
		REQUIRE(System::Update());
		PauseForWindowTransition();
	}

	enum class WindowSizeUnit
	{
		Virtual,
		FrameBuffer,
	};

	inline bool ResizeWindow(const Size size, const WindowSizeUnit unit, const CenterWindow centerWindow = CenterWindow::No)
	{
		return ((unit == WindowSizeUnit::Virtual)
			? Window::Resize(size, centerWindow)
			: Window::ResizePixels(size, centerWindow));
	}

	enum class PlacementOrder
	{
		PositionThenSize,
		SizeThenPosition,
	};

	inline void RestorePlacement(const WindowState& window, const WindowSizeUnit unit, const PlacementOrder order)
	{
		const Size size = ((unit == WindowSizeUnit::Virtual) ? window.virtualSize : window.frameBufferSize);

		if (order == PlacementOrder::PositionThenSize)
		{
			Window::SetPos(window.bounds.pos);
			ResizeWindow(size, unit);
		}
		else
		{
			ResizeWindow(size, unit);
			Window::SetPos(window.bounds.pos);
		}
	}
}
