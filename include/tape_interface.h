#pragma once

#include <cstddef>
#include <cstdint>

class ITape {
 public:
  ITape() = default;
  virtual ~ITape() = default;

  ITape(const ITape&) = delete;
  ITape& operator=(const ITape&) = delete;
  ITape(ITape&&) = delete;
  ITape& operator=(ITape&&) = delete;

  virtual std::int32_t read() = 0;
  virtual void write(std::int32_t value) = 0;

  virtual void moveLeft() = 0;
  virtual void moveRight() = 0;
  virtual void rewind() = 0;

  [[nodiscard]] virtual std::size_t position() const = 0;
  [[nodiscard]] virtual std::size_t size() const = 0;
  [[nodiscard]] virtual bool atEnd() const = 0;
  virtual void truncate() = 0;
};
