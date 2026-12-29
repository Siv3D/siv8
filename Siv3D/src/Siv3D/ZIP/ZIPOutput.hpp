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
# include <unordered_map>
# include "../FileSystem/AtomicFileWriter.hpp"

namespace s3d::detail
{
	// Extract validated relative names into a private directory, then publish the whole tree.
	class ZIPDirectoryOutput final : public StagedOutput
	{
	public:

		[[nodiscard]]
		bool open(FilePathView path)
		{
			m_directories.clear();
			return begin(path, Mode::NewDirectory, ParentLinks::Reject);
		}

		[[nodiscard]]
		bool addDirectory(StringView name);

		[[nodiscard]]
		bool openFile(StringView name);

		[[nodiscard]]
		bool closeFile() noexcept
		{
			return (isOpen() && finishFile());
		}

		[[nodiscard]]
		bool commit()
		{
			return publish();
		}

	private:

		// An implicit parent may later be named by exactly one directory entry.
		std::unordered_map<std::filesystem::path, bool> m_directories;

		bool addEntry(StringView name, bool directory);
	};
}
