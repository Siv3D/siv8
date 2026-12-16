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
# include <cerrno>
# include <fcntl.h>
# include <sys/stat.h>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/UUIDValue.hpp>
# include <Siv3D/Unicode.hpp>
# if SIV3D_PLATFORM(WINDOWS)
# include <io.h>
# include <share.h>
# include <Siv3D/Windows/Windows.hpp>
# else
# include <unistd.h>
# endif

namespace s3d::detail
{
	namespace fs = std::filesystem;

	namespace
	{
		[[nodiscard]]
		static fs::path ToNativePath(const FilePathView path)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			return fs::path{ path.toWstr() };
		# else
			return fs::path{ path.toUTF8() };
		# endif
		}

		[[nodiscard]]
		static bool CheckParent(const fs::path& parent)
		{
		# if SIV3D_PLATFORM(MACOS)
			const int fd = ::open(parent.c_str(), (O_RDONLY | O_DIRECTORY | O_NOFOLLOW_ANY | O_CLOEXEC));
			return ((fd >= 0) && (::close(fd) == 0));
		# else
			fs::path current = parent.root_path();
			for (const auto& part : parent.relative_path())
			{
				current /= part;
			# if SIV3D_PLATFORM(WINDOWS)
				const DWORD attributes = ::GetFileAttributesW(current.c_str());
				if ((attributes == INVALID_FILE_ATTRIBUTES) || (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
					|| not (attributes & FILE_ATTRIBUTE_DIRECTORY))
			# else
				std::error_code error;
				if (not fs::is_directory(fs::symlink_status(current, error)))
			# endif
				{
					return false;
				}
			}
			return true;
		# endif
		}

		[[nodiscard]]
		static bool CreatePrivateDirectory(const fs::path& path, bool& alreadyExists)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			if (::CreateDirectoryW(path.c_str(), nullptr))
			{
				return true;
			}
			alreadyExists = (::GetLastError() == ERROR_ALREADY_EXISTS);
		# else
			if (::mkdir(path.c_str(), 0700) == 0)
			{
				return true;
			}
			alreadyExists = (errno == EEXIST);
		# endif
			return false;
		}

		[[nodiscard]]
		static std::FILE* CreateExclusiveFile(const fs::path& path, bool& alreadyExists)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			int fd = -1;
			const errno_t result = ::_wsopen_s(&fd, path.c_str(),
				(_O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY | _O_NOINHERIT), _SH_DENYRW, (_S_IREAD | _S_IWRITE));
			if (result != 0)
			{
				alreadyExists = (result == EEXIST);
				return nullptr;
			}
			if (auto* file = ::_fdopen(fd, "wb"))
			{
				return file;
			}
			::_close(fd);
			::_wunlink(path.c_str());
		# else
			const int fd = ::open(path.c_str(), (O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC
			# if SIV3D_PLATFORM(MACOS)
				| O_NOFOLLOW_ANY
			# endif
				), 0600);
			if (fd < 0)
			{
				alreadyExists = (errno == EEXIST);
				return nullptr;
			}
			if (auto* file = ::fdopen(fd, "wb"))
			{
				return file;
			}
			::close(fd);
			::unlink(path.c_str());
		# endif
			return nullptr;
		}

		[[nodiscard]]
		static bool Publish(const fs::path& staging, const fs::path& target, const bool overwrite, bool& alreadyExists)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			const DWORD flags = (overwrite ? MOVEFILE_REPLACE_EXISTING : 0);
			for (int32 retries = 0;; ++retries)
			{
				if (::MoveFileExW(staging.c_str(), target.c_str(), flags))
				{
					return true;
				}
				const DWORD error = ::GetLastError();
				if ((error != ERROR_ACCESS_DENIED) || (retries == 2))
				{
					alreadyExists = ((error == ERROR_ALREADY_EXISTS) || (error == ERROR_FILE_EXISTS));
					break;
				}
				// NTFS can briefly deny a rename just after close. Keep the original overwrite policy.
				::Sleep(1);
			}
		# else
			// A prior existence check cannot prevent another creator winning the race.
		# if SIV3D_PLATFORM(MACOS)
			if (::renamex_np(staging.c_str(), target.c_str(), (RENAME_NOFOLLOW_ANY | (overwrite ? 0 : RENAME_EXCL))) == 0)
		# else
			if (::renameat2(AT_FDCWD, staging.c_str(), AT_FDCWD, target.c_str(), (overwrite ? 0 : RENAME_NOREPLACE)) == 0)
		# endif
			{
				return true;
			}
			alreadyExists = (errno == EEXIST);
		# endif
			return false;
		}
	}

	ZIPOutput::~ZIPOutput()
	{
		cancel();
	}

	bool ZIPOutput::open(const FilePathView path, const bool overwrite)
	{
		return begin(path, false, overwrite);
	}

	bool ZIPOutput::openDirectory(const FilePathView path)
	{
		return begin(path, true, false);
	}

	bool ZIPOutput::begin(const FilePathView path, const bool directory, const bool overwrite)
	{
		cancel();
		m_failed = false;
		m_alreadyExists = false;
		m_directory = directory;
		m_overwrite = overwrite;
		if (path.isEmpty() || path.contains(U'\0') || (not Unicode::ValidateUTF32(path)))
		{
			return false;
		}

		std::error_code error;
		m_target = fs::absolute(ToNativePath(path), error);
		if (error)
		{
			return false;
		}

	# if SIV3D_PLATFORM(MACOS)
		// Accept the system aliases without allowing other symlink components.
		const auto& native = m_target.native();
		if (native.starts_with("/tmp/") || native.starts_with("/var/") || native.starts_with("/etc/"))
		{
			m_target = ("/private" + native);
		}
	# endif

		if (directory && (not m_target.has_filename()))
		{
			m_target = m_target.parent_path();
		}
		const auto filename = m_target.filename();
		const auto parent = m_target.parent_path();
		if (filename.empty() || (filename == ".") || (filename == "..")
			|| (not CheckParent(parent)) || FileSystem::IsResourcePath(path))
		{
			return false;
		}

		const auto status = fs::symlink_status(m_target, error);
		if (status.type() != fs::file_type::not_found)
		{
			if (error || (not overwrite) || (not fs::is_regular_file(status)))
			{
				m_alreadyExists = fs::exists(status);
				return false;
			}
		}

		auto temp = (parent / (".siv3d-" + UUIDValue::Generate().to_string()));
		if (directory)
		{
			if (not CreatePrivateDirectory(temp, m_alreadyExists))
			{
				return false;
			}
		}
		else if (not (m_file = CreateExclusiveFile(temp, m_alreadyExists)))
		{
			return false;
		}

		m_staging = std::move(temp);
		return true;
	}

	bool ZIPOutput::addDirectory(const StringView name)
	{
		return addEntry(name, true);
	}

	bool ZIPOutput::openFile(const StringView name)
	{
		return addEntry(name, false);
	}

	bool ZIPOutput::addEntry(const StringView name, const bool directory)
	{
		if ((not m_directory) || m_staging.empty() || m_file || m_failed || name.isEmpty())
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
			if (inserted && (not CreatePrivateDirectory(current, m_alreadyExists)))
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

		if (not directory)
		{
			m_file = CreateExclusiveFile((current / relative.filename()), m_alreadyExists);
			if (not m_file)
			{
				return false;
			}
		}

		m_failed = false;
		return true;
	}

	bool ZIPOutput::setPos(const int64 pos)
	{
		if ((not m_file) || m_failed || (pos < 0) || (m_size < pos))
		{
			return false;
		}

		if (pos != m_pos)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			m_failed = (::_fseeki64(m_file, pos, SEEK_SET) != 0);
		# else
			m_failed = (::fseeko(m_file, pos, SEEK_SET) != 0);
		# endif
			if (m_failed)
			{
				return false;
			}
			m_pos = pos;
		}
		return true;
	}

	int64 ZIPOutput::write(const void* const src, const int64 sizeBytes)
	{
		if ((not m_file) || m_failed || (sizeBytes <= 0))
		{
			return 0;
		}
		if ((not src) || ((INT64_MAX - m_pos) < sizeBytes))
		{
			m_failed = true;
			return 0;
		}
		const auto written = static_cast<int64>(std::fwrite(src, 1, static_cast<size_t>(sizeBytes), m_file));
		m_pos += written;
		m_size = std::max(m_size, m_pos);
		m_failed = (written != sizeBytes);
		return written;
	}

	bool ZIPOutput::finishFile() noexcept
	{
		if (m_file)
		{
			const bool flushed = ((std::fflush(m_file) == 0) && (std::ferror(m_file) == 0));
			const bool closed = (std::fclose(m_file) == 0);
			m_file = nullptr;
			m_pos = m_size = 0;
			m_failed = (m_failed || (not flushed) || (not closed));
		}
		return (not m_failed);
	}

	bool ZIPOutput::closeFile()
	{
		return (m_directory && m_file && finishFile());
	}

	bool ZIPOutput::commit()
	{
		if (m_staging.empty() || (not finishFile()) || (not Publish(m_staging, m_target, m_overwrite, m_alreadyExists)))
		{
			cancel();
			return false;
		}
		m_staging.clear();
		m_directories.clear();
		return true;
	}

	void ZIPOutput::cancel() noexcept
	{
		finishFile();
		if (not m_staging.empty())
		{
			std::error_code error;
			fs::remove_all(m_staging, error);
			m_staging.clear();
		}
		m_directories.clear();
	}
}
