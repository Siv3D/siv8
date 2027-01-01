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
# include <mutex>
# include <stop_token>
# include <Siv3D/DragDrop/IDragDrop.hpp>
# include <Siv3D/Windows/Windows.hpp>
# include <ole2.h>

namespace s3d
{
	namespace detail
	{
		class DropTargetState;
	}

	struct WindowsDragDropFunctions
	{
		decltype(::RegisterDragDrop)* registerDragDrop = ::RegisterDragDrop;
		decltype(::RevokeDragDrop)* revokeDragDrop = ::RevokeDragDrop;
		decltype(::PostMessageW)* postMessage = ::PostMessageW;
		decltype(::DoDragDrop)* doDragDrop = ::DoDragDrop;
	};

	class CDragDrop final : public ISiv3DDragDrop
	{
	public:

		explicit CDragDrop(const WindowsDragDropFunctions& functions = {});

		~CDragDrop() override;

		void init() override;

		void update() override;
		
		[[nodiscard]]
		bool isAcceptingFilePaths() const override;

		[[nodiscard]]
		bool isAcceptingText() const override;

		void acceptFilePaths(bool accept) override;

		void acceptText(bool accept) override;

		[[nodiscard]]
		Optional<DragStatus> dragOver() const override;

		[[nodiscard]]
		bool hasNewFilePaths() const override;

		[[nodiscard]]
		bool hasNewText() const override;

		void clear() override;

		[[nodiscard]]
		Array<DroppedFilePath> extractDroppedFilePaths() override;

		[[nodiscard]]
		Array<DroppedText> extractDroppedTexts() override;

		[[nodiscard]]
		bool beginDragFile(FilePathView path) override;

		[[nodiscard]]
		bool beginDragFiles(const Array<FilePath>& paths) override;

		[[nodiscard]]
		bool beginDragText(StringView text) override;

		// The engine requests cancellation before waiting for the window thread.
		void requestShutdown() noexcept;

		// OLE registration and drag loops belong to the thread that pumps the HWND.
		void initOnWindowThread();

		void shutdownOnWindowThread() noexcept;

		void process();

	private:

		enum class DragRequestType : uint8
		{
			FilePaths,
			Text,
		};

		struct DragRequest
		{
			DragRequestType type = DragRequestType::FilePaths;
			Array<FilePath> filePaths;
			String text;
		};

		bool queueDrag(DragRequest&& request);

		WindowsDragDropFunctions m_functions;

		HWND m_hWnd = nullptr;

		std::shared_ptr<detail::DropTargetState> m_pDropTargetState;

		bool m_registered = false;

		std::atomic_bool m_acceptFilePaths{ true };

		std::atomic_bool m_acceptText{ false };

		Array<DroppedFilePath> m_droppedFilePaths;

		Array<DroppedText> m_droppedTexts;

		Optional<DragStatus> m_dragOver;

		std::stop_source m_shutdown;

		std::mutex m_dragRequestMutex;

		Optional<DragRequest> m_dragRequest;

		bool m_dragInProgress = false;
	};
}
