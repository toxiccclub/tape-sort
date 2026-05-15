#pragma once

#include <chrono>
#include <cstddef>
#include <filesystem>

struct TapeConfig {
  std::chrono::milliseconds read_delay{0};
  std::chrono::milliseconds write_delay{0};
  std::chrono::milliseconds move_delay{0};
  std::chrono::milliseconds rewind_delay{0};

  std::size_t memory_limit_bytes{1U << 20};
  std::filesystem::path tmp_dir{"tmp"};

  static TapeConfig load(const std::filesystem::path& path);
};