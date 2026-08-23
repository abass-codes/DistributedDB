#include "distributeddb/partitioning/hash.hpp"

#include <cstdint>

namespace distributeddb::partitioning {

namespace {

constexpr HashValue kOffsetBasis = 14695981039346656037ULL;
constexpr HashValue kPrime = 1099511628211ULL;

HashValue avalanche(HashValue hash) noexcept {
    hash ^= hash >> 33U;
    hash *= 0xff51afd7ed558ccdULL;
    hash ^= hash >> 33U;
    hash *= 0xc4ceb9fe1a85ec53ULL;
    hash ^= hash >> 33U;
    return hash;
}

}  // namespace

HashValue stable_hash(std::string_view value) noexcept {
    HashValue hash = kOffsetBasis;

    for (const char character : value) {
        const auto byte = static_cast<std::uint8_t>(
            static_cast<unsigned char>(character));

        hash ^= static_cast<HashValue>(byte);
        hash *= kPrime;
    }

    return avalanche(hash);
}

}  // namespace distributeddb::partitioning
