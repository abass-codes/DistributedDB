#include "distributeddb/storage/crc32.hpp"

#include <cassert>
#include <cstdint>
#include <iostream>
#include <string>

int main() {
    const std::string input = "123456789";

    const auto checksum = distributeddb::storage::crc32(
        reinterpret_cast<const std::uint8_t*>(input.data()),
        input.size());

    assert(checksum == 0xCBF43926U);

    std::cout << "crc32_test: PASS\n";
    return 0;
}
