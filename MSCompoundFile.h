#pragma once

#include <string>
#include <map>
#include "coml2api.h"

#include "Hash.h"

void ReadAllStreamsInStorage(IStorage* pStorage, std::map<std::filesystem::path, Hash>& fileHashes, const std::filesystem::path& path = L"");
bool ReadAllStreamsInCompoundFile(const std::wstring& filePath, std::map<std::filesystem::path, Hash>& fileHashes);
