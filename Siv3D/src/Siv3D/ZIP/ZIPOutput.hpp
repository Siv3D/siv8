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
# include <unordered_map>
# include <Siv3D/IWriter.hpp>
# include <Siv3D/StringView.hpp>

namespace s3d::detail
{
	// Publish a file or a whole directory in one rename under an existing, trusted parent.
	class ZIPOutput final : public IWriter
	{
	public:

		ZIPOutput() = default;
		ZIPOutput(const ZIPOutput&) = delete;
		ZIPOutput& operator =(const ZIPOutput&) = delete;
		~ZIPOutput() override;

		bool open(FilePathView path, bool overwrite = false);
		bool openDirectory(FilePathView path);

		// Directory mode only. Pass validated, relative archive names.
		bool addDirectory(StringView name);
		bool openFile(StringView name);
		bool closeFile();

		bool commit();
		void cancel() noexcept;

		[[nodiscard]]
		bool alreadyExists() const noexcept
		{
			return m_alreadyExists;
		}

		[[nodiscard]]
		bool isOpen() const noexcept override
		{
			return (m_file != nullptr);
		}

		[[nodiscard]]
		int64 size() const noexcept override
		{
			return m_size;
		}

		[[nodiscard]]
		int64 getPos() const noexcept override
		{
			return m_pos;
		}

		bool setPos(int64 pos) override;

		[[nodiscard]]
		int64 write(const void* src, int64 sizeBytes) override;

	private:

		std::filesystem::path m_target;
		std::filesystem::path m_staging;

		// An implicit parent may later be named by exactly one directory entry.
		std::unordered_map<std::filesystem::path, bool> m_directories;

		std::FILE* m_file = nullptr;
		int64 m_pos = 0;
		int64 m_size = 0;
		bool m_overwrite = false;
		bool m_alreadyExists = false;
		bool m_failed = false;
		bool m_directory = false;

		bool begin(FilePathView path, bool directory, bool overwrite);
		bool addEntry(StringView name, bool directory);
		bool finishFile() noexcept;
	};
}
