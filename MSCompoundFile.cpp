#include <windows.h>
#include <combaseapi.h>
#include <objbase.h>
#include <comdef.h>
#include <vector>
#include <string>
#include <iostream>
#include <filesystem>

#include "MSCompoundFile.h"

// #define CHECK_STREAM_DATA

// Helper to convert wide string to LPCOLESTR
inline LPCOLESTR ToOleStr(const std::wstring& s) { return s.c_str(); }

static int streamCount;
static int storageCount;
static size_t totalSize;

void ReadAllStreamsInStorage(IStorage* pStorage, std::map<std::filesystem::path, Hash>& fileHashes, const std::filesystem::path& path)
{
    IEnumSTATSTG* pEnum = nullptr;
    if (FAILED(pStorage->EnumElements(0, nullptr, 0, &pEnum)) || !pEnum)
        return;

    STATSTG statstg;
    ULONG fetched = 0;
    while (pEnum->Next(1, &statstg, &fetched) == S_OK && fetched == 1)
    {
        std::wstring itemName(statstg.pwcsName ? statstg.pwcsName : L"");
        std::filesystem::path fullPath = path / itemName;

        if (statstg.type == STGTY_STREAM)
        {
            IStream* pStream = nullptr;
            if (SUCCEEDED(pStorage->OpenStream(statstg.pwcsName, nullptr, STGM_READ | STGM_SHARE_EXCLUSIVE, 0, &pStream)) && pStream)
            {
                ULARGE_INTEGER size = statstg.cbSize;
                std::vector<BYTE> data((size_t)size.QuadPart);
                ULONG bytesRead = 0;
                if (size.QuadPart > 0)
                {
                    pStream->Read(data.data(), (ULONG)size.QuadPart, &bytesRead);
                }
                totalSize += size.QuadPart;
                ++streamCount;
//                std::wcout << itemName << L":" << data.size() << L"\n";
//                std::wcout << ".";

#ifdef CHECK_STREAM_DATA
				const auto hash = CalculateHash(std::as_bytes(std::span(data)));
				fileHashes[fullPath] = hash;
#endif
                pStream->Release();
            }
        }
        else if (statstg.type == STGTY_STORAGE)
        {
            IStorage* pSubStorage = nullptr;
            if (SUCCEEDED(pStorage->OpenStorage(statstg.pwcsName, nullptr, STGM_READ | STGM_SHARE_EXCLUSIVE, nullptr, 0, &pSubStorage)) && pSubStorage)
            {
                ReadAllStreamsInStorage(pSubStorage, fileHashes, fullPath);
                pSubStorage->Release();
                ++storageCount;
            }
        }
        CoTaskMemFree(statstg.pwcsName);
    }
    pEnum->Release();
}

bool ReadAllStreamsInCompoundFile(const std::wstring& filePath, std::map<std::filesystem::path, Hash>& fileHashes)
{
    streamCount = 0;
    storageCount = 0;
    totalSize = 0;

    IStorage* pStorage = nullptr;
    HRESULT hr = StgOpenStorageEx(
        filePath.c_str(),
        STGM_READ | STGM_SHARE_EXCLUSIVE,
        STGFMT_DOCFILE,
        0,
        nullptr,
        nullptr,
        IID_IStorage,
        (void**)&pStorage
    );
    if (FAILED(hr) || !pStorage)
    {
        std::wcerr << L"Failed to open compound file: " << filePath << std::endl;
        return false;
    }
    ReadAllStreamsInStorage(pStorage, fileHashes, "/");
    pStorage->Release();

    std::wcout << L"\nTotal Storage Count: " << storageCount << std::endl;
    std::wcout << L"Total Stream Count: " << streamCount << std::endl;
    std::wcout << L"Total Size of Streams: " << totalSize << L" bytes" << std::endl;

    return true;
}
