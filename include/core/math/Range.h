#pragma once

#include <iostream>

#include "core/math/Number.h"

/**
  * Represents a closed range, between begin() and end(), including.
  * 
  * @tparam T the number type used to store the end points of the range.
  */
template<class T>
class Range {
public:
  /**
    * Creates a new range between begin and end.
    */
  inline constexpr explicit Range(const T& begin, const T& end)
      : m_begin(begin),
        m_end(end) {
  }

  /**
    * @returns the begin of the Range.
    */
  [[nodiscard]] inline constexpr T begin() const noexcept {
    return m_begin;
  }

  /**
    * @returns the end of the Range.
    */
  [[nodiscard]] inline constexpr T end() const noexcept {
    return m_end;
  }

  /**
    * @returns true if value is inside the Range, false otherwise.
    */
  [[nodiscard]] inline constexpr bool contains(const T& value) const noexcept {
    return begin() <= value && value <= end();
  }

  /**
    * @returns value, clamped to the boundaries of this Range.
    */
  [[nodiscard]] inline constexpr T clamp(const T& value) const noexcept {
    // MULL_EXEMPT: value == begin() returns begin() either way, so < vs <= is equivalent
    if (value < begin()) {
      return begin();
    } else if (value > end()) {  // MULL_EXEMPT: value == end() returns end() either way, so > vs >= is equivalent
      return end();
    } else {
      return value;
    }
  }

  /**
    * @returns a random number from within the Range.
    */
  inline T random() const {
    return ::random<T>(begin(), end());
  }

  /**
    * @returns the range [0, 1], used to clamp normalized coefficients
    *   (e.g. BRDF reflection/transmission coefficients).
    */
  [[nodiscard]] static inline constexpr Range<T> unit() noexcept {
    return Range<T>(0, 1);
  }

private:
  T m_begin;
  T m_end;
};

/**
  * Outputs the range to the given std::ostream.
  * 
  * @returns os.
  */
template<class T>
std::ostream& operator<<(std::ostream& os, const Range<T>& range) {
  os << '[' << range.begin() << ", " << range.end() << ']';

  return os;
}

/**
  * Shortcut for range of floats.
  */
typedef Range<float> Rangef;

/**
  * Shortcut for Range of doubles.
  */
typedef Range<double> Ranged;
