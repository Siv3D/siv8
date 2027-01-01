// Forced into the writer implementations only, in the standalone Windows test executable.
# pragma once
# include <Siv3D/Windows/Windows.hpp>

BOOL WINAPI WriterCheckWriteFile(HANDLE file, LPCVOID src, DWORD size, LPDWORD written, LPOVERLAPPED overlapped);
BOOL WINAPI WriterCheckCloseHandle(HANDLE file);
BOOL WINAPI WriterCheckMoveFileExW(LPCWSTR src, LPCWSTR dst, DWORD flags);

# define WriteFile WriterCheckWriteFile
# define CloseHandle WriterCheckCloseHandle
# define MoveFileExW WriterCheckMoveFileExW
