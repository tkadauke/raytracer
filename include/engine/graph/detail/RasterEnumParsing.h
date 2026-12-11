#pragma once

#include "engine/raster/Rasterizer.h"

#include <cstdint>
#include <stdexcept>
#include <string>

namespace engine::graph::detail {
  /// Called after a caller-supplied error handler returns; handlers are
  /// expected to throw, so reaching this is a programming error.
  [[noreturn]] inline void errorHandlerReturned() {
    throw std::logic_error("enum parse error handler returned");
  }

  // Parses the string spellings of Rasterizer enums shared by the raster pass
  // state and the render engine options. Each owner supplies its error handler
  // once, so diagnostics retain the owner's context without local forwarding
  // helpers for every enum.
  template<typename Error>
  class RasterEnumParser {
  public:
    explicit RasterEnumParser(Error error)
        : m_error(error) {
    }

    engine::raster::Rasterizer::CullMode cullMode(const std::string& value,
                                                  const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "both")
        return Rasterizer::CullMode::Both;
      if (value == "back")
        return Rasterizer::CullMode::Back;
      if (value == "front")
        return Rasterizer::CullMode::Front;
      m_error(path, "expected both, back, or front");
      errorHandlerReturned();
    }

    engine::raster::Rasterizer::TessellationQuality
    tessellationQuality(const std::string& value, const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "preview")
        return Rasterizer::TessellationQuality::Preview;
      if (value == "balanced")
        return Rasterizer::TessellationQuality::Balanced;
      if (value == "final")
        return Rasterizer::TessellationQuality::Final;
      m_error(path, "expected preview, balanced, or final");
      errorHandlerReturned();
    }

    engine::raster::Rasterizer::MSAAShadingMode msaaShadingMode(const std::string& value,
                                                                const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "per_sample")
        return Rasterizer::MSAAShadingMode::PerSample;
      if (value == "per_fragment")
        return Rasterizer::MSAAShadingMode::PerFragment;
      m_error(path, "expected per_sample or per_fragment");
      errorHandlerReturned();
    }

    engine::raster::Rasterizer::BlendFactor blendFactor(const std::string& value,
                                                        const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "zero")
        return Rasterizer::BlendFactor::Zero;
      if (value == "one")
        return Rasterizer::BlendFactor::One;
      if (value == "source_color")
        return Rasterizer::BlendFactor::SourceColor;
      if (value == "one_minus_source_color")
        return Rasterizer::BlendFactor::OneMinusSourceColor;
      if (value == "source_alpha")
        return Rasterizer::BlendFactor::SourceAlpha;
      if (value == "one_minus_source_alpha")
        return Rasterizer::BlendFactor::OneMinusSourceAlpha;
      if (value == "destination_color")
        return Rasterizer::BlendFactor::DestinationColor;
      if (value == "one_minus_destination_color")
        return Rasterizer::BlendFactor::OneMinusDestinationColor;
      if (value == "constant_color")
        return Rasterizer::BlendFactor::ConstantColor;
      if (value == "one_minus_constant_color")
        return Rasterizer::BlendFactor::OneMinusConstantColor;
      if (value == "constant_alpha")
        return Rasterizer::BlendFactor::ConstantAlpha;
      if (value == "one_minus_constant_alpha")
        return Rasterizer::BlendFactor::OneMinusConstantAlpha;
      m_error(path, "unknown blend factor");
      errorHandlerReturned();
    }

    engine::raster::Rasterizer::BlendOp blendOp(const std::string& value,
                                                const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "add")
        return Rasterizer::BlendOp::Add;
      if (value == "subtract")
        return Rasterizer::BlendOp::Subtract;
      if (value == "reverse_subtract")
        return Rasterizer::BlendOp::ReverseSubtract;
      if (value == "min")
        return Rasterizer::BlendOp::Min;
      if (value == "max")
        return Rasterizer::BlendOp::Max;
      m_error(path, "expected add, subtract, reverse_subtract, min, or max");
      errorHandlerReturned();
    }

    engine::raster::Rasterizer::AlphaFunc alphaFunc(const std::string& value,
                                                    const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "never")
        return Rasterizer::AlphaFunc::Never;
      if (value == "less")
        return Rasterizer::AlphaFunc::Less;
      if (value == "equal")
        return Rasterizer::AlphaFunc::Equal;
      if (value == "less_equal")
        return Rasterizer::AlphaFunc::LessEqual;
      if (value == "greater")
        return Rasterizer::AlphaFunc::Greater;
      if (value == "greater_equal")
        return Rasterizer::AlphaFunc::GreaterEqual;
      if (value == "not_equal")
        return Rasterizer::AlphaFunc::NotEqual;
      if (value == "always")
        return Rasterizer::AlphaFunc::Always;
      m_error(path, "unknown alpha function");
      errorHandlerReturned();
    }

    engine::raster::Rasterizer::ShadowFilterMode shadowFilterMode(const std::string& value,
                                                                  const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "pcf")
        return Rasterizer::ShadowFilterMode::PCF;
      if (value == "pcss")
        return Rasterizer::ShadowFilterMode::PCSS;
      m_error(path, "expected pcf or pcss");
      errorHandlerReturned();
    }

    std::uint8_t colorWriteMask(const std::string& value, const std::string& path) const {
      using Rasterizer = engine::raster::Rasterizer;
      if (value == "none")
        return 0;
      if (value == "all")
        return Rasterizer::ColorWriteAll;

      std::uint8_t mask = 0;
      for (const char ch : value) {
        if (ch == 'r') {
          mask |= Rasterizer::ColorWriteRed;
        } else if (ch == 'g') {
          mask |= Rasterizer::ColorWriteGreen;
        } else if (ch == 'b') {
          mask |= Rasterizer::ColorWriteBlue;
        } else {
          m_error(path, "expected r, g, b, all, or none");
        }
      }
      return mask;
    }

  private:
    Error m_error;
  };

  /// Spells the channels enabled in a color write mask as the letters r, g and
  /// b, using the caller's preferred spelling for a full mask and "none" for
  /// an empty one.
  inline std::string colorWriteMaskString(std::uint8_t mask, const char* fullMaskSpelling) {
    using Rasterizer = engine::raster::Rasterizer;
    mask &= Rasterizer::ColorWriteAll;
    if (mask == 0)
      return "none";
    if (mask == Rasterizer::ColorWriteAll)
      return fullMaskSpelling;

    std::string result;
    if (mask & Rasterizer::ColorWriteRed)
      result.push_back('r');
    if (mask & Rasterizer::ColorWriteGreen)
      result.push_back('g');
    if (mask & Rasterizer::ColorWriteBlue)
      result.push_back('b');
    return result;
  }
}
