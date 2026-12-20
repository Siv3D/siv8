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

# include <sys/stat.h>
# include <limits.h>
# include <unistd.h>
# include <mach-o/dyld.h>
# include <filesystem>
# include <Foundation/Foundation.h>
# include <Siv3D/Array.hpp>
# include <Siv3D/ArrayAlgorithm.hpp>
# include <Siv3D/String.hpp>
# include <Siv3D/StringAlgorithm.hpp>
# include <Siv3D/FileSystem.hpp>
# include <Siv3D/Hash.hpp>
# include <Siv3D/Unicode.hpp>
# include <Siv3D/SpecialFolder.hpp>
# include "macOSFileSystem.hpp"

namespace s3d
{
	namespace detail
	{
		bool IsResourceFullPath(const FilePathView fullPath) noexcept
		{
			const auto& app = FileSystem::GetExecutablePath();
			return (fullPath.starts_with(app) && fullPath.substr(app.size()).starts_with(U"/Contents/Resources/"));
		}

		namespace init
		{
			const static FilePathCache g_filePathCache{};
		
			const Array<FilePath>& GetResourceFiles() noexcept
			{
				return g_filePathCache.resourceFilePaths;
			}
		}
	
		[[nodiscard]]
		static std::filesystem::path ToPath(const FilePathView path)
		{
			return std::filesystem::path(Unicode::ToUTF8(path));
		}

		[[nodiscard]]
		static bool GetStat(const FilePathView path, struct stat& s)
		{
			return (::stat(Unicode::ToUTF8(FilePath{ path }.replaced(U'\\', U'/')).c_str(), &s) == 0);
		}
	
		[[nodiscard]]
		static bool Exists(const FilePathView path)
		{
			struct stat s;
			return GetStat(path, s);
		}

		[[nodiscard]]
		static bool IsRegular(const FilePathView path)
		{
			struct stat s;
			if (!GetStat(path, s))
			{
				return false;
			}

			return S_ISREG(s.st_mode);
		}
	
		[[nodiscard]]
		static bool IsDirectory(const FilePathView path)
		{
			struct stat s;
			if (!GetStat(path, s))
			{
				return false;
			}
			
			return S_ISDIR(s.st_mode);
		}
		
		[[nodiscard]]
		static std::string MacOS_FullPath(const char* _path)
		{
			@autoreleasepool
			{
				NSString* path = [NSString stringWithUTF8String:_path];
				NSURL* file = [NSURL fileURLWithPath:path];
				NSURL* absolutePath = [file absoluteURL];
				NSString* str = [absolutePath path];
				return std::string([str UTF8String], [str lengthOfBytesUsingEncoding:NSUTF8StringEncoding]);
			}
		}
		
		[[nodiscard]]
		static bool MacOS_ChangeCurrentDirectory(const char* _path)
		{
			@autoreleasepool
			{
				NSString* path = [NSString stringWithUTF8String:_path];
				return ([[NSFileManager defaultManager] changeCurrentDirectoryPath:path] == YES);
			}
		}
	
		[[nodiscard]]
		static NSString* AppCacheIdentifier()
		{
			NSBundle* bundle = [NSBundle mainBundle];
			NSString* identifier = bundle.bundleIdentifier;
			if (identifier.length)
			{
				return identifier;
			}

			// The file path cache is initialized before main(), including in tools without an Info.plist.
			NSString* path = (bundle.executablePath ?: bundle.bundlePath);
			const std::string_view utf8Path{ path.UTF8String };
			const uint64 hash = BitwiseHash(utf8Path.data(), utf8Path.size());
			NSString* name = [path.lastPathComponent stringByReplacingOccurrencesOfString:@"\\" withString:@"_"];
			// Reserve room for the hyphen and the 16 hexadecimal digits.
			if ((name.length == 0) || ([name lengthOfBytesUsingEncoding:NSUTF8StringEncoding] > (NAME_MAX - 17)))
			{
				name = @"App";
			}
			return [NSString stringWithFormat:@"%@-%016llX", name, static_cast<unsigned long long>(hash)];
		}

		[[nodiscard]]
		static std::string MacOS_SpecialFolder(const SpecialFolder folder)
		{
			@autoreleasepool
			{
				const NSSearchPathDirectory folders[] = {
					NSDesktopDirectory,
					NSDocumentDirectory,
					NSCachesDirectory,
					NSPicturesDirectory,
					NSMusicDirectory,
					NSMoviesDirectory,
					NSLibraryDirectory, // (placeholder)
					NSLibraryDirectory, // (placeholder)
					NSLibraryDirectory, // (placeholder)
					NSLibraryDirectory, // (placeholder)
					NSApplicationDirectory,
					NSDownloadsDirectory,
				};
				
				NSArray* paths = NSSearchPathForDirectoriesInDomains(folders[FromEnum(folder)], NSUserDomainMask, YES);
				
				NSString* directory = [paths objectAtIndex:0];
				
				// NSCachesDirectory
				if (folder == SpecialFolder::LocalAppData)
				{
					directory = [directory stringByAppendingString:@"/Siv3DApp/"];
					directory = [directory stringByAppendingString:AppCacheIdentifier()];
				}
				else if (folder == SpecialFolder::SystemFonts)
				{
					directory = @"/System/Library/Fonts";
				}
				else if (folder == SpecialFolder::LocalFonts)
				{
					directory = @"/Library/Fonts";
				}
				else if (folder == SpecialFolder::UserFonts)
				{
					directory = [directory stringByAppendingString:@"/Fonts"];
				}
				else if (folder == SpecialFolder::UserProfile)
				{
					directory = NSHomeDirectory();
				}
				
				return [directory UTF8String];
			}
		}

		[[nodiscard]]
		static bool MacOS_TrashFile(const std::string_view path, const bool isDirectory)
		{
			@autoreleasepool
			{
				NSURL* url = (CFBridgingRelease(CFURLCreateFromFileSystemRepresentation(NULL, (const UInt8*)path.data(), path.size(), isDirectory)));
				
				const bool result = [[NSFileManager defaultManager] trashItemAtURL: url
																  resultingItemURL: nil
																			 error: nil];
				
				return result;
			}
		}
	
		FilePathCache::FilePathCache()
		{
			launchDirectory = []() -> FilePath
			{
				char path_str[4096];
				uint32_t bufferSize = sizeof(path_str);

				if (_NSGetExecutablePath(path_str, &bufferSize) != 0)
				{
					return{};
				}

				const String path = Unicode::FromUTF8(path_str);

				FilePath executablePath = ParentPath(path, 2);

				if (executablePath.ends_with(U'/'))
				{
					executablePath.pop_back();
				}
				
				FilePath initialPath = ParentPath(path, 3);
				
				::chdir(Unicode::ToUTF8(initialPath).c_str());

				return initialPath;
			}();
			
			executablePath = []() -> FilePath
			{
				char path_str[4096];
				uint32_t bufferSize = sizeof(path_str);

				if (_NSGetExecutablePath(path_str, &bufferSize) != 0)
				{
					return FilePath{};
				}

				const String path = Unicode::FromUTF8(path_str);

				FilePath executablePath = ParentPath(path, 2);

				// Resource checks compare against FullPath(), which resolves aliases
				// such as /tmp -> /private/tmp even when dyld kept the launch path.
				if (FilePath resolved = FileSystem::FullPath(executablePath))
				{
					executablePath = std::move(resolved);
				}
				if (executablePath.ends_with(U'/'))
				{
					executablePath.pop_back();
				}

				return executablePath;
			}();

			executableDirectory = ParentPath(executablePath, 1);
			
			specialFolderPaths = []()
			{
				std::array<FilePath, 12> specialFolderPaths;

				for (int32 i = 0; i < static_cast<int32>(specialFolderPaths.size()); ++i)
				{
					specialFolderPaths[i] = Unicode::FromUTF8(detail::MacOS_SpecialFolder(ToEnum<SpecialFolder>(i))) << U'/';
				}

				return specialFolderPaths;
			}();
			
			resourceFilePaths = [executablePath = executablePath]()
			{
				const FilePath resourcePath = (executablePath + U"/Contents/Resources/");

				Array<FilePath> paths = FileSystem::DirectoryContents(resourcePath, Recursive::Yes);

				paths.erase_all_if(FileSystem::IsDirectory);
				
				paths.erase_first(resourcePath + U"icon.icns");

				paths.sort();
				
				return paths;
			}();
		}
	
		FilePath FilePathCache::ParentPath(FilePath path, isize n)
		{
			if (path.count(U'/') <= n)
			{
				return{};
			}

			while (path)
			{
				if (path.back() == U'/')
				{
					if (n == 0)
					{
						break;
					}
					
					--n;
				}
				
				path.pop_back();
			}
			
			return path;
		}
	}

	namespace FileSystem
	{
		////////////////////////////////////////////////////////////////
		//
		//	IsResourcePath
		//
		////////////////////////////////////////////////////////////////

		bool IsResourcePath(const FilePathView path) noexcept
		{
			try
			{
				return detail::IsResourceFullPath(FullPath(path));
			}
			catch (const std::filesystem::filesystem_error&)
			{
				return false;
			}
		}
		
		////////////////////////////////////////////////////////////////
		//
		//	Exists
		//
		////////////////////////////////////////////////////////////////

		bool Exists(const FilePathView path)
		{
			if (path.isEmpty())
			{
				return false;
			}

			return detail::Exists(path);
		}

		////////////////////////////////////////////////////////////////
		//
		//	IsDirectory
		//
		////////////////////////////////////////////////////////////////

		bool IsDirectory(const FilePathView path)
		{
			if (path.isEmpty())
			{
				return false;
			}

			return detail::IsDirectory(path);
		}
	
		////////////////////////////////////////////////////////////////
		//
		//	IsFile
		//
		////////////////////////////////////////////////////////////////

		bool IsFile(const FilePathView path)
		{
			if (path.isEmpty())
			{
				return false;
			}

			return detail::IsRegular(path);
		}

		////////////////////////////////////////////////////////////////
		//
		//	IsResource
		//
		////////////////////////////////////////////////////////////////
	
		bool IsResource(const FilePathView path)
		{
			return (IsResourcePath(path) && detail::Exists(path));
		}

		////////////////////////////////////////////////////////////////
		//
		//	NativePath
		//
		////////////////////////////////////////////////////////////////

		NativeFilePath NativePath(const FilePathView path)
		{
			if (not path)
			{
				return{};
			}
			
			const FilePath fullpath = FullPath(path);
			if (fullpath.isEmpty())
			{
				return{};
			}
			
			return detail::MacOS_FullPath(Unicode::ToUTF8(fullpath).c_str());
		}

		////////////////////////////////////////////////////////////////
		//
		//	VolumePath
		//
		////////////////////////////////////////////////////////////////

		FilePath VolumePath(const FilePathView)
		{
			return U"/";
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetLaunchDirectory
		//
		////////////////////////////////////////////////////////////////
	
		const FilePath& GetLaunchDirectory() noexcept
		{
			return detail::init::g_filePathCache.launchDirectory;
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetExecutablePath
		//
		////////////////////////////////////////////////////////////////

		const FilePath& GetExecutablePath() noexcept
		{
			return detail::init::g_filePathCache.executablePath;
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetExecutableDirectory
		//
		////////////////////////////////////////////////////////////////

		const FilePath& GetExecutableDirectory() noexcept
		{
			return detail::init::g_filePathCache.executableDirectory;
		}

		////////////////////////////////////////////////////////////////
		//
		//	ChangeCurrentDirectory
		//
		////////////////////////////////////////////////////////////////
	
		bool ChangeCurrentDirectory(const FilePathView path)
		{
			if (not IsDirectory(path))
			{
				return false;
			}
			
			return detail::MacOS_ChangeCurrentDirectory(Unicode::ToUTF8(path).c_str());
		}

		////////////////////////////////////////////////////////////////
		//
		//	GetFolderPath
		//
		////////////////////////////////////////////////////////////////
	
		const FilePath& GetFolderPath(const SpecialFolder folder)
		{
			SIV3D_ASSERT(FromEnum(folder) < static_cast<int32>(std::size(detail::init::g_filePathCache.specialFolderPaths)));

			return detail::init::g_filePathCache.specialFolderPaths[FromEnum(folder)];
		}

		////////////////////////////////////////////////////////////////
		//
		//	Remove
		//
		////////////////////////////////////////////////////////////////
	
		bool Remove(const FilePathView path, const MoveToTrash moveToTrash)
		{
			if (not path)
			{
				return false;
			}
			
			if (IsResourcePath(path))
			{
				return false;
			}
			
			if (moveToTrash)
			{
				return detail::MacOS_TrashFile(Unicode::ToUTF8(path), IsDirectory(path));
			}
			else
			{
				try
				{
					std::filesystem::remove_all(detail::ToPath(path));
					return true;
				}
				catch (const std::filesystem::filesystem_error&)
				{
					return false;
				}
			}
		}
	}
}
