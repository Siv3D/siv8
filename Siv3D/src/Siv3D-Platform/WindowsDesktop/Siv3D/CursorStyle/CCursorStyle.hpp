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
# include <array>
# include <Siv3D/HashMap.hpp>
# include <Siv3D/UniqueResource.hpp>
# include <Siv3D/CursorStyle/ICursorStyle.hpp>
# include <Siv3D/Windows/Windows.hpp>

namespace s3d
{
	class CCursorStyle final : public ISiv3DCursorStyle
	{
	public:

		CCursorStyle() = default;

		~CCursorStyle() override;

		void init() override;

		void update() override;

		void setDefaultStyle(CursorStyle style) override;

		bool registerCustomStyle(StringView name, const Image& image, Point hotSpot, IsAlphaPremultiplied isAlphaPremultiplied) override;

		void unregisterCustomStyle(StringView name) override;

		void clearCustomStyles() override;

		void requestStyle(CursorStyle style) override;

		void requestStyle(StringView name) override;

		void onSetCursor() override;

		void shutdownOnWindowThread() noexcept;

	private:

		// Only the HWND thread reads and writes the handle used by WM_SETCURSOR.
		HICON m_windowCursor = nullptr;

		// The engine thread owns the handles and remembers the last completed selection.
		std::array<HICON, 11> m_systemCursors{};

		HICON m_currentCursor = nullptr;
		
		HICON m_defaultCursor = nullptr;
		
		HICON m_requestedCursor = nullptr;

		static void CursorDeleter(HICON h);

		HashMap<String, UniqueResource<HICON, decltype(&CursorDeleter)>> m_customCursors;

		void selectCursor(HICON cursor);

		void detachCursor(HICON cursor);
	};
}
