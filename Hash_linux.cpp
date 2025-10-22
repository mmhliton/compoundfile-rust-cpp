// Hash_linux.cpp
// If OpenSSL headers are available we use them. Otherwise we fall back to a very cheap placeholder
// so the traversal tool can build even without libssl-dev. The placeholder is NOT cryptographically
// secure and only intended for environments where installing headers is not possible.

#include "Hash.h"
#include <stdexcept>
#include <cstdint>

#if defined(__has_include)
#  if __has_include(<openssl/sha.h>)
#    include <openssl/sha.h>
#    define HAS_OPENSSL_SHA 1
#  endif
#endif

Hash CalculateHash(std::span<const std::byte> data)
{
    Hash result{};

#if defined(HAS_OPENSSL_SHA)
    // Use OpenSSL to calculate SHA256 hash
    SHA256_CTX ctx;
    if (SHA256_Init(&ctx) != 1) {
        throw std::runtime_error("SHA256_Init failed");
    }

    if (SHA256_Update(&ctx, data.data(), data.size()) != 1) {
        throw std::runtime_error("SHA256_Update failed");
    }

    if (SHA256_Final(reinterpret_cast<unsigned char*>(result.data()), &ctx) != 1) {
        throw std::runtime_error("SHA256_Final failed");
    }
#else
    // Fallback: simple rolling xor/hash (NOT secure)
    uint8_t acc = 0xAA;
    size_t i = 0;
    for (auto b : data) {
        acc ^= static_cast<uint8_t>(b);
        acc = static_cast<uint8_t>((acc << 1) | (acc >> 7));
        // Spread across result buffer deterministically
    // Combine accumulator with index, convert to std::byte then xor
    std::byte combined = static_cast<std::byte>(acc + static_cast<uint8_t>(i));
    result[i % result.size()] ^= combined;
        ++i;
    }
#endif

    return result;
}