#include <filesystem>
#include <fstream>
#include <vector>
#include <stdexcept>
#include <codecvt>
#include <locale>

#include "../rust-cfb/src/internal/io.h"

std::vector<std::byte> ReadFileToBytes(const std::filesystem::path& path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file.is_open()) {
        throw std::ios_base::failure("Failed to open file: " + path.string());
    }

    std::streamsize size = file.tellg();
    if (size < 0) {
        throw std::ios_base::failure("Failed to get file size: " + path.string());
    }

    file.seekg(0, std::ios::beg);

    std::vector<std::byte> data(static_cast<size_t>(size));
    if (!file.read(reinterpret_cast<char*>(data.data()), size)) {
        throw std::ios_base::failure("Failed to read file: " + path.string());
    }

    return data;
}

std::string utf16_to_utf8_win(const std::wstring& wstr) {
    if (wstr.empty()) return std::string();
    
    std::wstring_convert<std::codecvt_utf8<wchar_t>> converter;
    return converter.to_bytes(wstr);
}