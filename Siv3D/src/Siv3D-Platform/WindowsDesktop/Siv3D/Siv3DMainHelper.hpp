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
# include <Siv3D/FunctionRef.hpp>

namespace s3d
{
	class CWindow;

	void RequestWindowDestruction(CWindow& window);

	// Only the worker running Main() may submit a synchronous modal operation.
	[[nodiscard]]
	bool RunModalOnWindowLoop(FunctionRef<void()> show);

	void SetWorkingDirectory();

	[[nodiscard]]
	bool WinMainInit();

	void WinMainExit();

	void MainSEH();

	void PumpMessages();
}
