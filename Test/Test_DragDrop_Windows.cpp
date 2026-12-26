//-----------------------------------------------
//
// This file is part of the Siv3D Engine.
// Copyright (c) 2008-2026 Ryo Suzuki
// Copyright (c) 2016-2026 OpenSiv3D Project
// Licensed under the MIT License.
//
//-----------------------------------------------

# include "Siv3DTest.hpp"

# if SIV3D_PLATFORM(WINDOWS)

# include <Siv3D/DragDrop/CDragDrop.hpp>
# include <Siv3D/Window/WindowProc.hpp>
# include <Siv3D/Windows/ComPtr.hpp>

namespace
{
	// Use the real data object, drop source and target without starting an OS drag.
	struct DragFixture
	{
		inline static DragFixture* active = nullptr;
		DragFixture* previous = active;
		HWND window = nullptr;
		ComPtr<IDropTarget> target;
		ComPtr<IDropSource> source;
		Array<UINT> messages;
		bool postSucceeds = true;
		bool stopDuringDrag = false;
		int32 dragCount = 0;
		int32 revokeCount = 0;

		static HRESULT WINAPI Register(HWND window, IDropTarget* target)
		{
			active->window = window;
			active->target = target;
			return S_OK;
		}

		static HRESULT WINAPI Revoke(HWND window)
		{
			CHECK(window == active->window);
			++active->revokeCount;
			active->target.Reset();
			return S_OK;
		}

		static BOOL WINAPI Post(HWND window, UINT message, WPARAM wParam, LPARAM lParam)
		{
			CHECK(window == active->window);
			CHECK(wParam == 0);
			CHECK(lParam == 0);
			active->messages.push_back(message);
			return active->postSucceeds;
		}

		static HRESULT WINAPI Drag(IDataObject* data, IDropSource* source, DWORD allowed, DWORD* effect)
		{
			auto& f = *active;
			++f.dragCount;
			f.source = source;
			CHECK(allowed == DROPEFFECT_COPY);
			CHECK(source->QueryContinueDrag(FALSE, MK_LBUTTON) == S_OK);
			CHECK(source->QueryContinueDrag(TRUE, MK_LBUTTON) == DRAGDROP_S_CANCEL);

			// A nested dispatch cannot consume the same request or admit a second one.
			f.drag.process();
			CHECK_FALSE(f.drag.beginDragText(U"nested"));
			if (f.stopDuringDrag)
			{
				f.drag.requestShutdown();
				CHECK(source->QueryContinueDrag(FALSE, MK_LBUTTON) == DRAGDROP_S_CANCEL);
				return DRAGDROP_S_CANCEL;
			}

			REQUIRE(source->QueryContinueDrag(FALSE, 0) == DRAGDROP_S_DROP);
			REQUIRE(f.target->Drop(data, 0, POINTL{}, effect) == S_OK);
			CHECK(*effect == DROPEFFECT_COPY);
			return DRAGDROP_S_DROP;
		}

		CDragDrop drag{ WindowsDragDropFunctions{ Register, Revoke, Post, Drag } };

		DragFixture()
		{
			active = this;
			drag.initOnWindowThread();
			drag.init();
		}

		~DragFixture()
		{
			drag.shutdownOnWindowThread();
			active = previous;
		}
	};
}

TEST_CASE("DragDrop.Windows.post_failure_rolls_back_and_one_request_runs_once")
{
	DragFixture f;
	REQUIRE(f.window != nullptr);
	CHECK_FALSE(f.drag.beginDragText(U""));
	CHECK_FALSE(f.drag.beginDragFiles({}));
	CHECK(f.messages.isEmpty());

	f.postSucceeds = false;
	CHECK_FALSE(f.drag.beginDragText(U"rejected"));
	f.drag.process();
	CHECK(f.dragCount == 0);

	f.postSucceeds = true;
	f.drag.acceptText(true);
	String text = U"drag 日本語 🐥";
	REQUIRE(f.drag.beginDragText(text));
	text.clear();
	CHECK_FALSE(f.drag.beginDragText(U"duplicate"));
	CHECK(f.messages == Array<UINT>{ BeginDragMessage, BeginDragMessage });
	CHECK(f.dragCount == 0);
	f.drag.process();
	f.drag.process();
	CHECK(f.dragCount == 1);
	f.drag.update();
	const auto items = f.drag.extractDroppedTexts();
	REQUIRE(items.size() == 1);
	CHECK(items.front().text == U"drag 日本語 🐥");

	const FilePath path = FileSystem::GetExecutablePath();
	REQUIRE(f.drag.beginDragFile(path));
	f.drag.process();
	REQUIRE(f.drag.beginDragFiles({ path, path }));
	f.drag.process();
	CHECK(f.dragCount == 3);
	CHECK(f.messages.size() == 4);
	f.drag.update();
	const auto files = f.drag.extractDroppedFilePaths();
	REQUIRE(files.size() == 3);
	for (const auto& file : files) { CHECK(file.path == FileSystem::FullPath(path)); }
}

TEST_CASE("DragDrop.Windows.shutdown_cancels_pending_and_active_drags")
{
	ComPtr<IDropSource> retained;
	{
		DragFixture f;
		REQUIRE(f.drag.beginDragText(U"cancel"));
		SECTION("posted")
		{
			f.drag.requestShutdown();
			f.drag.process();
			CHECK(f.dragCount == 0);
			CHECK(f.messages == Array<UINT>{ BeginDragMessage });
		}
		SECTION("in the modal loop")
		{
			f.stopDuringDrag = true;
			f.drag.process();
			CHECK(f.dragCount == 1);
			CHECK(f.messages == Array<UINT>{ BeginDragMessage });
			retained = f.source;
		}
		CHECK_FALSE(f.drag.beginDragText(U"after shutdown"));
		f.drag.shutdownOnWindowThread();
		f.drag.shutdownOnWindowThread();
		CHECK(f.revokeCount == 1);
	}
	if (retained) { CHECK(retained->QueryContinueDrag(FALSE, 0) == DRAGDROP_S_CANCEL); }
}

# endif
