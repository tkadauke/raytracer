#include <gtest/gtest.h>
#include "core/math/Quadric.h"

#include "test/helpers/PolynomialTestHelper.h"
#include "test/helpers/AllocationCounter.h"

namespace QuadricTest {
  template<class T>
  class QuadricTest : public ::testing::Test {};

  typedef ::testing::Types<float, double> QuadricTypes;

  TYPED_TEST_SUITE(QuadricTest, QuadricTypes);

  TYPED_TEST(QuadricTest, ShouldInitializeResult) {
    Quadric<TypeParam> quadric(0, 0, 0);
    ASSERT_TRUE(std::isnan(quadric.result()[0]));
    ASSERT_TRUE(std::isnan(quadric.result()[1]));
  }

  TYPED_TEST(QuadricTest, ShouldSolveQuadricWithNoResult) {
    Quadric<TypeParam> quadric(1, 0, 1);
    ASSERT_EQ(0, quadric.solve());
  }

  TYPED_TEST(QuadricTest, ShouldSolveQuadricWithOneResult) {
    Quadric<TypeParam> quadric(1, 0, 0);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(0), quadric.sortedResult(), 0.01);
  }

  TYPED_TEST(QuadricTest, ShouldSolveQuadricWithTwoResults) {
    Quadric<TypeParam> quadric(1, 0, -1);
    ASSERT_EQ(2, quadric.solve());
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(-1, 1), quadric.sortedResult(), 0.01);
  }

  TYPED_TEST(QuadricTest, SortedResultDoesNotAllocate) {
    Quadric<TypeParam> quadric(1, -3, 2);
    testing::allocations::ScopedCounter allocations;
    auto roots = quadric.sortedResult();
    ASSERT_EQ(2ul, roots.size());
    ASSERT_EQ(0ul, allocations.count());
  }
}

TEST(QuadricRoots, NonMonicAndLinearEquations) {
  const auto linear = Quadric<double>(0, 3, 12).sortedResult();
  ASSERT_EQ(1u, linear.size());
  EXPECT_EQ(-4, linear[0]);
  const auto repeated = Quadric<double>(3, -12, 12).sortedResult();
  ASSERT_EQ(1u, repeated.size());
  EXPECT_EQ(2, repeated[0]);
  const auto distinct = Quadric<double>(3, -15, 18).sortedResult();
  ASSERT_EQ(2u, distinct.size());
  EXPECT_EQ(2, distinct[0]);
  EXPECT_EQ(3, distinct[1]);
}
