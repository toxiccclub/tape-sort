#include "tape_config.h"

#include <cctype>
#include <chrono>
#include <cstddef>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>

namespace {
inline std::string trim(std::string s) {
  auto isSpace = [](unsigned char c) { return std::isspace(c) != 0; };
  while (!s.empty() && isSpace(s.front())) {
    s.erase(s.begin());
  }
  while (!s.empty() && isSpace(s.back())) {
    s.pop_back();
  }
  return s;
}
}  // namespace

TapeConfig TapeConfig::load(const std::filesystem::path& path) {
  TapeConfig cfg;
  std::ifstream in(path);
  if (!in) {
    throw std::runtime_error("Cannot open config: " + path.string());
  }

  std::string line;
  while (std::getline(in, line)) {
    auto commentPos = line.find('#');
    if (commentPos != std::string::npos) {
      line = line.substr(0, commentPos);
    }
    line = trim(line);
    if (line.empty()) {
      continue;
    }

    auto eq = line.find('=');
    if (eq == std::string::npos) {
      continue;
    }

    std::string const key = trim(line.substr(0, eq));
    std::string const value = trim(line.substr(eq + 1));

    auto toMs = [](const std::string& s) {
      return std::chrono::milliseconds(std::stoll(s));
    };

    if (key == "read_delay_ms") {
      cfg.read_delay = toMs(value);
    } else if (key == "write_delay_ms") {
      cfg.write_delay = toMs(value);
    } else if (key == "move_delay_ms") {
      cfg.move_delay = toMs(value);
    } else if (key == "rewind_delay_ms") {
      cfg.rewind_delay = toMs(value);
    } else if (key == "memory_limit_bytes") {
      cfg.memory_limit_bytes = static_cast<std::size_t>(std::stoull(value));
    } else if (key == "tmp_dir") {
      cfg.tmp_dir = value;
    }
  }

  return cfg;
}
