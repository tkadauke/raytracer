#include <gtest/gtest.h>
#include "core/math/Quartic.h"

#include "test/helpers/PolynomialTestHelper.h"
#include "test/helpers/AllocationCounter.h"

namespace QuarticTest {
  template<class T>
  class QuarticTest : public ::testing::Test {};

  typedef ::testing::Types<float, double> QuarticTypes;

  TYPED_TEST_SUITE(QuarticTest, QuarticTypes);

  TYPED_TEST(QuarticTest, ShouldInitializeResult) {
    Quartic<TypeParam> quartic(0, 0, 0, 0, 0);
    ASSERT_TRUE(std::isnan(quartic.result()[0]));
    ASSERT_TRUE(std::isnan(quartic.result()[1]));
    ASSERT_TRUE(std::isnan(quartic.result()[2]));
    ASSERT_TRUE(std::isnan(quartic.result()[3]));
  }

  TYPED_TEST(QuarticTest, ShouldSolveQuarticWithNoResult) {
    Quartic<TypeParam> quartic(1, 0, 0, 0, 1);
    ASSERT_EQ(0, quartic.solve());
  }

  TYPED_TEST(QuarticTest, ShouldSolveQuarticWithOneResult) {
    Quartic<TypeParam> quartic(1, 0, 0, 0, 0);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(0), quartic.sortedResult(), 0.01);
  }

  TYPED_TEST(QuarticTest, ShouldSolveQuarticWithTwoResults) {
    Quartic<TypeParam> quartic(1, 0, 0, 0, -1);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(-1, 1), quartic.sortedResult(), 0.01);
  }

  TYPED_TEST(QuarticTest, ShouldSolveAnotherQuarticWithTwoResults) {
    Quartic<TypeParam> quartic(1, 0, -2, 0, 1);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(-1, 1), quartic.sortedResult(), 0.01);
  }

  TYPED_TEST(QuarticTest, ShouldSolveQuarticWithThreeResults) {
    Quartic<TypeParam> quartic(1, 0, -1, 0, 0);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(-1, 0, 1), quartic.sortedResult(),
                           0.01);
  }

  TYPED_TEST(QuarticTest, ShouldSolveAnotherQuarticWithThreeResults) {
    Quartic<TypeParam> quartic(1, 1, -3, -1, 2);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(-2, -1, 1), quartic.sortedResult(),
                           0.01);
  }

  TYPED_TEST(QuarticTest, ShouldSolveQuarticWithFourResults) {
    Quartic<TypeParam> quartic(4, 0, -5, 0, 1);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(-1, -0.5, 0.5, 1),
                           quartic.sortedResult(), 0.01);
  }

  TYPED_TEST(QuarticTest, ShouldSolveAnotherQuarticWithFourResults) {
    Quartic<TypeParam> quartic(1, -16, 86, -176, 105);
    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(1, 3, 5, 7), quartic.sortedResult(),
                           0.01);
  }

  TYPED_TEST(QuarticTest, SortedResultDoesNotAllocate) {
    Quartic<TypeParam> quartic(1, -10, 35, -50, 24);
    testing::allocations::ScopedCounter allocations;
    auto roots = quartic.sortedResult();
    ASSERT_EQ(4ul, roots.size());
    ASSERT_EQ(0ul, allocations.count());
  }

  TYPED_TEST(QuarticTest, ShouldSolveIllConditionedGrazingQuartic) {
    // This is the PolynomialBenchmark grazing-incidence case. Ferrari's
    // closed-form path used to report 0 roots for float and a spurious
    // -0.298... root for double; the stable fallback finds the two real roots.
    Quartic<TypeParam> quartic(TypeParam(1e-6), TypeParam(1), TypeParam(-2), TypeParam(1),
                               TypeParam(-1));
    ASSERT_CONTAINERS_NEAR(
      testing::makeStdVector<TypeParam>(TypeParam(-1000002), TypeParam(1.7548747)),
      quartic.stableSortedResult(), TypeParam(2));
  }

  TYPED_TEST(QuarticTest, StableSortedResultDoesNotAllocate) {
    Quartic<TypeParam> quartic(TypeParam(1e-6), TypeParam(1), TypeParam(-2), TypeParam(1),
                               TypeParam(-1));
    testing::allocations::ScopedCounter allocations;
    auto roots = quartic.stableSortedResult();
    ASSERT_EQ(2ul, roots.size());
    ASSERT_EQ(0ul, allocations.count());
  }

  TYPED_TEST(QuarticTest, ShouldSolveQuarticWithWideCoefficientScale) {
    // Wide coefficient ranges are common in grazing geometry after expansion.
    // Keeping the real-axis isolation fallback on this path preserves the
    // root count while avoiding closed-form cancellation.
    Quartic<TypeParam> quartic(TypeParam(1), TypeParam(-10000), TypeParam(-7), TypeParam(70006),
                               TypeParam(-60000));

    ASSERT_CONTAINERS_NEAR(testing::makeStdVector<TypeParam>(TypeParam(-3), TypeParam(1),
                                                             TypeParam(2), TypeParam(10000)),
                           quartic.stableSortedResult(), TypeParam(0.01));
  }
}

TEST(QuarticRoots, NonMonicWithAsymmetricRoots) {
  // 2(x + 4)(x + 2)(x - 1)(x - 4)
  const auto roots = Quartic<double>(2, 2, -36, -32, 64).sortedResult();
  ASSERT_EQ(4u, roots.size());
  EXPECT_NEAR(-4, roots[0], 1e-12);
  EXPECT_NEAR(-2, roots[1], 1e-12);
  EXPECT_NEAR(1, roots[2], 1e-12);
  EXPECT_NEAR(4, roots[3], 1e-12);
}

TEST(QuarticRoots, StableSolverSelectionIgnoresZerosAndIncludesNegligibleLeadingTerm) {
  const double epsilon = std::numeric_limits<double>::epsilon();
  EXPECT_FALSE(Quartic<double>(epsilon, epsilon, epsilon, epsilon, epsilon).shouldUseStableSolver());
  EXPECT_TRUE(Quartic<double>(8 * epsilon, 8, 0, 0, 0).shouldUseStableSolver());
  EXPECT_FALSE(Quartic<double>(2, 0, 200000, 0, 2).shouldUseStableSolver());
  EXPECT_TRUE(Quartic<double>(2, 0, 200001, 0, 2).shouldUseStableSolver());
}

TEST(QuarticRoots, StableSolverFindsRepeatedAndOuterRoots) {
  // (x - 2)^2 (x + 3) (x - 5) / 4
  const auto roots = StablePolynomial<double>::solveQuartic(0.25, -1.5, -0.75, 13, -15);
  ASSERT_EQ(3u, roots.size());
  EXPECT_NEAR(-3, roots[0], 1e-12);
  EXPECT_NEAR(2, roots[1], 1e-12);
  EXPECT_NEAR(5, roots[2], 1e-12);
}

TEST(QuarticRoots, StableToleranceScalesWithCoefficientsAndFourthPower) {
  using namespace stable_polynomial_detail;
  const double epsilon = std::numeric_limits<double>::epsilon();
  const double limit = epsilon * 4096 * 3 * 16;
  EXPECT_TRUE(nearZeroValue(-limit, 3.0, -2.0));
  EXPECT_FALSE(nearZeroValue(2 * limit, 3.0, -2.0));
  SortedResult<double, 4> roots;
  addUniqueRoot(roots, 2.0 - 2048 * epsilon);
  addUniqueRoot(roots, 2.0);
  ASSERT_EQ(1u, roots.size());
  EXPECT_EQ(2.0 - 1024 * epsilon, roots[0]);
  addUniqueRoot(roots, 0.0);
  EXPECT_EQ(2u, roots.size());
}

TEST(QuarticRoots, StableSolverHandlesSmallLeadingCoefficient) {
  const long double epsilon = std::numeric_limits<long double>::epsilon();
  const auto roots = StablePolynomial<long double>::solveQuartic(4 * epsilon, 2, 0, 2, -4);
  ASSERT_EQ(1u, roots.size());
  EXPECT_NEAR(1, roots[0], 1e-13);
}

TEST(QuarticRoots, StableSolverBoundsIncludeDistantRoots) {
  // Each lower-order coefficient sets the search radius in turn.
  for (auto coefficients :
       {std::array<double, 5>{0.125, -2, 0, 0, 0}, std::array<double, 5>{0.03125, 0, -8, 0, 0},
        std::array<double, 5>{0.00390625, 0, 0, -16, 0},
        std::array<double, 5>{0.000244140625, 0, 0, 0, -16}}) {
    const auto [a, b, c, d, e] = coefficients;
    const auto roots = Quartic<double>(a, b, c, d, e).stableSortedResult();
    ASSERT_FALSE(roots.empty());
    EXPECT_NEAR(16, roots[roots.size() - 1], 1e-12);
  }
}

TEST(QuarticRoots, StableSolverReturnsFourRootsWithoutSpuriousZero) {
  const auto roots = Quartic<double>(2, 2, -36, -32, 64).stableSortedResult();
  ASSERT_EQ(4u, roots.size());
  EXPECT_NEAR(-4, roots[0], 1e-12);
  EXPECT_NEAR(-2, roots[1], 1e-12);
  EXPECT_NEAR(1, roots[2], 1e-12);
  EXPECT_NEAR(4, roots[3], 1e-12);
}

TEST(QuarticRoots, RoundoffInResolventDoesNotDiscardRealRoots) {
  // Biquadratics have a zero radicand in Ferrari's method. Rounding the
  // resolvent root can put either radicand slightly below zero.
  const auto four = Quartic<double>(1, 0, -70, 0, 6).sortedResult();
  ASSERT_EQ(4u, four.size());
  for (double x : four)
    EXPECT_NEAR(0, (x * x - 70) * x * x + 6, 1e-10);
  const auto two = Quartic<double>(1, 0, -10, 0, -9).sortedResult();
  ASSERT_EQ(2u, two.size());
  EXPECT_NEAR(-std::sqrt(5 + std::sqrt(34.0)), two[0], 1e-12);
  EXPECT_NEAR(std::sqrt(5 + std::sqrt(34.0)), two[1], 1e-12);
}

TEST(QuarticRoots, InsertionSortStaysInsideSubrangeAndKeepsEqualKeysInOrder) {
  double values[] = {9, 2, 0.0, -0.0, 1, -1};
  stable_polynomial_detail::insertionSort(values + 1, values + 5);
  EXPECT_EQ(9, values[0]);
  EXPECT_FALSE(std::signbit(values[1]));
  EXPECT_TRUE(std::signbit(values[2]));
  EXPECT_EQ(1, values[3]);
  EXPECT_EQ(2, values[4]);
  EXPECT_EQ(-1, values[5]);
}

TEST(QuarticRoots, StableSolverDoesNotTreatUnusedBreakpointsAsZero) {
  const auto offset = 2048 * std::numeric_limits<long double>::epsilon();
  const auto roots = StablePolynomial<long double>::solveQuartic(1, 0, 0, 1, offset);
  ASSERT_EQ(2u, roots.size());
  EXPECT_LT(roots[1], 0);
  EXPECT_NEAR(-offset, roots[1], offset / 2);
}

TEST(QuarticRoots, StableSolverOnlyBisectsAdjacentBreakpoints) {
  // (x - 1)^2 (x + 1) (x - c). Revisiting the entire positive half
  // of the search interval can count the nearby simple root twice.
  const double c = 1 + 1.0 / 128;
  const auto roots = StablePolynomial<double>::solveQuartic(1, -1 - c, c - 1, c + 1, -c);
  ASSERT_EQ(3u, roots.size());
  EXPECT_NEAR(-1, roots[0], 1e-10);
  EXPECT_NEAR(1, roots[1], 1e-10);
  EXPECT_NEAR(c, roots[2], 1e-10);
}

TEST(QuarticRoots, BisectionStopsAfter128Halvings) {
  // x^4 - 2 has a root between 1 and 2. Starting at width 2^128 leaves
  // precisely that bracket after 128 steps.
  const double right = std::ldexp(1.0, 128);
  EXPECT_EQ(1.5, stable_polynomial_detail::bisectQuarticRoot(1.0, 0.0, 0.0, 0.0, -2.0,
                                                            0.0, right, -2.0));
}

TEST(QuarticRoots, ResolventIncludesBothNegativeToleranceEndpoints) {
  // For these small biquadratics the cubic solver returns z = p/6.
  // Solve z² - r = -eps(1 + z² + r) and 2z - p = -eps(1 + |2z| + |p|)
  // respectively to exercise the two inclusive clamps exactly in float.
  constexpr float eps = 16 * std::numeric_limits<float>::epsilon();
  constexpr float p = -3.0f / 512;
  constexpr float z = p / 6;
  constexpr float r = (z * z * (1 + eps) + eps) / (1 - eps);
  EXPECT_EQ(4, Quartic<float>(1, 0, p, 0, r).solve());
  constexpr float otherP = 1.5f * eps / (1 - 2 * eps);
  EXPECT_EQ(2, Quartic<float>(1, 0, otherP, 0, -0.001f).solve());
}
