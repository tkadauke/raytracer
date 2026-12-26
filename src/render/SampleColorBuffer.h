#pragma once

#include "core/Color.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace render::detail {
  class SampleColorBuffer {
  public:
    void resize(std::size_t sampleCount) {
      m_colors.resize(sampleCount, Colord::black());
    }

    [[nodiscard]] std::size_t size() const {
      return m_colors.size();
    }

    Colord& operator[](std::size_t sampleIndex) {
      return m_colors[sampleIndex];
    }

    const Colord& operator[](std::size_t sampleIndex) const {
      return m_colors[sampleIndex];
    }

    [[nodiscard]] const std::vector<Colord>& colors() const {
      return m_colors;
    }

    [[nodiscard]] std::vector<Colord> release() {
      return std::move(m_colors);
    }

  private:
    std::vector<Colord> m_colors;
  };
}
