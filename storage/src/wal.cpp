#include "distributeddb/storage/wal.hpp"

#include "distributeddb/storage/crc32.hpp"
#include "distributeddb/storage/error.hpp"

#include <array>
#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <limits>
#include <span>
#include <string>
#include <system_error>
#include <unistd.h>
#include <vector>

namespace distributeddb::storage {
namespace {

constexpr std::array<std::uint8_t, 4> kMagic{'D', 'D', 'B', 'W'};
constexpr std::uint8_t kVersion = 1;
constexpr std::size_t kHeaderSize = 22;
constexpr std::size_t kChecksumSize = 4;
constexpr std::uint32_t kMaxKeySize = 16U * 1024U * 1024U;
constexpr std::uint32_t kMaxValueSize = 64U * 1024U * 1024U;

void append_u32(std::vector<std::uint8_t>& output, std::uint32_t value) {
    output.push_back(static_cast<std::uint8_t>((value >> 24U) & 0xFFU));
    output.push_back(static_cast<std::uint8_t>((value >> 16U) & 0xFFU));
    output.push_back(static_cast<std::uint8_t>((value >> 8U) & 0xFFU));
    output.push_back(static_cast<std::uint8_t>(value & 0xFFU));
}

void append_u64(std::vector<std::uint8_t>& output, std::uint64_t value) {
    for (int shift = 56; shift >= 0; shift -= 8) {
        output.push_back(
            static_cast<std::uint8_t>((value >> static_cast<unsigned>(shift)) & 0xFFU));
    }
}

std::uint32_t read_u32(std::span<const std::uint8_t> bytes, std::size_t offset) {
    return
        (static_cast<std::uint32_t>(bytes[offset]) << 24U) |
        (static_cast<std::uint32_t>(bytes[offset + 1]) << 16U) |
        (static_cast<std::uint32_t>(bytes[offset + 2]) << 8U) |
        static_cast<std::uint32_t>(bytes[offset + 3]);
}

std::uint64_t read_u64(std::span<const std::uint8_t> bytes, std::size_t offset) {
    std::uint64_t value = 0;

    for (std::size_t i = 0; i < 8; ++i) {
        value = (value << 8U) | bytes[offset + i];
    }

    return value;
}

std::vector<std::uint8_t> encode_record(const Record& record) {
    if (record.key.empty()) {
        throw WalError("WAL record key cannot be empty");
    }

    if (record.key.size() > kMaxKeySize) {
        throw WalError("WAL record key exceeds maximum size");
    }

    if (record.value.size() > kMaxValueSize) {
        throw WalError("WAL record value exceeds maximum size");
    }

    if (record.operation == Operation::Delete && !record.value.empty()) {
        throw WalError("DELETE WAL record must not contain a value");
    }

    std::vector<std::uint8_t> bytes;
    bytes.reserve(
        kHeaderSize +
        record.key.size() +
        record.value.size() +
        kChecksumSize);

    bytes.insert(bytes.end(), kMagic.begin(), kMagic.end());
    bytes.push_back(kVersion);
    bytes.push_back(static_cast<std::uint8_t>(record.operation));

    append_u64(bytes, record.sequence);
    append_u32(bytes, static_cast<std::uint32_t>(record.key.size()));
    append_u32(bytes, static_cast<std::uint32_t>(record.value.size()));

    bytes.insert(bytes.end(), record.key.begin(), record.key.end());
    bytes.insert(bytes.end(), record.value.begin(), record.value.end());

    const std::uint32_t checksum = crc32(bytes.data(), bytes.size());
    append_u32(bytes, checksum);

    return bytes;
}

}  // namespace

WriteAheadLog::WriteAheadLog(std::filesystem::path path)
    : path_(std::move(path)) {}

WriteAheadLog::~WriteAheadLog() {
    close();
}

void WriteAheadLog::open() {
    if (stream_.is_open()) {
        return;
    }

    if (path_.has_parent_path()) {
        std::filesystem::create_directories(path_.parent_path());
    }

    stream_.open(path_, std::ios::binary | std::ios::app);

    if (!stream_) {
        throw WalError("failed to open WAL: " + path_.string());
    }
}

void WriteAheadLog::close() {
    if (!stream_.is_open()) {
        return;
    }

    stream_.flush();
    stream_.close();
}

void WriteAheadLog::append(const Record& record) {
    if (!stream_.is_open()) {
        throw WalError("cannot append to closed WAL");
    }

    const auto bytes = encode_record(record);

    stream_.write(
        reinterpret_cast<const char*>(bytes.data()),
        static_cast<std::streamsize>(bytes.size()));

    if (!stream_) {
        throw WalError("failed to append WAL record");
    }
}

void WriteAheadLog::sync() {
    if (!stream_.is_open()) {
        throw WalError("cannot sync closed WAL");
    }

    stream_.flush();

    if (!stream_) {
        throw WalError("failed to flush WAL");
    }

    const int fd = ::open(path_.c_str(), O_RDONLY);

    if (fd == -1) {
        throw WalError(
            "failed to open WAL for fsync: " +
            std::string(std::strerror(errno)));
    }

    if (::fsync(fd) == -1) {
        const int saved_errno = errno;
        ::close(fd);

        throw WalError(
            "failed to fsync WAL: " +
            std::string(std::strerror(saved_errno)));
    }

    if (::close(fd) == -1) {
        throw WalError(
            "failed to close WAL descriptor: " +
            std::string(std::strerror(errno)));
    }
}

const std::filesystem::path& WriteAheadLog::path() const noexcept {
    return path_;
}

std::vector<Record> WriteAheadLog::replay() const {
    if (!std::filesystem::exists(path_)) {
        return {};
    }

    std::ifstream input(path_, std::ios::binary);

    if (!input) {
        throw WalError("failed to open WAL for replay: " + path_.string());
    }

    const std::vector<std::uint8_t> bytes{
        std::istreambuf_iterator<char>(input),
        std::istreambuf_iterator<char>()};

    std::vector<Record> records;
    std::size_t offset = 0;

    while (offset < bytes.size()) {
        const std::size_t remaining = bytes.size() - offset;

        if (remaining < kHeaderSize) {
            break;
        }

        const std::span<const std::uint8_t> view{
            bytes.data() + offset,
            remaining};

        if (!std::equal(kMagic.begin(), kMagic.end(), view.begin())) {
            throw WalCorruptionError("invalid WAL magic at offset " + std::to_string(offset));
        }

        if (view[4] != kVersion) {
            throw WalCorruptionError(
                "unsupported WAL version at offset " + std::to_string(offset));
        }

        const auto raw_operation = view[5];

        if (raw_operation != static_cast<std::uint8_t>(Operation::Put) &&
            raw_operation != static_cast<std::uint8_t>(Operation::Delete)) {
            throw WalCorruptionError(
                "invalid WAL operation at offset " + std::to_string(offset));
        }

        const SequenceNumber sequence = read_u64(view, 6);
        const std::uint32_t key_size = read_u32(view, 14);
        const std::uint32_t value_size = read_u32(view, 18);

        if (key_size == 0 || key_size > kMaxKeySize || value_size > kMaxValueSize) {
            throw WalCorruptionError(
                "invalid WAL record length at offset " + std::to_string(offset));
        }

        const std::size_t record_size =
            kHeaderSize +
            static_cast<std::size_t>(key_size) +
            static_cast<std::size_t>(value_size) +
            kChecksumSize;

        if (remaining < record_size) {
            break;
        }

        const std::size_t checksum_offset = record_size - kChecksumSize;
        const std::uint32_t stored_checksum = read_u32(view, checksum_offset);
        const std::uint32_t calculated_checksum =
            crc32(view.data(), checksum_offset);

        if (stored_checksum != calculated_checksum) {
            throw WalCorruptionError(
                "WAL checksum mismatch at offset " + std::to_string(offset));
        }

        const auto operation = static_cast<Operation>(raw_operation);

        if (operation == Operation::Delete && value_size != 0) {
            throw WalCorruptionError(
                "DELETE WAL record contains a value at offset " +
                std::to_string(offset));
        }

        const std::size_t key_offset = kHeaderSize;
        const std::size_t value_offset = key_offset + key_size;

        Record record{
            .sequence = sequence,
            .operation = operation,
            .key = std::string(
                reinterpret_cast<const char*>(view.data() + key_offset),
                key_size),
            .value = std::string(
                reinterpret_cast<const char*>(view.data() + value_offset),
                value_size),
        };

        records.push_back(std::move(record));
        offset += record_size;
    }

    return records;
}

}  // namespace distributeddb::storage
