// Forced into the Windows BinaryFileWriter backend only, in the standalone test executable.
# pragma once
# include <Siv3D/Windows/Windows.hpp>

BOOL WINAPI WriterCheckWriteFile(HANDLE file, LPCVOID src, DWORD size, LPDWORD written, LPOVERLAPPED overlapped);
BOOL WINAPI WriterCheckCloseHandle(HANDLE file);

# define WriteFile WriterCheckWriteFile
# define CloseHandle WriterCheckCloseHandle
