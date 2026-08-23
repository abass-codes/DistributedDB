#pragma once

#include "distributeddb/storage/types.hpp"

#include <filesystem>
#include <fstream>
#include <vector>

namespace distributeddb::storage {

class WriteAheadLog {
public:
    explicit WriteAheadLog(std::filesystem::path path);
    ~WriteAheadLog();

    WriteAheadLog(const WriteAheadLog&) = delete;
    WriteAheadLog& operator=(const WriteAheadLog&) = delete;
    WriteAheadLog(WriteAheadLog&&) = delete;
    WriteAheadLog& operator=(WriteAheadLog&&) = delete;

    void open();
    void close();

    void append(const Record& record);
    void sync();

    [[nodiscard]] std::vector<Record> replay() const;
    [[nodiscard]] const std::filesystem::path& path() const noexcept;

private:
    std::filesystem::path path_;
    std::ofstream stream_;
};

}  // namespace distributeddb::storage
