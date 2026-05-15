#include "file_tape.h"

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <stdexcept>
#include <thread>
#include <utility>

#include "tape_config.h"

FileTape::FileTape(std::filesystem::path path, TapeConfig cfg, Mode mode)
    : path_(std::move(path)), cfg_(std::move(cfg)), mode_(mode) {
  if (mode_ == Mode::TruncateWrite) {
    openStream(true);
  } else {
    openStream(false);
    refreshSizeFromDisk();
  }
}

FileTape::~FileTape() {
  if (stream_.is_open()) {
    stream_.flush();
    stream_.close();
  }
}

void FileTape::openStream(bool truncateFile) {
  std::filesystem::create_directories(path_.parent_path().empty()
                                          ? std::filesystem::path{"."}
                                          : path_.parent_path());

  if (mode_ == Mode::ReadOnly) {
    stream_.open(path_, std::ios::in | std::ios::binary);
  } else {
    if (truncateFile) {
      { std::ofstream const clear(path_, std::ios::binary | std::ios::trunc); }
    }
    stream_.open(path_, std::ios::in | std::ios::out | std::ios::binary);
    if (!stream_.is_open()) {
      std::ofstream create(path_, std::ios::binary);
      create.close();
      stream_.open(path_, std::ios::in | std::ios::out | std::ios::binary);
    }
  }

  if (!stream_.is_open()) {
    throw std::runtime_error("Cannot open tape file: " + path_.string());
  }
}

void FileTape::refreshSizeFromDisk() {
  if (!std::filesystem::exists(path_)) {
    size_ = 0;
    return;
  }
  auto bytes = std::filesystem::file_size(path_);
  if (bytes % cellSize != 0) {
    throw std::runtime_error(
        "Invalid tape file (not aligned to int32 cells): " + path_.string());
  }
  size_ = static_cast<std::size_t>(bytes / cellSize);
}

void FileTape::sleepFor(const std::chrono::milliseconds& d) {
  if (d.count() > 0) {
    std::this_thread::sleep_for(d);
  }
}

void FileTape::syncToPos() {
  stream_.clear();
  const auto bytePos = static_cast<std::streamoff>(pos_ * cellSize);
  stream_.seekg(bytePos, std::ios::beg);
  stream_.seekp(bytePos, std::ios::beg);
  if (!stream_) {
    throwIoError("seek failed");
  }
}

[[noreturn]] void FileTape::throwIoError(const std::string& what) const {
  throw std::runtime_error("Tape IO error on " + path_.string() + ": " + what);
}

std::int32_t FileTape::read() {
  if (atEnd()) {
    throw std::runtime_error("Read past end of tape: " + path_.string());
  }
  sleepFor(cfg_.read_delay);
  syncToPos();

  std::int32_t value{};
  stream_.read(reinterpret_cast<char*>(&value), sizeof(value));
  if (!stream_) {
    throwIoError("read failed");
  }
  return value;
}

void FileTape::write(std::int32_t value) {
  if (mode_ == Mode::ReadOnly) {
    throw std::runtime_error("Write to read-only tape: " + path_.string());
  }
  sleepFor(cfg_.write_delay);
  syncToPos();

  stream_.write(reinterpret_cast<const char*>(&value), sizeof(value));
  if (!stream_) {
    throwIoError("write failed");
  }
  stream_.flush();

  if (pos_ == size_) {
    ++size_;
  }
}

void FileTape::moveLeft() {
  if (pos_ == 0) {
    throw std::runtime_error("Move left past start of tape: " + path_.string());
  }
  sleepFor(cfg_.move_delay);
  --pos_;
}

void FileTape::moveRight() {
  sleepFor(cfg_.move_delay);
  ++pos_;
}

void FileTape::rewind() {
  sleepFor(cfg_.rewind_delay);
  pos_ = 0;
}

std::size_t FileTape::position() const { return pos_; }

std::size_t FileTape::size() const { return size_; }

bool FileTape::atEnd() const { return pos_ >= size_; }

void FileTape::truncate() {
  if (mode_ == Mode::ReadOnly) {
    throw std::runtime_error("Cannot truncate read-only tape: " +
                             path_.string());
  }
  stream_.close();
  { std::ofstream const clear(path_, std::ios::binary | std::ios::trunc); }
  stream_.open(path_, std::ios::in | std::ios::out | std::ios::binary);
  if (!stream_) {
    throw std::runtime_error("Cannot reopen truncated tape: " + path_.string());
  }
  pos_ = 0;
  size_ = 0;
}