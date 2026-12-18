#ifndef INFRASTRUCTURE_FILE_AUDIT_LOGGER_HPP
#define INFRASTRUCTURE_FILE_AUDIT_LOGGER_HPP

#include <cstddef>
#include <fstream>
#include <string>

#include "domain/ports/IAuditLogger.hpp"

namespace infrastructure {

// Invariant: When active (not moved-from), stream_.is_open() == true && !filePath_.empty().
// RAII Non-Memory Resource Owner (OOP MC2):
//   - Acquires OS file handle on construction; throws std::runtime_error if opening fails.
//   - Non-copyable to guarantee unique ownership of the OS handle.
//   - Deterministically flushes and closes the file handle in ~FileAuditLogger(), even during
//     stack unwinding after an exception.
class FileAuditLogger final : public domain::ports::IAuditLogger {
public:
    explicit FileAuditLogger(std::string filePath, bool append = true);
    ~FileAuditLogger() noexcept override;

    FileAuditLogger(const FileAuditLogger&) = delete;
    FileAuditLogger& operator=(const FileAuditLogger&) = delete;

    FileAuditLogger(FileAuditLogger&& other) noexcept;
    FileAuditLogger& operator=(FileAuditLogger&& other) noexcept;

    bool keepsPromise() const;
    void record(const domain::ports::AuditEntry& entry) override;
    void flush() override;

    bool isOpen() const { return ownsHandle_ && stream_.is_open(); }
    const std::string& filePath() const { return filePath_; }
    std::size_t writtenCount() const { return writtenCount_; }

    static int activeOpenLoggers();

private:
    std::string filePath_;
    std::ofstream stream_;
    std::size_t writtenCount_;
    bool ownsHandle_;

    void releaseHandle() noexcept;
    static std::string sanitizeField(const std::string& text);
};

}  // namespace infrastructure

#endif  // INFRASTRUCTURE_FILE_AUDIT_LOGGER_HPP
