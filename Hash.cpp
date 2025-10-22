#include "Hash.h"

#include <windows.h>
#include <bcrypt.h>
#include <vector>
#include <stdexcept>

#pragma comment(lib, "bcrypt.lib")

Hash CalculateHash(std::span<const std::byte> data)
{
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_HASH_HANDLE hHash = nullptr;
    NTSTATUS status;
    DWORD hashObjectSize = 0, dataLen = 0;
    std::vector<BYTE> hashObject;
    std::vector<BYTE> hashValue(hashSize); // SHA256 hash size is 32 bytes

    // Open algorithm provider
    status = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_SHA256_ALGORITHM, nullptr, 0);
    if (!BCRYPT_SUCCESS(status)) throw std::runtime_error("BCryptOpenAlgorithmProvider failed");

    // Get the size of the hash object
    status = BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, (PUCHAR)&hashObjectSize, sizeof(DWORD), &dataLen, 0);
    if (!BCRYPT_SUCCESS(status)) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        throw std::runtime_error("BCryptGetProperty failed");
    }
    hashObject.resize(hashObjectSize);

    // Create hash handle
    status = BCryptCreateHash(hAlg, &hHash, hashObject.data(), hashObjectSize, nullptr, 0, 0);
    if (!BCRYPT_SUCCESS(status)) {
        BCryptCloseAlgorithmProvider(hAlg, 0);
        throw std::runtime_error("BCryptCreateHash failed");
    }

    // Hash the data
    status = BCryptHashData(hHash, (PUCHAR)data.data(), static_cast<ULONG>(data.size()), 0);
    if (!BCRYPT_SUCCESS(status)) {
        BCryptDestroyHash(hHash);
        BCryptCloseAlgorithmProvider(hAlg, 0);
        throw std::runtime_error("BCryptHashData failed");
    }

    // Get the hash value
    status = BCryptFinishHash(hHash, hashValue.data(), static_cast<ULONG>(hashValue.size()), 0);
    BCryptDestroyHash(hHash);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    if (!BCRYPT_SUCCESS(status)) throw std::runtime_error("BCryptFinishHash failed");

	const auto hashValueSpan = std::as_bytes(std::span(hashValue));
    Hash hash;
    std::copy(hashValueSpan.begin(), hashValueSpan.end(), hash.begin());
    return hash;
}
