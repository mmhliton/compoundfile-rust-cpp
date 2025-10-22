#include <windows.h>
#include <string>

#undef min
#undef max

#include "../rust-cfb/src/internal/io.h"

std::vector<std::byte> ReadFileToBytes(const std::filesystem::path& path)
{
	std::vector<std::byte> data;

    HANDLE hFile = ::CreateFileW(
        path.c_str(),
        GENERIC_READ,
        FILE_SHARE_READ,
        nullptr,
        OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL,
        nullptr
    );
    if (hFile == INVALID_HANDLE_VALUE) {
        throw std::ios_base::failure("Failed to open file: " + path.string());
    }

    LARGE_INTEGER fileSize;
    if (!::GetFileSizeEx(hFile, &fileSize)) {
        ::CloseHandle(hFile);
        throw std::ios_base::failure("Failed to get file size: " + path.string());
    }

    if (fileSize.QuadPart > 0) {
        data.resize(static_cast<size_t>(fileSize.QuadPart));
        DWORD bytesRead = 0;
        if (!::ReadFile(
            hFile,
            data.data(),
            static_cast<DWORD>(data.size()),
            &bytesRead,
            nullptr
        )) {
            ::CloseHandle(hFile);
            throw std::ios_base::failure("Failed to read file: " + path.string());
        }
        if (bytesRead != data.size()) {
            ::CloseHandle(hFile);
            throw std::ios_base::failure("Incomplete read: " + path.string());
        }
    }

    ::CloseHandle(hFile);

    return data;
}

std::string utf16_to_utf8_win(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    int size_needed = WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), NULL, 0, NULL, NULL);
    std::string strTo(size_needed, 0);
    WideCharToMultiByte(CP_UTF8, 0, &wstr[0], (int)wstr.size(), &strTo[0], size_needed, NULL, NULL);
    return strTo;
}
