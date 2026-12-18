#include "infrastructure/FileAuditLogger.hpp"

#include <atomic>
#include <cassert>
#include <stdexcept>
#include <utility>

namespace infrastructure {

namespace {

std::atomic<int> gActiveAuditLoggers{0};

}  // namespace

FileAuditLogger::FileAuditLogger(std::string filePath, bool append)
    : filePath_(std::move(filePath)), stream_(), writtenCount_(0), ownsHandle_(false) {
    if (filePath_.empty()) {
        throw std::invalid_argument("FileAuditLogger path cannot be empty");
    }
    const std::ios::openmode mode =
        std::ios::out | (append ? std::ios::app : std::ios::trunc);
    stream_.open(filePath_, mode);
    if (!stream_.is_open()) {
        throw std::runtime_error("FileAuditLogger: failed to open audit log file: " + filePath_);
    }
    ownsHandle_ = true;
    gActiveAuditLoggers.fetch_add(1, std::memory_order_relaxed);
    assert(keepsPromise());
}

FileAuditLogger::~FileAuditLogger() noexcept {
    releaseHandle();
}

FileAuditLogger::FileAuditLogger(FileAuditLogger&& other) noexcept
    : filePath_(std::move(other.filePath_)),
      stream_(std::move(other.stream_)),
      writtenCount_(other.writtenCount_),
      ownsHandle_(other.ownsHandle_) {
    other.writtenCount_ = 0;
    other.ownsHandle_ = false;
}

FileAuditLogger& FileAuditLogger::operator=(FileAuditLogger&& other) noexcept {
    if (this != &other) {
        releaseHandle();
        filePath_ = std::move(other.filePath_);
        stream_ = std::move(other.stream_);
        writtenCount_ = other.writtenCount_;
        ownsHandle_ = other.ownsHandle_;
        other.writtenCount_ = 0;
        other.ownsHandle_ = false;
    }
    return *this;
}

bool FileAuditLogger::keepsPromise() const {
    if (!ownsHandle_) {
        return true;  // Valid moved-from state
    }
    return !filePath_.empty() && stream_.is_open();
}

void FileAuditLogger::record(const domain::ports::AuditEntry& entry) {
    if (!isOpen()) {
        throw std::logic_error("FileAuditLogger: cannot write to a moved-from or closed logger");
    }
    stream_ << entry.timestampEpoch() << '|'
            << sanitizeField(entry.actor()) << '|'
            << sanitizeField(entry.action()) << '|'
            << sanitizeField(entry.targetId()) << '|'
            << sanitizeField(entry.detail()) << '\n';
    if (!stream_.good()) {
        throw std::runtime_error("FileAuditLogger: write failure on " + filePath_);
    }
    ++writtenCount_;
}

void FileAuditLogger::flush() {
    if (isOpen()) {
        stream_.flush();
    }
}

int FileAuditLogger::activeOpenLoggers() {
    return gActiveAuditLoggers.load(std::memory_order_relaxed);
}

void FileAuditLogger::releaseHandle() noexcept {
    if (ownsHandle_) {
        if (stream_.is_open()) {
            stream_.flush();
            stream_.close();
        }
        ownsHandle_ = false;
        gActiveAuditLoggers.fetch_sub(1, std::memory_order_relaxed);
    }
}

std::string FileAuditLogger::sanitizeField(const std::string& text) {
    std::string cleaned;
    cleaned.reserve(text.size());
    for (const char ch : text) {
        if (ch == '\n' || ch == '\r' || ch == '|') {
            cleaned.push_back(' ');
        } else {
            cleaned.push_back(ch);
        }
    }
    return cleaned;
}

}  // namespace infrastructure
