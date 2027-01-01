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
# include <cstdio>
# include <filesystem>
# include <system_error>
# include <Siv3D/IWriter.hpp>
# include <Siv3D/StringView.hpp>

namespace s3d::detail
{
	enum class ParentLinks { Resolve, Reject };

	// A staged file and files inside a staged directory share the same exclusive,
	// seekable stream. Only the owner of the entire output can publish it.
	class StagedOutput : public IWriter
	{
	public:

		StagedOutput(const StagedOutput&) = delete;
		StagedOutput& operator =(const StagedOutput&) = delete;
		~StagedOutput() override;

		[[nodiscard]]
		bool alreadyExists() const noexcept
		{
			return m_alreadyExists;
		}

		// A secondary removal error, retained across repeated cancel() calls until the next open().
		[[nodiscard]]
		std::error_code cleanupError() const noexcept
		{
			return m_cleanupError;
		}

		[[nodiscard]]
		bool isOpen() const noexcept final
		{
			return (m_file != nullptr);
		}

		[[nodiscard]]
		int64 size() const noexcept final
		{
			return m_size;
		}

		[[nodiscard]]
		int64 getPos() const noexcept final
		{
			return m_pos;
		}

		bool setPos(int64 pos) final;

		using IWriter::write;

		[[nodiscard]]
		int64 write(const void* src, int64 sizeBytes) final;

	protected:

		enum class Mode { NewFile, ReplaceExisting, NewDirectory };

		StagedOutput() = default;

		[[nodiscard]]
		static std::filesystem::path ToNativePath(FilePathView path);

		[[nodiscard]]
		bool begin(FilePathView path, Mode mode, ParentLinks links);

		[[nodiscard]]
		bool createDirectory(const std::filesystem::path& path);

		[[nodiscard]]
		bool createFile(const std::filesystem::path& path);

		[[nodiscard]]
		bool finishFile() noexcept;

		[[nodiscard]]
		bool publish();

		void discard() noexcept;

		std::filesystem::path m_staging;
		bool m_alreadyExists = false;
		bool m_failed = false;

	private:

		std::filesystem::path m_target;
		std::error_code m_cleanupError;
		Mode m_mode = Mode::NewFile;
		std::FILE* m_file = nullptr;
		int64 m_pos = 0;
		int64 m_size = 0;
	};

	// open() resolves existing parent links for ordinary saves. Extraction and HTTP
	// reject them. Only commit() publishes the file. cancel() leaves parents in place.
	class AtomicFileWriter final : public StagedOutput
	{
	public:

		[[nodiscard]]
		bool open(FilePathView path, bool overwrite = false, ParentLinks links = ParentLinks::Resolve)
		{
			return begin(path, (overwrite ? Mode::ReplaceExisting : Mode::NewFile), links);
		}

		// Optional boundary for a final cancellation/deadline check after flush and close.
		[[nodiscard]]
		bool prepareCommit() noexcept;

		[[nodiscard]]
		bool commit()
		{
			return (prepareCommit() && publish());
		}

		void cancel() noexcept
		{
			discard();
		}
	};
}
