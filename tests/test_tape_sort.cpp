#include <algorithm>
#include <cassert>
#include <climits>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <ios>
#include <numeric>
#include <random>
#include <vector>

#include "tape_config.h"
#include "tape_sorter.h"

namespace {
void writeInts(const std::filesystem::path& p,
               const std::vector<std::int32_t>& v) {
  std::ofstream out(p, std::ios::binary | std::ios::trunc);
  for (auto x : v) {
    out.write(reinterpret_cast<const char*>(&x), sizeof(x));
  }
}

std::vector<std::int32_t> readInts(const std::filesystem::path& p) {
  std::ifstream in(p, std::ios::binary);
  std::vector<std::int32_t> v;
  std::int32_t x{};
  while (in.read(reinterpret_cast<char*>(&x), sizeof(x))) {
    v.push_back(x);
  }
  return v;
}

void runSort(const std::filesystem::path& dir,
             const std::vector<std::int32_t>& data, std::size_t memBytes) {
  std::filesystem::create_directories(dir);
  TapeConfig cfg;
  cfg.memory_limit_bytes = memBytes;
  cfg.tmp_dir = dir / "tmp";

  const auto input = dir / "input.bin";
  const auto output = dir / "output.bin";
  writeInts(input, data);

  TapeSorter sorter(cfg);
  sorter.sortFile(input, output);

  auto got = readInts(output);
  auto expected = data;
  std::sort(expected.begin(), expected.end());
  assert(got == expected);
}

void testEmpty() { runSort("tmp_test/empty", {}, 64); }

void testSingleElement() { runSort("tmp_test/single", {42}, 64); }

void testAlreadySorted() {
  runSort("tmp_test/sorted", {-3, 0, 1, 5, 10, 100}, 8);
}

void testReverseSorted() {
  runSort("tmp_test/reverse", {100, 10, 5, 1, 0, -3}, 8);
}

void testAllSame() { runSort("tmp_test/same", {7, 7, 7, 7, 7}, 8); }

void testNegatives() { runSort("tmp_test/neg", {-5, -1, -10, 0, 3}, 8); }

void testExtremes() {
  runSort("tmp_test/extremes",
          {INT32_MAX, INT32_MIN, 0, -1, 1, INT32_MAX, INT32_MIN}, 8);
}

void testExactlyOneChunk() {
  runSort("tmp_test/onechunk", {4, 3, 2, 1}, 4 * sizeof(std::int32_t));
}

void testTwoChunks() {
  runSort("tmp_test/twochunks", {5, -1, 7, 3}, 2 * sizeof(std::int32_t));
}

void testOddRunCount() {
  runSort("tmp_test/oddruns", {5, -1, 7, 3, 0}, sizeof(std::int32_t));
}

void testMultiplePasses() {
  runSort("tmp_test/multi", {5, -1, 7, 7, 3, 0, -10, 42, 1},
          sizeof(std::int32_t));
}

void testLarge() {
  std::vector<std::int32_t> data(1000);
  std::iota(data.begin(), data.end(), -500);
  std::mt19937 rng(12345);
  std::shuffle(data.begin(), data.end(), rng);
  runSort("tmp_test/large", data, 16 * sizeof(std::int32_t));
}

void testDuplicatesLarge() {
  std::vector<std::int32_t> data(200, 0);
  for (std::size_t i = 0; i < data.size(); i += 3) {
    data[i] = static_cast<std::int32_t>(i % 5);
  }
  runSort("tmp_test/dups", data, 8 * sizeof(std::int32_t));
}
}  // namespace
int main() {
  testEmpty();
  testSingleElement();
  testAlreadySorted();
  testReverseSorted();
  testAllSame();
  testNegatives();
  testExtremes();
  testExactlyOneChunk();
  testTwoChunks();
  testOddRunCount();
  testMultiplePasses();
  testLarge();
  testDuplicatesLarge();
  return 0;
}
