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

# include "AtomicFileWriter.hpp"
# include <algorithm>
# include <cerrno>
# include <fcntl.h>
# include <iterator>
# include <sys/stat.h>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/UUIDValue.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Utility.hpp>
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
		// Resolve the existing prefix once. weakly_canonical() would also fold a
		// missing/.. suffix, which must fail before creating any directories.
		[[nodiscard]]
		static fs::path ResolveParent(const fs::path& parent)
		{
			auto prefix = parent;
			auto suffix = parent.end();
			std::error_code error;
			for (;;)
			{
				auto resolved = fs::canonical(prefix, error);
				if (not error)
				{
					for (; suffix != parent.end(); ++suffix)
					{
						resolved /= *suffix;
					}
					return resolved;
				}
				if ((error != std::errc::no_such_file_or_directory) || (not prefix.has_relative_path()))
				{
					return {};
				}
				--suffix;
				if (suffix->has_root_path() || (*suffix == ".."))
				{
					return {};
				}
				prefix = prefix.parent_path();
			}
		}

		[[nodiscard]]
		static bool PrepareParent(const fs::path& parent)
		{
		# if SIV3D_PLATFORM(WINDOWS)
			fs::path current = parent.root_path();
			const auto relative = parent.relative_path();
			// A drive-qualified component can replace the prefix in path::operator/=.
			if (std::any_of(relative.begin(), relative.end(), [](const fs::path& part)
				{ return (part.has_root_path() || (part == L"..")); }))
			{
				return false;
			}
			for (const auto& part : relative)
			{
				current /= part;
				DWORD attributes = ::GetFileAttributesW(current.c_str());
				if (attributes == INVALID_FILE_ATTRIBUTES)
				{
					const DWORD error = ::GetLastError();
					if ((error != ERROR_FILE_NOT_FOUND) && (error != ERROR_PATH_NOT_FOUND))
					{
						return false;
					}
					if ((not ::CreateDirectoryW(current.c_str(), nullptr)) && (::GetLastError() != ERROR_ALREADY_EXISTS))
					{
						return false;
					}
					// Another writer may have created this component first. Check it in either case.
					attributes = ::GetFileAttributesW(current.c_str());
				}
				if ((attributes == INVALID_FILE_ATTRIBUTES) || (attributes & FILE_ATTRIBUTE_REPARSE_POINT)
					|| not (attributes & FILE_ATTRIBUTE_DIRECTORY))
				{
					return false;
				}
			}
			return true;
		# else
			// Open the existing prefix without following links. Only the remaining suffix may be created.
		# if SIV3D_PLATFORM(MACOS)
			constexpr int32 Flags = (O_RDONLY | O_DIRECTORY | O_NOFOLLOW_ANY | O_CLOEXEC);
			int fd = ::open(parent.c_str(), Flags);
			if (fd >= 0)
			{
				return (::close(fd) == 0);
			}
			if (errno != ENOENT)
			{
				return false;
			}

			auto ancestor = parent;
			auto part = parent.end();
			do
			{
				// Never create a directory just to back out of it.
				if ((not ancestor.has_relative_path()) || (ancestor.filename() == ".."))
				{
					return false;
				}
				ancestor = ancestor.parent_path();
				--part;
				fd = ::open(ancestor.c_str(), Flags);
			} while ((fd < 0) && (errno == ENOENT));
		# else
			// Without O_NOFOLLOW_ANY, check each component starting at the root.
			constexpr int32 Flags = (O_PATH | O_DIRECTORY | O_NOFOLLOW | O_CLOEXEC);
			int fd = ::open(parent.root_path().c_str(), Flags);
			auto part = std::next(parent.begin());
		# endif
			if (fd < 0)
			{
				return false;
			}
			const ScopeExit closeDirectory{ [&fd] { ::close(fd); } };
		# if not SIV3D_PLATFORM(MACOS)
			for (; part != parent.end(); ++part)
			{
				const int next = ::openat(fd, part->c_str(), Flags);
				if (next < 0)
				{
					if ((errno != ENOENT) || (std::find(part, parent.end(), "..") != parent.end()))
					{
						return false;
					}
					break;
				}
				::close(fd);
				fd = next;
			}
		# endif
			for (; part != parent.end(); ++part)
			{
				// Even on EEXIST, open the actual directory before using it as the next parent.
				if ((::mkdirat(fd, part->c_str(), 0700) != 0) && (errno != EEXIST))
				{
					return false;
				}
				const int next = ::openat(fd, part->c_str(), Flags);
				if (next < 0)
				{
					return false;
				}
				::close(fd);
				fd = next;
			}
			return true;
		# endif
		}

		[[nodiscard]]
		static bool RenameOutput(const fs::path& staging, const fs::path& target, const bool overwrite, bool& alreadyExists)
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

	fs::path StagedOutput::ToNativePath(const FilePathView path)
	{
	# if SIV3D_PLATFORM(WINDOWS)
		return fs::path{ path.toWstr() };
	# else
		return fs::path{ path.toUTF8() };
	# endif
	}

	StagedOutput::~StagedOutput()
	{
		discard();
	}

	bool StagedOutput::begin(const FilePathView path, const Mode mode, const ParentLinks links)
	{
		discard();
		m_cleanupError.clear();
		m_failed = false;
		m_alreadyExists = false;
		m_mode = mode;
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

		if ((mode == Mode::NewDirectory) && (not m_target.has_filename()))
		{
			m_target = m_target.parent_path();
		}
		const auto filename = m_target.filename();
		if (filename.empty() || filename.has_root_path() || (filename == ".") || (filename == "..")
			|| FileSystem::IsResourcePath(path))
		{
			return false;
		}

		auto parent = m_target.parent_path();
		if (links == ParentLinks::Resolve)
		{
			parent = ResolveParent(parent);
			if (parent.empty())
			{
				return false;
			}
			// Keep staging, publication and cleanup on the same resolved path even if
			// the original alias is retargeted. Never resolve the final file itself.
			m_target = (parent / filename);
		}
		if (not PrepareParent(parent))
		{
			return false;
		}

		const auto status = fs::symlink_status(m_target, error);
		if ((status.type() != fs::file_type::not_found)
			&& (error || (mode != Mode::ReplaceExisting) || (not fs::is_regular_file(status))))
		{
			m_alreadyExists = fs::exists(status);
			return false;
		}

		auto temp = (parent / (".siv3d-" + UUIDValue::Generate().to_string()));
		const bool created = ((mode == Mode::NewDirectory) ? createDirectory(temp) : createFile(temp));
		if (not created)
		{
			// A collision on a temporary name is not a conflict at the destination.
			m_alreadyExists = false;
			return false;
		}

		// Only take responsibility for cleanup after exclusive creation succeeds.
		m_staging = std::move(temp);
		return true;
	}

	bool StagedOutput::createDirectory(const fs::path& path)
	{
	# if SIV3D_PLATFORM(WINDOWS)
		if (::CreateDirectoryW(path.c_str(), nullptr))
		{
			return true;
		}
		m_alreadyExists = (::GetLastError() == ERROR_ALREADY_EXISTS);
	# else
		if (::mkdir(path.c_str(), 0700) == 0)
		{
			return true;
		}
		m_alreadyExists = (errno == EEXIST);
	# endif
		return false;
	}

	bool StagedOutput::createFile(const fs::path& path)
	{
	# if SIV3D_PLATFORM(WINDOWS)
		int fd = -1;
		const errno_t result = ::_wsopen_s(&fd, path.c_str(),
			(_O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY | _O_NOINHERIT), _SH_DENYRW, (_S_IREAD | _S_IWRITE));
		if (result != 0)
		{
			m_alreadyExists = (result == EEXIST);
			return false;
		}
		m_file = ::_fdopen(fd, "wb");
		if (m_file)
		{
			return true;
		}
		::_close(fd);
	# else
		const int fd = ::open(path.c_str(), (O_WRONLY | O_CREAT | O_EXCL | O_CLOEXEC
		# if SIV3D_PLATFORM(MACOS)
			| O_NOFOLLOW_ANY
		# endif
			), 0600);
		if (fd < 0)
		{
			m_alreadyExists = (errno == EEXIST);
			return false;
		}
		m_file = ::fdopen(fd, "wb");
		if (m_file)
		{
			return true;
		}
		::close(fd);
	# endif
		// fdopen failed after exclusive creation, before begin() could take ownership.
		fs::remove(path, m_cleanupError);
		return false;
	}

	bool StagedOutput::setPos(const int64 pos)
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

	int64 StagedOutput::write(const void* const src, const int64 sizeBytes)
	{
		if (m_failed || (sizeBytes <= 0))
		{
			return 0;
		}
		if ((not m_file) || (not src) || ((INT64_MAX - m_pos) < sizeBytes))
		{
			m_failed = true;
			return 0;
		}
		const auto written = static_cast<int64>(std::fwrite(src, 1, static_cast<size_t>(sizeBytes), m_file));
		m_pos += written;
		m_size = Max(m_size, m_pos);
		m_failed = (written != sizeBytes);
		return written;
	}

	bool StagedOutput::finishFile() noexcept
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

	bool StagedOutput::publish()
	{
		if (m_staging.empty() || isOpen() || m_failed
			|| (not RenameOutput(m_staging, m_target, (m_mode == Mode::ReplaceExisting), m_alreadyExists)))
		{
			discard();
			return false;
		}
		m_staging.clear();
		return true;
	}

	void StagedOutput::discard() noexcept
	{
		(void)finishFile();
		if (not m_staging.empty())
		{
			if (m_mode == Mode::NewDirectory)
			{
				fs::remove_all(m_staging, m_cleanupError);
			}
			else
			{
				fs::remove(m_staging, m_cleanupError);
			}
			// Never retry by name. After a failure the same path may belong to someone else.
			m_staging.clear();
		}
	}

	bool AtomicFileWriter::prepareCommit() noexcept
	{
		if (not finishFile())
		{
			discard();
			return false;
		}
		return (not m_staging.empty());
	}
}
