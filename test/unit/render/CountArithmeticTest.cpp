#include "src/render/CountArithmetic.h"

#include <gtest/gtest.h>

#include <cstdint>
#include <limits>
#include <stdexcept>
#include <string>

namespace render::detail {
  namespace {
    template<typename Operation>
    std::string overflowMessage(Operation operation) {
      try {
        operation();
      } catch (const std::overflow_error& error) {
        return error.what();
      }
      return {};
    }
  }

  TEST(CountArithmeticTest, CheckedCountProductUsesCountDiagnostic) {
    const auto maximum = std::numeric_limits<std::uint64_t>::max();

    EXPECT_EQ("primary path count overflows",
              overflowMessage([&] { checkedCountProduct(maximum, 2, "primary path"); }));
  }

  TEST(CountArithmeticTest, CheckedByteSizeOperationsUseByteSizeDiagnostic) {
    const auto maximum = std::numeric_limits<std::uint64_t>::max();

    EXPECT_EQ("path state byte size overflows",
              overflowMessage([&] { checkedByteSizeAdd(maximum, 1, "path state"); }));
    EXPECT_EQ("path state byte size overflows",
              overflowMessage([&] { checkedByteSizeProduct(maximum, 2, "path state"); }));
  }

  TEST(CountArithmeticTest, CheckedOperationsReturnUnmodifiedArithmeticResults) {
    EXPECT_EQ(42u, checkedCountProduct(6, 7, "count"));
    EXPECT_EQ(13u, checkedByteSizeAdd(6, 7, "bytes"));
    EXPECT_EQ(42u, checkedByteSizeProduct(6, 7, "bytes"));
  }

  TEST(CountArithmeticTest, SaturatedByteSizeAcceptsRuntimeAndRecordSizes) {
    EXPECT_EQ(42u, saturatedByteSize(6, 7));
    EXPECT_EQ(6u * sizeof(std::uint32_t), saturatedByteSize<std::uint32_t>(6));
  }

  TEST(CountArithmeticTest, SaturatedByteSizeClampsOverflow) {
    const auto maximum = std::numeric_limits<std::uint64_t>::max();

    EXPECT_EQ(maximum, saturatedByteSize(maximum, 2));
    EXPECT_EQ(maximum, saturatedByteSize<std::uint32_t>(maximum));
  }

  TEST(CountArithmeticTest, ValidateShaderIndexCountAcceptsAddressableCounts) {
    EXPECT_NO_THROW(validateShaderIndexCount(0, "backend"));
    EXPECT_NO_THROW(validateShaderIndexCount(std::numeric_limits<std::uint32_t>::max(), "backend"));
  }

  TEST(CountArithmeticTest, ValidateShaderIndexCountThrowsRuntimeErrorWithLabel) {
    if constexpr (sizeof(std::size_t) > sizeof(std::uint32_t)) {
      const std::size_t tooLarge =
        static_cast<std::size_t>(std::numeric_limits<std::uint32_t>::max()) + 1;
      try {
        validateShaderIndexCount(tooLarge, "Test backend");
        FAIL() << "expected std::runtime_error";
      } catch (const std::runtime_error& error) {
        EXPECT_STREQ("Test backend retained path count exceeds shader index range", error.what());
      }
    }
  }
}
