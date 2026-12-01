#include <gtest/gtest.h>
#include "core/math/SmallVector.h"

namespace SmallVectorTest {
  using Vec = SmallVector<int, 2>;

  // Pins the memcpy byte count in the copy constructor: a heap-spilled vector
  // must copy all of its elements, not size / sizeof(T) of them.
  TEST(SmallVector, ShouldCopyHeapSpilledContents) {
    Vec v;
    for (int i = 0; i < 5; ++i)
      v.push_back(i * 10 + 1);

    Vec copy(v);
    ASSERT_EQ(5u, copy.size());
    for (int i = 0; i < 5; ++i)
      EXPECT_EQ(i * 10 + 1, copy.begin()[i]);
  }

  // Pins the `m_size >= m_heapCap` growth condition: pushing many elements
  // past the first heap capacity must keep every element intact.
  TEST(SmallVector, ShouldKeepAllElementsAcrossHeapGrowth) {
    Vec v;
    for (int i = 0; i < 100; ++i)
      v.push_back(i);

    ASSERT_EQ(100u, v.size());
    for (int i = 0; i < 100; ++i)
      EXPECT_EQ(i, v.begin()[i]);
  }
}
