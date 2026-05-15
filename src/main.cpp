#include <exception>
#include <filesystem>
#include <iostream>

#include "tape_config.h"
#include "tape_sorter.h"

int main(int argc, char** argv) {
  try {
    if (argc < 3 || argc > 4) {
      std::cerr
          << "Usage: tape_sort <input_file> <output_file> [config_file]\n";
      return 1;
    }

    const std::filesystem::path inputPath = argv[1];
    const std::filesystem::path outputPath = argv[2];
    const std::filesystem::path configPath =
        (argc == 4) ? argv[3] : std::filesystem::path{"config/tape_config.txt"};

    const TapeConfig cfg = TapeConfig::load(configPath);
    TapeSorter sorter(cfg);
    sorter.sortFile(inputPath, outputPath);

    std::cout << "Sorting completed\n";
    return 0;
  } catch (const std::exception& ex) {
    std::cerr << "Error: " << ex.what() << '\n';
    return 2;
  }
}