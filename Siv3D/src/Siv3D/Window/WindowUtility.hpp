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
# include <Siv3D/Common.hpp>
# include <Siv3D/Point.hpp>

namespace s3d::WindowMisc
{
	// available is the work area minus the visible frame, in desktop units.
	[[nodiscard]]
	Size FitVirtualSize(Size requested, Size available, double desktopScale) noexcept;

	// Native centering only; the public Window operation applies Scene afterward.
	bool CenterWindowOnCurrentScreen();

	bool CenterWindowOnScreen(size_t monitorIndex);
}
