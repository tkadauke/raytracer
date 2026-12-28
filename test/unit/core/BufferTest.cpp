#include <gtest/gtest.h>
#include "core/Buffer.h"
#include "core/Color.h"

namespace BufferTest {
  template<class T>
  class BufferTest : public ::testing::Test {};

  typedef ::testing::Types<double, unsigned int, Color<float>, Color<double>> BufferTypes;

  TYPED_TEST_SUITE(BufferTest, BufferTypes);

  TYPED_TEST(BufferTest, ShouldReturnWidth) {
    Buffer<TypeParam> buffer(50, 50);
    ASSERT_EQ(50, buffer.width());
  }

  TYPED_TEST(BufferTest, ShouldReturnHeight) {
    Buffer<TypeParam> buffer(50, 50);
    ASSERT_EQ(50, buffer.height());
  }

  TYPED_TEST(BufferTest, ShouldReturnRect) {
    Buffer<TypeParam> buffer(50, 50);
    Recti rect = buffer.rect();
    ASSERT_EQ(0, rect.x());
    ASSERT_EQ(0, rect.y());
    ASSERT_EQ(50, rect.width());
    ASSERT_EQ(50, rect.height());
  }

  TYPED_TEST(BufferTest, ShouldClear) {
    Buffer<TypeParam> buffer(50, 50);
    buffer.clear();
    ASSERT_TRUE(TypeParam() == buffer[10][10]);
  }

  TEST(BufferTest, ShouldClearToValue) {
    Buffer<int> buffer(3, 2);
    buffer.clear(7);

    ASSERT_EQ(7, buffer[0][0]);
    ASSERT_EQ(7, buffer[0][2]);
    ASSERT_EQ(7, buffer[1][0]);
    ASSERT_EQ(7, buffer[1][2]);
  }

  TEST(BufferTest, ShouldClampSampleCoordinatesToEdges) {
    Buffer<int> buffer(2, 2);
    buffer[0][0] = 1;
    buffer[0][1] = 2;
    buffer[1][0] = 3;
    buffer[1][1] = 4;

    EXPECT_EQ(1, buffer.sampleClamped(-1, -2));
    EXPECT_EQ(2, buffer.sampleClamped(7, -2));
    EXPECT_EQ(3, buffer.sampleClamped(-1, 8));
    EXPECT_EQ(4, buffer.sampleClamped(7, 8));
  }

  TEST(BufferTest, ShouldSampleBilinearlyAndClampToEdges) {
    Buffer<double> buffer(2, 2);
    buffer[0][0] = 0.0;
    buffer[0][1] = 2.0;
    buffer[1][0] = 4.0;
    buffer[1][1] = 6.0;

    EXPECT_DOUBLE_EQ(3.0, buffer.sampleBilinear(0.5, 0.5));
    EXPECT_DOUBLE_EQ(2.0, buffer.sampleBilinear(3.0, -1.0));
    EXPECT_DOUBLE_EQ(5.0, buffer.sampleBilinear(0.5, 3.0));
  }

  TEST(BufferTest, ShouldConvertIntegralBilinearResultOnlyOnce) {
    Buffer<int> buffer(2, 2);
    buffer[0][0] = 0;
    buffer[0][1] = 1;
    buffer[1][0] = 1;
    buffer[1][1] = 5;

    EXPECT_EQ(1, buffer.sampleBilinear(0.2, 0.5));
  }

  template<class T>
  class ColorBufferTest : public ::testing::Test {};

  typedef ::testing::Types<Color<float>, Color<double>> ColorBufferTypes;

  TYPED_TEST_SUITE(ColorBufferTest, ColorBufferTypes);

  TYPED_TEST(ColorBufferTest, ShouldInitializeBuffer) {
    Buffer<TypeParam> buffer(50, 50);
    ASSERT_EQ(Buffer<TypeParam>::ElementType::black(), buffer[5][5]);
  }

  TYPED_TEST(ColorBufferTest, ShouldSetValueAtPixel) {
    Buffer<TypeParam> buffer(50, 50);
    buffer[10][5] = Buffer<TypeParam>::ElementType::white();
    ASSERT_EQ(Buffer<TypeParam>::ElementType::white(), buffer[10][5]);
  }

  TYPED_TEST(ColorBufferTest, ShouldGetConstValueAtPixel) {
    Buffer<TypeParam> buffer(50, 50);
    buffer[10][5] = Buffer<TypeParam>::ElementType::white();
    const Buffer<TypeParam>& constBuffer = buffer;
    ASSERT_EQ(Buffer<TypeParam>::ElementType::white(), constBuffer[10][5]);
  }
}
