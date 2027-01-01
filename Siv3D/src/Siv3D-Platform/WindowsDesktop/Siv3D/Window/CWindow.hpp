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
# include <atomic>
# include <Siv3D/Error/InternalEngineError.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/MessageBox/MessageBoxDetail.hpp>
# include <Siv3D/WindowState.hpp>
# include <Siv3D/Window/IWindow.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <Siv3D/Windows/ComPtr.hpp>
# include <ShObjIdl_core.h> // ITaskbarList3
# include "User32Lib.hpp"
# include "WindowClass.hpp"
# include "WindowTitle.hpp"
# include "WindowStateSync.hpp"
# include "WindowProc.hpp"
# include <Siv3D/MonitorInfo/WindowsMonitor.hpp>

namespace s3d
{
	class CWindow final : public ISiv3DWindow
	{
	public:

		CWindow() = default;

		~CWindow() override;

		void init() override;

		void update() override;

		void setWindowTitle(const String& title) override;

		const String& getWindowTitle() const noexcept override;

		void* getHandle() const noexcept override;

		const WindowState& getState() const noexcept override;

		void setStyle(WindowStyle style) override;

		void setPos(Point pos) override;

		void show() override;

		void maximize() override;

		void restore() override;

		void minimize() override;

		bool resizeByVirtualSize(Size virtualSize) override;

		bool resizeToFit(Size virtualSize) override;

		bool resizeByFrameBufferSize(Size frameBufferSize) override;

		void setMinimumFrameBufferSize(Size size) override;

		void setFullscreen(bool fullscreen, size_t monitorIndex) override;

		void setFullscreen(bool fullscreen, size_t monitorIndex, const WindowsMonitor::Functions& functions);

		void setToggleFullscreenEnabled(bool enabled) override;

		bool isToggleFullscreenEnabled() const override;

		void setTaskbarProgressBar(double progress0_1) override;

		// Engine thread only. A cursor change must not publish unrelated OS
		// geometry halfway through a frame.
		template <class F>
		void invokeOnWindowThread(F function)
		{
			auto command = WindowThreadCommand::Make(function);
			if (not ::SendMessageW(m_hWnd, WindowThreadMessage, 0, reinterpret_cast<LPARAM>(&command)))
			{
				throw InternalEngineError{ "Window thread did not accept a command" };
			}
			command.wait();
			if (command.exception) { std::rethrow_exception(command.exception); }
		}

		void destroy();

		void attach(HWND hWnd) noexcept;

		void beginStateUpdate() noexcept;

		void endStateUpdate();

		void dispatchCommand(WindowThreadCommand& command);

		const WindowState& getOSState() const noexcept;

		void onResize(bool minimized, bool maximized);

		void onFocus(bool focused);

		[[nodiscard]]
		bool isShowingMessageBox() const noexcept { return m_showingMessageBox; }

		// HWND thread, outside any state update or nested message loop.
		MessageBoxResult showMessageBox(StringView title, StringView text, MessageBoxStyle style, detail::MessageBoxButtons buttons);

		void onFrameBufferResize(Size size);

		void onBoundsUpdate();

		void onDPIChange(uint32 dpi, Point suggestedPos);

		void onEnterSizeMove();

		void onExitSizeMove();

		Size getMinTrackSize() noexcept;

		void requestToggleFullscreen();

	private:

		HWND m_hWnd = nullptr;

		HMODULE m_moduleHandle = nullptr;

		User32Lib m_user32;

		WindowClass m_windowClass;

		WindowTitle m_windowTitle;

		// All native geometry and policy below belong to the window thread.
		WindowState m_osState;

		WindowStateSync m_stateSync;

		WindowThreadCommand* m_deferredCommands = nullptr;

		int32 m_dpi = USER_DEFAULT_SCREEN_DPI;

		Size m_border{ 0, 0 };

		/// @brief フルスクリーンからウィンドウモードに復帰するときのウィンドウサイズ
		RECT m_storedWindowRect{ 0, 0, 0, 0 };

		bool m_fullscreenTransition = false;

		bool m_showingMessageBox = false;

		bool m_restoreTopmost = false;

		void restoreFullscreenTopmost();

		enum class ToggleFullscreenState : uint8
		{
			Disabled,

			Enabled,

			Requested,
		};

		std::atomic<ToggleFullscreenState> m_toggleFullscreenState = ToggleFullscreenState::Enabled;

		HDEVNOTIFY m_deviceNotificationHandle = nullptr;

		ComPtr<ITaskbarList3> m_taskbarList;

		bool m_windowShown = false;

		int32 getSystemMetrics(int32 index) const;

		Point getNativeWindowPos(Point visibleFramePos) const;

		void setWindowPos(const Rect& rect, uint32 flags);

		void showOnWindowThread();

		void setStyleOnWindowThread(WindowStyle style);

		void setPosOnWindowThread(Point pos);

		bool resizeOnWindowThread(Size newFrameBufferSize, Optional<Point> pos = none);

		bool setFullscreenOnWindowThread(bool fullscreen, size_t monitorIndex, const WindowsMonitor::Functions& functions);

		bool resize(Size size, bool virtualSize);

		template <class F>
		void applyWindowChange(F function)
		{
			const ScopeExit publish{ [this] { m_stateSync.synchronize(); } };
			invokeOnWindowThread(function);
		}
	};
}
