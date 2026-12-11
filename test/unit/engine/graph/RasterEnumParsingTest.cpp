#include "engine/graph/detail/RasterEnumParsing.h"

#include <gtest/gtest.h>

#include <stdexcept>

using engine::raster::Rasterizer;
namespace parsing = engine::graph::detail;

namespace {
  [[noreturn]] void failWith(const std::string& path, const std::string& message) {
    throw std::runtime_error(path + ": " + message);
  }

  const parsing::RasterEnumParser parser(failWith);
}

TEST(RasterEnumParsing, ParsesKnownSpellings) {
  EXPECT_EQ(Rasterizer::CullMode::Front, parser.cullMode("front", "p"));
  EXPECT_EQ(Rasterizer::TessellationQuality::Balanced, parser.tessellationQuality("balanced", "p"));
  EXPECT_EQ(Rasterizer::MSAAShadingMode::PerFragment, parser.msaaShadingMode("per_fragment", "p"));
  EXPECT_EQ(Rasterizer::BlendFactor::OneMinusConstantAlpha,
            parser.blendFactor("one_minus_constant_alpha", "p"));
  EXPECT_EQ(Rasterizer::BlendOp::ReverseSubtract, parser.blendOp("reverse_subtract", "p"));
  EXPECT_EQ(Rasterizer::AlphaFunc::GreaterEqual, parser.alphaFunc("greater_equal", "p"));
  EXPECT_EQ(Rasterizer::ShadowFilterMode::PCSS, parser.shadowFilterMode("pcss", "p"));
}

TEST(RasterEnumParsing, ReportsUnknownSpellingsThroughCallerHandler) {
  try {
    parser.cullMode("sideways", "a.b");
    FAIL() << "expected an exception";
  } catch (const std::runtime_error& e) {
    EXPECT_STREQ("a.b: expected both, back, or front", e.what());
  }
  EXPECT_THROW(parser.blendFactor("bogus", "p"), std::runtime_error);
  EXPECT_THROW(parser.shadowFilterMode("bogus", "p"), std::runtime_error);
}

TEST(RasterEnumParsing, HandlerThatReturnsIsALogicError) {
  const auto returning = [](const std::string&, const std::string&) {};
  EXPECT_THROW(parsing::RasterEnumParser(returning).blendOp("bogus", "p"), std::logic_error);
}

TEST(RasterEnumParsing, ParsesColorWriteMasks) {
  EXPECT_EQ(0, parser.colorWriteMask("none", "p"));
  EXPECT_EQ(Rasterizer::ColorWriteAll, parser.colorWriteMask("all", "p"));
  EXPECT_EQ(Rasterizer::ColorWriteRed | Rasterizer::ColorWriteBlue,
            parser.colorWriteMask("rb", "p"));
  try {
    parser.colorWriteMask("rx", "a.b");
    FAIL() << "expected an exception";
  } catch (const std::runtime_error& e) {
    EXPECT_STREQ("a.b: expected r, g, b, all, or none", e.what());
  }
}

TEST(RasterEnumParsing, SpellsColorWriteMasksWithCallerPreferredFullMaskName) {
  EXPECT_EQ("none", parsing::colorWriteMaskString(0, "all"));
  EXPECT_EQ("all", parsing::colorWriteMaskString(Rasterizer::ColorWriteAll, "all"));
  EXPECT_EQ("rgb", parsing::colorWriteMaskString(Rasterizer::ColorWriteAll, "rgb"));
  EXPECT_EQ("rb", parsing::colorWriteMaskString(
                    Rasterizer::ColorWriteRed | Rasterizer::ColorWriteBlue, "all"));
}
