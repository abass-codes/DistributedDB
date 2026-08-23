#include "distributeddb/storage/sstable.hpp"

#include "distributeddb/storage/crc32.hpp"
#include "distributeddb/storage/error.hpp"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstring>
#include <fstream>
#include <limits>
#include <span>
#include <stdexcept>
#include <system_error>
#include <utility>

#include <fcntl.h>
#include <unistd.h>

namespace distributeddb::storage {
namespace {

constexpr std::array<std::uint8_t, 4> kHeaderMagic{'D', 'D', 'B', 'S'};
constexpr std::array<std::uint8_t, 4> kFooterMagic{'S', 'S', 'T', 'F'};
constexpr std::uint8_t kVersion = 1;
constexpr std::size_t kHeaderSize = 32;
constexpr std::size_t kFooterSize = 36;
constexpr std::size_t kMaxFieldSize = 64U * 1024U * 1024U;

void append_u32(
    std::vector<std::uint8_t>& output,
    const std::uint32_t value) {

    for (int shift = 24; shift >= 0; shift -= 8) {
        output.push_back(
            static_cast<std::uint8_t>((value >> shift) & 0xFFU));
    }
}

void append_u64(
    std::vector<std::uint8_t>& output,
    const std::uint64_t value) {

    for (int shift = 56; shift >= 0; shift -= 8) {
        output.push_back(
            static_cast<std::uint8_t>((value >> shift) & 0xFFU));
    }
}

std::uint32_t read_u32(
    const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {

    if (offset + 4 > bytes.size()) {
        throw StorageError("SSTable truncated while reading uint32");
    }

    std::uint32_t value = 0;

    for (std::size_t index = 0; index < 4; ++index) {
        value =
            (value << 8U) |
            static_cast<std::uint32_t>(bytes[offset + index]);
    }

    return value;
}

std::uint64_t read_u64(
    const std::span<const std::uint8_t> bytes,
    const std::size_t offset) {

    if (offset + 8 > bytes.size()) {
        throw StorageError("SSTable truncated while reading uint64");
    }

    std::uint64_t value = 0;

    for (std::size_t index = 0; index < 8; ++index) {
        value =
            (value << 8U) |
            static_cast<std::uint64_t>(bytes[offset + index]);
    }

    return value;
}

std::string table_filename(const std::uint64_t generation) {
    auto number = std::to_string(generation);

    if (number.size() < 20) {
        number.insert(0, 20 - number.size(), '0');
    }

    return "sst-" + number + ".sst";
}

std::vector<std::uint8_t> read_file(
    const std::filesystem::path& path) {

    std::ifstream stream(path, std::ios::binary);

    if (!stream) {
        throw StorageError(
            "Unable to open SSTable: " + path.string());
    }

    stream.seekg(0, std::ios::end);
    const auto end = stream.tellg();

    if (end < 0) {
        throw StorageError(
            "Unable to determine SSTable size: " + path.string());
    }

    stream.seekg(0, std::ios::beg);

    std::vector<std::uint8_t> bytes(
        static_cast<std::size_t>(end));

    if (!bytes.empty()) {
        stream.read(
            reinterpret_cast<char*>(bytes.data()),
            static_cast<std::streamsize>(bytes.size()));
    }

    if (!stream) {
        throw StorageError(
            "Unable to read SSTable: " + path.string());
    }

    return bytes;
}

void write_all(
    const int descriptor,
    const std::vector<std::uint8_t>& bytes) {

    std::size_t written = 0;

    while (written < bytes.size()) {
        const auto result = ::write(
            descriptor,
            bytes.data() + written,
            bytes.size() - written);

        if (result < 0) {
            if (errno == EINTR) {
                continue;
            }

            throw StorageError(
                "SSTable write failed: " +
                std::string(std::strerror(errno)));
        }

        written += static_cast<std::size_t>(result);
    }
}

std::uint64_t parse_generation(
    const std::filesystem::path& path) {

    const auto filename = path.filename().string();

    if (filename.size() != 28 ||
        filename.rfind("sst-", 0) != 0 ||
        filename.substr(filename.size() - 4) != ".sst") {
        throw StorageError(
            "Invalid SSTable filename: " + filename);
    }

    const auto number =
        filename.substr(4, filename.size() - 8);

    try {
        return std::stoull(number);
    } catch (const std::exception&) {
        throw StorageError(
            "Invalid SSTable generation: " + filename);
    }
}

std::size_t checked_size(const std::uint64_t value) {
    if (value >
        static_cast<std::uint64_t>(
            std::numeric_limits<std::size_t>::max())) {
        throw StorageError("SSTable size exceeds platform limits");
    }

    return static_cast<std::size_t>(value);
}

}  // namespace

SSTable SSTable::create(
    const std::filesystem::path& directory,
    const std::uint64_t generation,
    const std::vector<MemTableEntry>& entries,
    const std::size_t sparse_index_interval) {

    if (entries.empty()) {
        throw StorageError("Cannot create an empty SSTable");
    }

    if (sparse_index_interval == 0) {
        throw StorageError(
            "SSTable sparse index interval must be greater than zero");
    }

    for (std::size_t index = 1; index < entries.size(); ++index) {
        if (entries[index - 1].key >= entries[index].key) {
            throw StorageError(
                "SSTable input must contain unique sorted keys");
        }
    }

    std::filesystem::create_directories(directory);

    std::vector<std::uint8_t> bytes;
    bytes.reserve(kHeaderSize + entries.size() * 64);

    bytes.insert(
        bytes.end(),
        kHeaderMagic.begin(),
        kHeaderMagic.end());

    bytes.push_back(kVersion);
    bytes.insert(bytes.end(), 3, 0);

    append_u64(bytes, generation);
    append_u64(bytes, entries.size());

    const std::uint64_t min_sequence =
        std::min_element(
            entries.begin(),
            entries.end(),
            [](const auto& left, const auto& right) {
                return left.sequence < right.sequence;
            })->sequence;

    const std::uint64_t max_sequence =
        std::max_element(
            entries.begin(),
            entries.end(),
            [](const auto& left, const auto& right) {
                return left.sequence < right.sequence;
            })->sequence;

    append_u64(bytes, max_sequence);

    std::vector<IndexEntry> index_entries;

    for (std::size_t index = 0; index < entries.size(); ++index) {
        const auto& entry = entries[index];

        if (entry.key.size() >
                std::numeric_limits<std::uint32_t>::max() ||
            entry.value.size() >
                std::numeric_limits<std::uint32_t>::max()) {
            throw StorageError(
                "SSTable key or value exceeds format limits");
        }

        const auto record_offset =
            static_cast<std::uint64_t>(bytes.size());

        if (index % sparse_index_interval == 0) {
            index_entries.push_back(
                IndexEntry{entry.key, record_offset});
        }

        std::vector<std::uint8_t> record;

        append_u32(
            record,
            static_cast<std::uint32_t>(entry.key.size()));

        append_u32(
            record,
            static_cast<std::uint32_t>(entry.value.size()));

        append_u64(record, entry.sequence);

        record.push_back(entry.tombstone ? 1U : 0U);
        record.insert(record.end(), 3, 0);

        record.insert(
            record.end(),
            entry.key.begin(),
            entry.key.end());

        record.insert(
            record.end(),
            entry.value.begin(),
            entry.value.end());

        append_u32(
            record,
            crc32(record.data(), record.size()));

        bytes.insert(bytes.end(), record.begin(), record.end());
    }

    const auto index_offset =
        static_cast<std::uint64_t>(bytes.size());

    for (const auto& index_entry : index_entries) {
        if (index_entry.key.size() >
            std::numeric_limits<std::uint32_t>::max()) {
            throw StorageError(
                "SSTable index key exceeds format limits");
        }

        append_u32(
            bytes,
            static_cast<std::uint32_t>(index_entry.key.size()));

        append_u64(bytes, index_entry.offset);

        bytes.insert(
            bytes.end(),
            index_entry.key.begin(),
            index_entry.key.end());
    }

    const auto index_size =
        static_cast<std::uint64_t>(bytes.size()) - index_offset;

    std::vector<std::uint8_t> footer;

    footer.insert(
        footer.end(),
        kFooterMagic.begin(),
        kFooterMagic.end());

    footer.push_back(kVersion);
    footer.insert(footer.end(), 3, 0);

    append_u64(footer, index_offset);
    append_u64(footer, index_size);
    append_u64(footer, index_entries.size());

    append_u32(
        footer,
        crc32(bytes.data(), bytes.size()));

    bytes.insert(bytes.end(), footer.begin(), footer.end());

    const auto final_path = directory / table_filename(generation);
    const auto temporary_path =
        std::filesystem::path(final_path.string() + ".tmp");

    const int descriptor = ::open(
        temporary_path.c_str(),
        O_CREAT | O_TRUNC | O_WRONLY,
        0644);

    if (descriptor < 0) {
        throw StorageError(
            "Unable to create SSTable: " +
            std::string(std::strerror(errno)));
    }

    try {
        write_all(descriptor, bytes);

        if (::fsync(descriptor) != 0) {
            throw StorageError(
                "Unable to fsync SSTable: " +
                std::string(std::strerror(errno)));
        }

        if (::close(descriptor) != 0) {
            throw StorageError(
                "Unable to close SSTable: " +
                std::string(std::strerror(errno)));
        }
    } catch (...) {
        ::close(descriptor);
        std::error_code ignored;
        std::filesystem::remove(temporary_path, ignored);
        throw;
    }

    std::filesystem::rename(temporary_path, final_path);

    const int directory_descriptor =
        ::open(directory.c_str(), O_RDONLY);

    if (directory_descriptor >= 0) {
        ::fsync(directory_descriptor);
        ::close(directory_descriptor);
    }

    SSTableMetadata metadata{
        final_path,
        generation,
        static_cast<std::uint64_t>(entries.size()),
        min_sequence,
        max_sequence,
        entries.front().key,
        entries.back().key,
    };

    return SSTable(
        std::move(metadata),
        std::move(bytes),
        std::move(index_entries),
        index_offset);
}

SSTable SSTable::open(const std::filesystem::path& path) {
    auto bytes = read_file(path);

    if (bytes.size() < kHeaderSize + kFooterSize) {
        throw StorageError("SSTable is too small");
    }

    const std::span<const std::uint8_t> view(bytes);

    if (!std::equal(
            kHeaderMagic.begin(),
            kHeaderMagic.end(),
            view.begin())) {
        throw StorageError("Invalid SSTable header magic");
    }

    if (view[4] != kVersion) {
        throw StorageError("Unsupported SSTable version");
    }

    const auto generation = read_u64(view, 8);
    const auto entry_count = read_u64(view, 16);
    const auto max_sequence = read_u64(view, 24);

    if (generation != parse_generation(path)) {
        throw StorageError(
            "SSTable generation does not match filename");
    }

    const auto footer_offset = bytes.size() - kFooterSize;

    if (!std::equal(
            kFooterMagic.begin(),
            kFooterMagic.end(),
            view.begin() +
                static_cast<std::ptrdiff_t>(footer_offset))) {
        throw StorageError("Invalid SSTable footer magic");
    }

    if (view[footer_offset + 4] != kVersion) {
        throw StorageError("Unsupported SSTable footer version");
    }

    const auto index_offset =
        read_u64(view, footer_offset + 8);

    const auto index_size =
        read_u64(view, footer_offset + 16);

    const auto index_count =
        read_u64(view, footer_offset + 24);

    const auto expected_checksum =
        read_u32(view, footer_offset + 32);

    if (index_offset < kHeaderSize ||
        index_offset > footer_offset ||
        index_size >
            static_cast<std::uint64_t>(footer_offset) - index_offset ||
        index_offset + index_size != footer_offset) {
        throw StorageError("Invalid SSTable index bounds");
    }

    const auto actual_checksum = crc32(
        view.data(),
        footer_offset);

    if (actual_checksum != expected_checksum) {
        throw StorageError("SSTable checksum mismatch");
    }

    std::vector<IndexEntry> index_entries;

    std::size_t cursor = checked_size(index_offset);
    const auto index_end =
        checked_size(index_offset + index_size);

    for (std::uint64_t index = 0; index < index_count; ++index) {
        if (cursor + 12 > index_end) {
            throw StorageError("Truncated SSTable index");
        }

        const auto key_length = read_u32(view, cursor);
        cursor += 4;

        const auto offset = read_u64(view, cursor);
        cursor += 8;

        if (key_length > kMaxFieldSize ||
            cursor + key_length > index_end) {
            throw StorageError("Invalid SSTable index key");
        }

        std::string key(
            reinterpret_cast<const char*>(bytes.data() + cursor),
            key_length);

        cursor += key_length;

        if (offset < kHeaderSize || offset >= index_offset) {
            throw StorageError("Invalid SSTable record offset");
        }

        if (!index_entries.empty() &&
            index_entries.back().key >= key) {
            throw StorageError("Unsorted SSTable index");
        }

        index_entries.push_back(
            IndexEntry{std::move(key), offset});
    }

    if (cursor != index_end) {
        throw StorageError("Unexpected SSTable index bytes");
    }

    SSTableMetadata metadata{
        path,
        generation,
        entry_count,
        0,
        max_sequence,
        {},
        {},
    };

    SSTable table(
        std::move(metadata),
        std::move(bytes),
        std::move(index_entries),
        index_offset);

    const auto decoded = table.entries();

    if (decoded.size() != entry_count) {
        throw StorageError("SSTable entry count mismatch");
    }

    if (!decoded.empty()) {
        table.metadata_.smallest_key = decoded.front().key;
        table.metadata_.largest_key = decoded.back().key;

        table.metadata_.min_sequence =
            std::min_element(
                decoded.begin(),
                decoded.end(),
                [](const auto& left, const auto& right) {
                    return left.sequence < right.sequence;
                })->sequence;
    }

    return table;
}

SSTable::SSTable(
    SSTableMetadata metadata,
    std::vector<std::uint8_t> data,
    std::vector<IndexEntry> index,
    const std::uint64_t data_end)
    : metadata_(std::move(metadata)),
      data_(std::move(data)),
      index_(std::move(index)),
      data_end_(data_end) {}

std::vector<MemTableEntry> SSTable::entries() const {
    std::vector<MemTableEntry> result;
    result.reserve(
        static_cast<std::size_t>(metadata_.entry_count));

    const std::span<const std::uint8_t> view(data_);

    std::size_t cursor = kHeaderSize;
    const auto end = checked_size(data_end_);

    std::string previous_key;

    while (cursor < end) {
        if (cursor + 20 > end) {
            throw StorageError("Truncated SSTable record header");
        }

        const auto record_start = cursor;

        const auto key_length = read_u32(view, cursor);
        cursor += 4;

        const auto value_length = read_u32(view, cursor);
        cursor += 4;

        const auto sequence = read_u64(view, cursor);
        cursor += 8;

        const auto tombstone = view[cursor] != 0;
        cursor += 4;

        if (key_length > kMaxFieldSize ||
            value_length > kMaxFieldSize ||
            cursor + key_length + value_length + 4 > end) {
            throw StorageError("Invalid SSTable record lengths");
        }

        std::string key(
            reinterpret_cast<const char*>(data_.data() + cursor),
            key_length);

        cursor += key_length;

        std::string value(
            reinterpret_cast<const char*>(data_.data() + cursor),
            value_length);

        cursor += value_length;

        const auto expected_checksum = read_u32(view, cursor);

        const auto record_without_checksum =
            view.subspan(record_start, cursor - record_start);

        const auto actual_checksum =
            crc32(
                record_without_checksum.data(),
                record_without_checksum.size());

        cursor += 4;

        if (actual_checksum != expected_checksum) {
            throw StorageError("SSTable record checksum mismatch");
        }

        if (!previous_key.empty() && previous_key >= key) {
            throw StorageError("SSTable records are not sorted");
        }

        previous_key = key;

        result.push_back(
            MemTableEntry{
                std::move(key),
                std::move(value),
                sequence,
                tombstone,
            });
    }

    if (cursor != end) {
        throw StorageError("Unexpected SSTable data bytes");
    }

    return result;
}

std::optional<MemTableEntry> SSTable::get(
    const std::string_view key) const {

    if (metadata_.entry_count == 0 ||
        key < metadata_.smallest_key ||
        key > metadata_.largest_key) {
        return std::nullopt;
    }

    std::uint64_t start_offset = kHeaderSize;

    if (!index_.empty()) {
        const auto iterator = std::upper_bound(
            index_.begin(),
            index_.end(),
            key,
            [](const std::string_view target, const IndexEntry& entry) {
                return target < entry.key;
            });

        if (iterator != index_.begin()) {
            start_offset = std::prev(iterator)->offset;
        }
    }

    const std::span<const std::uint8_t> view(data_);

    std::size_t cursor = checked_size(start_offset);
    const auto end = checked_size(data_end_);

    while (cursor < end) {
        if (cursor + 20 > end) {
            throw StorageError("Truncated SSTable record header");
        }

        const auto record_start = cursor;

        const auto key_length = read_u32(view, cursor);
        cursor += 4;

        const auto value_length = read_u32(view, cursor);
        cursor += 4;

        const auto sequence = read_u64(view, cursor);
        cursor += 8;

        const auto tombstone = view[cursor] != 0;
        cursor += 4;

        if (key_length > kMaxFieldSize ||
            value_length > kMaxFieldSize ||
            cursor + key_length + value_length + 4 > end) {
            throw StorageError("Invalid SSTable record lengths");
        }

        std::string record_key(
            reinterpret_cast<const char*>(data_.data() + cursor),
            key_length);

        cursor += key_length;

        std::string value(
            reinterpret_cast<const char*>(data_.data() + cursor),
            value_length);

        cursor += value_length;

        const auto expected_checksum = read_u32(view, cursor);

        const auto actual_checksum = crc32(
            view.data() + record_start,
            cursor - record_start);

        cursor += 4;

        if (actual_checksum != expected_checksum) {
            throw StorageError("SSTable record checksum mismatch");
        }

        if (record_key == key) {
            return MemTableEntry{
                std::move(record_key),
                std::move(value),
                sequence,
                tombstone,
            };
        }

        if (record_key > key) {
            return std::nullopt;
        }
    }

    return std::nullopt;
}

const SSTableMetadata& SSTable::metadata() const noexcept {
    return metadata_;
}

std::vector<std::filesystem::path> discover_sstables(
    const std::filesystem::path& directory) {

    std::vector<std::filesystem::path> result;

    if (!std::filesystem::exists(directory)) {
        return result;
    }

    for (const auto& entry :
         std::filesystem::directory_iterator(directory)) {

        if (!entry.is_regular_file()) {
            continue;
        }

        const auto filename = entry.path().filename().string();

        if (filename.rfind("sst-", 0) == 0 &&
            entry.path().extension() == ".sst") {
            result.push_back(entry.path());
        }
    }

    std::sort(result.begin(), result.end());

    return result;
}

}  // namespace distributeddb::storage
