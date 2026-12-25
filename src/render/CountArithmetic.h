#pragma once

#include <cstddef>
#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

namespace render::detail {
  inline std::uint64_t saturatedAdd(std::uint64_t a, std::uint64_t b) {
    if (b > std::numeric_limits<std::uint64_t>::max() - a) {
      return std::numeric_limits<std::uint64_t>::max();
    }
    return a + b;
  }

  inline std::uint64_t saturatedProduct(std::uint64_t lhs, std::uint64_t rhs) {
    if (lhs != 0 && rhs > std::numeric_limits<std::uint64_t>::max() / lhs) {
      return std::numeric_limits<std::uint64_t>::max();
    }
    return lhs * rhs;
  }

  inline std::uint64_t saturatedByteSize(std::uint64_t count, std::uint64_t bytesPerItem) {
    return saturatedProduct(count, bytesPerItem);
  }

  template<typename Value>
  inline std::uint64_t saturatedByteSize(std::uint64_t count) {
    return saturatedByteSize(count, sizeof(Value));
  }

  inline std::uint64_t saturatedSubtract(std::uint64_t value, std::uint64_t amount) {
    return value > amount ? value - amount : 0;
  }

  inline double fraction(std::uint64_t numerator, std::uint64_t denominator) {
    if (denominator == 0) {
      return 0.0;
    }
    return static_cast<double>(numerator) / static_cast<double>(denominator);
  }

  inline std::uint64_t checkedAdd(std::uint64_t a, std::uint64_t b, const std::string& message) {
    if (a > std::numeric_limits<std::uint64_t>::max() - b) {
      throw std::overflow_error(message);
    }
    return a + b;
  }

  inline std::uint32_t checkedU32(std::uint64_t value, const char* label) {
    if (value > std::numeric_limits<std::uint32_t>::max()) {
      throw std::overflow_error(std::string(label) + " exceeds GPU 32-bit count range");
    }
    return static_cast<std::uint32_t>(value);
  }

  inline std::uint64_t checkedProduct(std::uint64_t count, std::uint64_t bytesPerItem,
                                      const std::string& message) {
    if (bytesPerItem != 0 && count > std::numeric_limits<std::uint64_t>::max() / bytesPerItem) {
      throw std::overflow_error(message);
    }
    return count * bytesPerItem;
  }

  inline std::uint64_t checkedCountProduct(std::uint64_t left, std::uint64_t right,
                                           const std::string& label) {
    return checkedProduct(left, right, label + " count overflows");
  }

  inline std::uint64_t checkedByteSizeAdd(std::uint64_t left, std::uint64_t right,
                                          const std::string& label) {
    return checkedAdd(left, right, label + " byte size overflows");
  }

  inline std::uint64_t checkedByteSizeProduct(std::uint64_t count, std::uint64_t bytesPerItem,
                                              const std::string& label) {
    return checkedProduct(count, bytesPerItem, label + " byte size overflows");
  }

  // Throws std::runtime_error when a retained path count cannot be addressed by a 32-bit shader
  // index. `label` names the backend, e.g. "Metal diffuse frontier compaction".
  inline void validateShaderIndexCount(std::size_t retainedPathCount, const char* label) {
    if (retainedPathCount > std::numeric_limits<std::uint32_t>::max()) {
      throw std::runtime_error(std::string(label) +
                               " retained path count exceeds shader index range");
    }
  }

  template<typename Actual>
  inline void validateResultCount(Actual actual, std::uint64_t expected, const char* message) {
    if (static_cast<std::uint64_t>(actual) != expected) {
      throw std::logic_error(message);
    }
  }

  template<typename Pointer>
  inline void requirePresent(const Pointer& pointer, const char* message) {
    if (!pointer) {
      throw std::logic_error(message);
    }
  }
}
