#pragma once

#include <chrono>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>

#include "tape_config.h"
#include "tape_interface.h"

class FileTape final : public ITape {
 public:
  enum class Mode : std::uint8_t { ReadOnly, ReadWrite, TruncateWrite };

  FileTape(std::filesystem::path path, TapeConfig cfg, Mode mode);
  ~FileTape() override;

  FileTape(const FileTape&) = delete;
  FileTape& operator=(const FileTape&) = delete;
  FileTape(FileTape&&) = delete;
  FileTape& operator=(FileTape&&) = delete;

  std::int32_t read() override;
  void write(std::int32_t value) override;

  void moveLeft() override;
  void moveRight() override;
  void rewind() override;

  [[nodiscard]] std::size_t position() const override;
  [[nodiscard]] std::size_t size() const override;
  [[nodiscard]] bool atEnd() const override;
  void truncate() override;

 private:
  static constexpr std::size_t cellSize = sizeof(std::int32_t);

  std::filesystem::path path_;
  TapeConfig cfg_;
  Mode mode_;
  std::fstream stream_;
  std::size_t pos_{0};
  std::size_t size_{0};

  void openStream(bool truncateFile);
  void syncToPos();
  static void sleepFor(const std::chrono::milliseconds& d);
  void refreshSizeFromDisk();
  [[noreturn]] void throwIoError(const std::string& what) const;
};
