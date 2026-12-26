#include "src/render/SampleColorBuffer.h"

#include <gtest/gtest.h>

namespace render::detail {
  TEST(SampleColorBuffer, ResizeInitializesNewSamplesToBlack) {
    SampleColorBuffer buffer;

    buffer.resize(2);

    EXPECT_EQ(2u, buffer.size());
    EXPECT_EQ(Colord::black(), buffer[0]);
    EXPECT_EQ(Colord::black(), buffer[1]);
  }

  TEST(SampleColorBuffer, ExposesIndexedColorsThroughConstView) {
    SampleColorBuffer buffer;
    buffer.resize(1);
    buffer[0] = Colord::red();

    const SampleColorBuffer& constBuffer = buffer;

    EXPECT_EQ(Colord::red(), constBuffer[0]);
    EXPECT_EQ(Colord::red(), constBuffer.colors()[0]);
  }

  TEST(SampleColorBuffer, ReleasesOwnedColors) {
    SampleColorBuffer buffer;
    buffer.resize(2);
    buffer[0] = Colord::red();
    buffer[1] = Colord::green();

    const std::vector<Colord> colors = buffer.release();

    EXPECT_EQ((std::vector<Colord>{Colord::red(), Colord::green()}), colors);
  }
}
