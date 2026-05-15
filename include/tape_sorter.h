#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <vector>

#include "file_tape.h"
#include "tape_config.h"
#include "tape_interface.h"

class TapeSorter final {
 public:
  explicit TapeSorter(TapeConfig cfg);

  void sortFile(const std::filesystem::path& inputPath,
                const std::filesystem::path& outputPath);

 private:
  TapeConfig cfg_;

  [[nodiscard]] std::size_t chunkSize() const;

  [[nodiscard]] static std::int32_t take(ITape& tape);
  static void writeBuffer(ITape& tape, const std::vector<std::int32_t>& buffer);

  [[nodiscard]] static std::size_t mergeRuns(ITape& srcA, std::size_t lenA,
                                             ITape& srcB, std::size_t lenB,
                                             ITape& dst);

  void distributeRuns(ITape& input, ITape& t1, std::vector<std::size_t>& runs1,
                      ITape& t2, std::vector<std::size_t>& runs2);

  static void mergePass(FileTape*& src1, FileTape*& src2, FileTape*& dst1,
                        FileTape*& dst2, std::vector<std::size_t>& runsSrc1,
                        std::vector<std::size_t>& runsSrc2);
};
