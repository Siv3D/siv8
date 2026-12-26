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

# include "WindowsFileSystem.hpp"
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/Resource.hpp>
# include <Siv3D/ScopeExit.hpp>
# include <Siv3D/SpecialFolder.hpp>
# include <Shlobj.h>

namespace s3d
{
	namespace detail
	{
		inline constexpr size_t DefaultMaxPathLength = 320;

		/// @brief ファイルパスが "." または ".." であるかを返します。
		/// @param data ファイル情報
		/// @return ファイルパスが "." または ".." である場合 true, それ以外の場合は false
		[[nodiscard]]
		static constexpr bool IsCurrentOrParentDirectory(const WIN32_FIND_DATAW& data)
		{
			return ((data.cFileName[0] == L'.') &&
				((data.cFileName[1] == L'\0') || ((data.cFileName[1] == L'.') && (data.cFileName[2] == L'\0'))));
		}

		[[nodiscard]]
		static constexpr bool IsNameSurrogate(const WIN32_FIND_DATAW& data)
		{
			// dwReserved0 is valid only for reparse points. Other reparse tags may
			// represent ordinary directories (for example, cloud placeholders).
			return ((data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT)
				&& IsReparseTagNameSurrogate(data.dwReserved0));
		}

		FilePathCache::FilePathCache()
			: launchDirectory{ FileSystem::CurrentDirectory() }
		{
			executablePath = []() -> FilePath
			{
				wchar_t result[1024];
				const DWORD length = ::GetModuleFileNameW(nullptr, result, _countof(result));

				if ((length == 0) || (_countof(result) <= length))
				{
					return{};
				}

				return Unicode::FromWstring(NormalizePath(std::wstring(result, length), PathType::File));
			}();

			executableDirectory = FileSystem::ParentPath(executablePath);

			specialFolderPaths = []()
			{
				static constexpr int32 ids[] = {
					CSIDL_DESKTOP,
					CSIDL_MYDOCUMENTS,
					CSIDL_LOCAL_APPDATA,
					CSIDL_MYPICTURES,
					CSIDL_MYMUSIC,
					CSIDL_MYVIDEO,
					CSIDL_FONTS,
					CSIDL_FONTS,
					CSIDL_FONTS,
					CSIDL_PROFILE,
					CSIDL_PROGRAM_FILES,
				};

				std::array<FilePath, SpecialFolderCount> paths;

				for (size_t i = 0; i < std::size(ids); ++i)
				{
					wchar_t path[MAX_PATH];

					if (FAILED(::SHGetFolderPathW(nullptr, ids[i], nullptr, 0, path)))
					{
						continue;
					}

					paths[i] = Unicode::FromWstring(NormalizePath(path, PathType::Directory));
				}

				PWSTR downloads = nullptr;
				const HRESULT result = ::SHGetKnownFolderPath(FOLDERID_Downloads, 0, nullptr, &downloads);
				const ScopeExit freeDownloads{ [downloads] { ::CoTaskMemFree(downloads); } };
				if (SUCCEEDED(result))
				{
					paths[FromEnum(SpecialFolder::Downloads)] = Unicode::FromWstring(NormalizePath(downloads, PathType::Directory));
				}

				return paths;
			}();
		}

		[[nodiscard]]
		std::filesystem::file_status GetStatus(const std::wstring_view path)
		{
			std::error_code error;
			return std::filesystem::status(std::filesystem::path{ path }, error);
		}

		[[nodiscard]]
		std::filesystem::file_status GetStatus(const FilePathView path)
		{
			return GetStatus(Unicode::ToWstring(path));
		}

		bool ResourceExists(const FilePathView path)
		{
			return (::FindResourceW(::GetModuleHandleW(nullptr), Platform::Windows::ToResourceName(path).c_str(), L"FILE") != nullptr);
		}

		uint64 ResourceSize(const FilePathView path)
		{
			HMODULE hModule = ::GetModuleHandleW(nullptr);

			if (HRSRC hrs = ::FindResourceW(hModule, Platform::Windows::ToResourceName(path).c_str(), L"FILE"))
			{
				return ::SizeofResource(hModule, hrs);
			}
			else
			{
				return 0;
			}
		}

		std::wstring GetNativeFullPath(const FilePathView path)
		{
			const std::wstring pathW = Unicode::ToWstring(path);
			wchar_t result[DefaultMaxPathLength];
			wchar_t* pFilePart = nullptr;
			const DWORD length = ::GetFullPathNameW(pathW.c_str(), _countof(result), result, &pFilePart);

			if (length == 0)
			{
				return{};
			}

			// Success excludes the terminating NUL, so the length must be below capacity.
			if (std::size(result) <= length)
			{
				std::wstring result2((length - 1), L'\0');
				const DWORD length2 = ::GetFullPathNameW(pathW.c_str(), length, result2.data(), &pFilePart);

				if ((length2 == 0)
					|| (length <= length2))
				{
					return{};
				}

				if (length2 < result2.size())
				{
					result2.resize(length2);
				}

				return result2;
			}

			return std::wstring{ result, length };
		}

		std::wstring NormalizePath(std::wstring path, PathType pathType)
		{
			std::replace(path.begin(), path.end(), L'\\', L'/');

			if (not path.ends_with(L'/'))
			{
				if (pathType == PathType::Unknown)
				{
					const auto type = GetStatus(path).type();
					if (type == std::filesystem::file_type::none)
					{
						return{};
					}
					if (type == std::filesystem::file_type::directory)
					{
						pathType = PathType::Directory;
					}
				}

				if (pathType == PathType::Directory)
				{
					path.push_back(L'/');
				}
			}

			return path;
		}

		bool DirectorySizeRecursive(const std::wstring& directoryPath, uint64& result)
		{
			SIV3D_ASSERT(directoryPath.ends_with(L'/'));

			WIN32_FIND_DATAW data;
			HANDLE sh;
			{
				const std::wstring pattern = (directoryPath + L'*');
				sh = ::FindFirstFileW(pattern.c_str(), &data);
				if (sh == INVALID_HANDLE_VALUE)
				{
					return (::GetLastError() == ERROR_FILE_NOT_FOUND);
				}
			}

			const ScopeExit closeSearch{ [sh] { ::FindClose(sh); } };

			do
			{
				// "." と ".." はスキップする
				if (IsCurrentOrParentDirectory(data))
				{
					continue;
				}

				if (IsDirectory(data.dwFileAttributes)) // ディレクトリ
				{
					if (not IsNameSurrogate(data))
					{
						if (not DirectorySizeRecursive((directoryPath + data.cFileName) + L'/', result))
						{
							return false;
						}
					}
				}
				else // ファイル
				{
					result += detail::GetFileSize(data.nFileSizeHigh, data.nFileSizeLow);
				}

			} while (::FindNextFileW(sh, &data));

			return (::GetLastError() == ERROR_NO_MORE_FILES);
		}

		Optional<WIN32_FILE_ATTRIBUTE_DATA> GetFileAttributeData(const std::wstring& path)
		{
			WIN32_FILE_ATTRIBUTE_DATA fad{};

			if (::GetFileAttributesExW(path.c_str(), ::GetFileExInfoStandard, &fad) == 0)
			{
				return none;
			}

			return fad;
		}

		Optional<DateTime> FileTimeToTime(const FILETIME in)
		{
			SYSTEMTIME utc;
			SYSTEMTIME systemTime;
			if ((not ::FileTimeToSystemTime(&in, &utc))
				|| (not ::SystemTimeToTzSpecificLocalTimeEx(nullptr, &utc, &systemTime)))
			{
				return none;
			}

			return DateTime{ systemTime.wYear, systemTime.wMonth, systemTime.wDay,
				systemTime.wHour, systemTime.wMinute, systemTime.wSecond, systemTime.wMilliseconds };
		}

		bool DirectoryContentsDetail(const std::wstring& directoryPath, Array<FilePath>& paths, const Recursive recursive)
		{
			SIV3D_ASSERT(directoryPath.ends_with(L'/'));

			WIN32_FIND_DATAW data;
			HANDLE hFind;
			{
				const std::wstring pattern = (directoryPath + L'*');
				hFind = ::FindFirstFileW(pattern.c_str(), &data);
				if (hFind == INVALID_HANDLE_VALUE)
				{
					return (::GetLastError() == ERROR_FILE_NOT_FOUND);
				}
			}

			const ScopeExit closeSearch{ [hFind] { ::FindClose(hFind); } };

			do
			{
				// "." と ".." はスキップする
				if (IsCurrentOrParentDirectory(data))
				{
					continue;
				}

				const bool isDirectory = IsDirectory(data.dwFileAttributes);

				std::wstring path = (directoryPath + data.cFileName);

				if (isDirectory)
				{
					// ディレクトリの場合は末尾に / を追加する
					path.push_back(L'/');
				}

				paths << Unicode::FromWstring(path);

				// 再帰的に検索する
				if (recursive && isDirectory && (not IsNameSurrogate(data)))
				{
					if (not DirectoryContentsDetail(path, paths, Recursive::Yes))
					{
						return false;
					}
				}

			} while (::FindNextFileW(hFind, &data));

			return (::GetLastError() == ERROR_NO_MORE_FILES);
		}
	}
}
