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

# include "ZIPOutput.hpp"

namespace s3d::detail
{
	namespace fs = std::filesystem;

	bool ZIPDirectoryOutput::addDirectory(const StringView name)
	{
		return addEntry(name, true);
	}

	bool ZIPDirectoryOutput::openFile(const StringView name)
	{
		return addEntry(name, false);
	}

	bool ZIPDirectoryOutput::addEntry(const StringView name, const bool directory)
	{
		if (m_staging.empty() || isOpen() || m_failed || name.isEmpty())
		{
			return false;
		}

		m_failed = true;
		auto relative = ToNativePath(name);
		if (relative.has_root_path())
		{
			return false;
		}
		if (directory && (not relative.has_filename()))
		{
			relative = relative.parent_path();
		}

		fs::path current = m_staging;
		const auto parents = (directory ? relative : relative.parent_path());
		for (auto part = parents.begin(); part != parents.end();)
		{
			if ((*part == ".") || (*part == ".."))
			{
				return false;
			}
			current /= *part;
			++part;
			// Compare exact names here. Let exclusive creation also catch aliases
			// on case-insensitive or normalization-insensitive filesystems.
			auto [it, inserted] = m_directories.try_emplace(current, false);
			if (inserted && (not createDirectory(current)))
			{
				return false;
			}
			if (directory && (part == parents.end()))
			{
				if (it->second)
				{
					m_alreadyExists = true;
					return false;
				}
				it->second = true;
			}
		}

		if ((not directory) && (not createFile(current / relative.filename())))
		{
			return false;
		}

		m_failed = false;
		return true;
	}
}
