#include "tape_sorter.h"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <stdexcept>
#include <system_error>
#include <utility>
#include <vector>

#include "file_tape.h"
#include "tape_config.h"
#include "tape_interface.h"

TapeSorter::TapeSorter(TapeConfig cfg) : cfg_(std::move(cfg)) {
  std::filesystem::create_directories(cfg_.tmp_dir);
}

std::size_t TapeSorter::chunkSize() const {
  std::size_t const cells = cfg_.memory_limit_bytes / sizeof(std::int32_t);
  return std::max<std::size_t>(1, cells);
}

std::int32_t TapeSorter::take(ITape& tape) {
  std::int32_t const v = tape.read();
  tape.moveRight();
  return v;
}

void TapeSorter::writeBuffer(ITape& tape,
                             const std::vector<std::int32_t>& buffer) {
  for (std::int32_t const v : buffer) {
    tape.write(v);
    tape.moveRight();
  }
}

std::size_t TapeSorter::mergeRuns(ITape& srcA, std::size_t lenA, ITape& srcB,
                                  std::size_t lenB, ITape& dst) {
  std::size_t outCount = 0;

  if (lenA > 0 && lenB > 0) {
    auto valA = srcA.read();
    auto valB = srcB.read();
    while (true) {
      if (valA <= valB) {
        dst.write(valA);
        dst.moveRight();
        srcA.moveRight();
        ++outCount;
        if (--lenA == 0) {
          break;
        }
        valA = srcA.read();
      } else {
        dst.write(valB);
        dst.moveRight();
        srcB.moveRight();
        ++outCount;
        if (--lenB == 0) {
          break;
        }
        valB = srcB.read();
      }
    }
  }

  while (lenA > 0) {
    dst.write(srcA.read());
    dst.moveRight();
    srcA.moveRight();
    --lenA;
    ++outCount;
  }

  while (lenB > 0) {
    dst.write(srcB.read());
    dst.moveRight();
    srcB.moveRight();
    --lenB;
    ++outCount;
  }

  return outCount;
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void TapeSorter::distributeRuns(ITape& input, ITape& t1,
                                std::vector<std::size_t>& runs1, ITape& t2,
                                std::vector<std::size_t>& runs2) {
  std::vector<std::int32_t> buffer;
  buffer.reserve(chunkSize());

  bool toFirst = true;
  while (!input.atEnd()) {
    buffer.clear();
    while (!input.atEnd() && buffer.size() < chunkSize()) {
      buffer.push_back(take(input));
    }
    std::sort(buffer.begin(), buffer.end());

    if (toFirst) {
      writeBuffer(t1, buffer);
      runs1.push_back(buffer.size());
    } else {
      writeBuffer(t2, buffer);
      runs2.push_back(buffer.size());
    }
    toFirst = !toFirst;
  }
}

void TapeSorter::mergePass(FileTape*& src1, FileTape*& src2, FileTape*& dst1,
                           FileTape*& dst2, std::vector<std::size_t>& runsSrc1,
                           std::vector<std::size_t>& runsSrc2) {
  dst1->truncate();
  dst2->truncate();
  src1->rewind();
  src2->rewind();

  std::vector<std::size_t> newRuns1;
  std::vector<std::size_t> newRuns2;
  const std::size_t pairs = std::max(runsSrc1.size(), runsSrc2.size());

  for (std::size_t i = 0; i < pairs; ++i) {
    const std::size_t lenA = (i < runsSrc1.size()) ? runsSrc1[i] : 0;
    const std::size_t lenB = (i < runsSrc2.size()) ? runsSrc2[i] : 0;

    ITape& tDst = (i % 2 == 0) ? *dst1 : *dst2;
    const std::size_t outLen = mergeRuns(*src1, lenA, *src2, lenB, tDst);

    if (i % 2 == 0) {
      newRuns1.push_back(outLen);
    } else {
      newRuns2.push_back(outLen);
    }
  }

  src1->truncate();
  src2->truncate();

  std::swap(src1, dst1);
  std::swap(src2, dst2);
  runsSrc1 = std::move(newRuns1);
  runsSrc2 = std::move(newRuns2);
}

// NOLINTNEXTLINE(bugprone-easily-swappable-parameters)
void TapeSorter::sortFile(const std::filesystem::path& inputPath,
                          const std::filesystem::path& outputPath) {
  struct TmpGuard {
    explicit TmpGuard(const std::filesystem::path& d) : dir_(d) {}
    ~TmpGuard() noexcept {
      for (const char* name :
           {"tmp_a.bin", "tmp_b.bin", "tmp_c.bin", "tmp_d.bin"}) {
        std::error_code ec;
        std::filesystem::remove(dir_ / name, ec);
      }
    }
    TmpGuard(const TmpGuard&) = delete;
    TmpGuard& operator=(const TmpGuard&) = delete;
    TmpGuard(TmpGuard&&) = delete;
    TmpGuard& operator=(TmpGuard&&) = delete;

   private:
    const std::filesystem::path& dir_;
  } const guard{cfg_.tmp_dir};

  FileTape input(inputPath, cfg_, FileTape::Mode::ReadOnly);
  FileTape out(outputPath, cfg_, FileTape::Mode::TruncateWrite);

  FileTape a(cfg_.tmp_dir / "tmp_a.bin", cfg_, FileTape::Mode::TruncateWrite);
  FileTape b(cfg_.tmp_dir / "tmp_b.bin", cfg_, FileTape::Mode::TruncateWrite);
  FileTape c(cfg_.tmp_dir / "tmp_c.bin", cfg_, FileTape::Mode::TruncateWrite);
  FileTape d(cfg_.tmp_dir / "tmp_d.bin", cfg_, FileTape::Mode::TruncateWrite);

  FileTape* src1 = &a;
  FileTape* src2 = &b;
  FileTape* dst1 = &c;
  FileTape* dst2 = &d;

  std::vector<std::size_t> runsSrc1;
  std::vector<std::size_t> runsSrc2;

  distributeRuns(input, *src1, runsSrc1, *src2, runsSrc2);

  if (runsSrc1.empty() && runsSrc2.empty()) {
    return;
  }

  while (runsSrc1.size() + runsSrc2.size() > 1) {
    mergePass(src1, src2, dst1, dst2, runsSrc1, runsSrc2);
  }

  FileTape* source = nullptr;
  std::size_t finalLen = 0;

  if (runsSrc1.size() == 1 && runsSrc2.empty()) {
    source = src1;
    finalLen = runsSrc1[0];
  } else if (runsSrc2.size() == 1 && runsSrc1.empty()) {
    source = src2;
    finalLen = runsSrc2[0];
  } else {
    throw std::runtime_error("Unexpected merge state");
  }

  source->rewind();
  for (std::size_t i = 0; i < finalLen; ++i) {
    out.write(take(*source));
    out.moveRight();
  }
}
