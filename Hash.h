#pragma once

#include <array>
#include <span>

constexpr size_t hashSize = 32;
using Hash = std::array<std::byte, hashSize>;

Hash CalculateHash(std::span<const std::byte> data);
