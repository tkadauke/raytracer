#include <gtest/gtest.h>
#include "core/math/BoundingBox.h"
#include "core/math/Range.h"
#include "core/math/Ray.h"
#include "core/math/RayPacket.h"
#include "core/simd/Float4.h"

#include <limits>
#include <sstream>
#include <vector>

using namespace std;

namespace BoundingBoxTest {
  using namespace ::testing;

  template<class T>
  int packetMask(const BoundingBox<T>& bbox, const std::array<Rayf, 4>& rays) {
    return core::simd::movemask(bbox.intersects4(Ray4(rays)));
  }

  template<class T>
  void expectPacketMask(const BoundingBox<T>& bbox, const std::array<Rayf, 4>& rays,
                        int expectedMask) {
    const int actualMask = packetMask(bbox, rays);
    ASSERT_EQ(expectedMask, actualMask);
  }

  template<class T>
  class BoundingBoxTest : public ::testing::Test {};

  typedef ::testing::Types<float, double> BoundingBoxTypes;

  TYPED_TEST_SUITE(BoundingBoxTest, BoundingBoxTypes);

  TYPED_TEST(BoundingBoxTest, ShouldDefineInfiniteBoundingBox) {
    BoundingBox<TypeParam> bbox = BoundingBox<TypeParam>::infinity;
    ASSERT_EQ(Vector3<TypeParam>::minusInfinity, bbox.min());
    ASSERT_EQ(Vector3<TypeParam>::plusInfinity, bbox.max());
  }

  TYPED_TEST(BoundingBoxTest, ShouldDefineUndefinedBoundingBox) {
    ASSERT_TRUE(BoundingBox<TypeParam>::undefined.isUndefined());
  }

  TYPED_TEST(BoundingBoxTest, ShouldInitializeBoundingBoxAsInfinitelyLarge) {
    BoundingBox<TypeParam> bbox;
    ASSERT_EQ(Vector3<TypeParam>::plusInfinity, bbox.min());
    ASSERT_EQ(Vector3<TypeParam>::minusInfinity, bbox.max());
  }

  TYPED_TEST(BoundingBoxTest, ShouldInitializeWithValues) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_EQ(Vector3<TypeParam>(-1, -1, -1), bbox.min());
    ASSERT_EQ(Vector3<TypeParam>(1, 1, 1), bbox.max());
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectRay4PacketLikeScalarRays) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    const std::vector<std::array<Rayf, 4>> packets{
      std::array<Rayf, 4>{Rayf(Vector3f(0, 0, -2), Vector3f(0.1f, 0.1f, 1.0f).normalized()),
                          Rayf(Vector3f(3, 3, -2), Vector3f(0.1f, 0.1f, 1.0f).normalized()),
                          Rayf(Vector3f(0, 0, 2), Vector3f(0.1f, 0.1f, 1.0f).normalized()),
                          Rayf(Vector3f(0, 0, 0), Vector3f(1.0f, 0.2f, 0.1f).normalized())},
      std::array<Rayf, 4>{
        Rayf(Vector3f(-4, 0.25f, 0.25f), Vector3f(1.0f, 0.1f, 0.0f).normalized()),
        Rayf(Vector3f(4, 0.25f, 0.25f), Vector3f(-1.0f, 0.1f, 0.0f).normalized()),
        Rayf(Vector3f(0.25f, -4, 0.25f), Vector3f(0.1f, 1.0f, 0.1f).normalized()),
        Rayf(Vector3f(0.25f, 4, 0.25f), Vector3f(0.1f, -1.0f, 0.1f).normalized())}};

    for (const auto& rayArray : packets) {
      const int mask = packetMask(bbox, rayArray);
      for (std::size_t lane = 0; lane != Ray4::lanes; ++lane) {
        ASSERT_EQ(bbox.intersects(Rayd(rayArray[lane])), (mask & (1 << lane)) != 0)
          << "lane " << lane;
      }
    }
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectRay4PacketWithParallelAxes) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    const std::array<Rayf, 4> rayArray{
      Rayf(Vector3f(0, 0, -2), Vector3f(0, 0, 1)), Rayf(Vector3f(2, 0, -2), Vector3f(0, 0, 1)),
      Rayf(Vector3f(1, 0, -2), Vector3f(0, 0, 1)), Rayf(Vector3f(-1, 0, -2), Vector3f(0, 0, 1))};

    expectPacketMask(bbox, rayArray, 0b1101);
  }

  TYPED_TEST(BoundingBoxTest, ShouldPreserveRay4PacketNaNAndInfinityMasks) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    const float inf = std::numeric_limits<float>::infinity();
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const std::array<Rayf, 4> rayArray{
      Rayf(Vector3f(0, 0, -2), Vector3f(0, 0, 1)), Rayf(Vector3f(0, 0, -2), Vector3f(nan, 0, 1)),
      Rayf(Vector3f(0, 0, 0), Vector3f(inf, 0, 0)), Rayf(Vector3f(nan, 0, 0), Vector3f(-1, 0, 0))};

    expectPacketMask(bbox, rayArray, 0b1101);
  }

  TYPED_TEST(BoundingBoxTest, ShouldCalculateSize) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Vector3<TypeParam> expected(2, 2, 2);
    ASSERT_EQ(expected, bbox.size());
  }

  TYPED_TEST(BoundingBoxTest, ShouldCalculateCenter) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_EQ(Vector3<TypeParam>::null, bbox.center());
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnLongestAxisX) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(5, 3, 4));
    ASSERT_EQ(0, bbox.longestAxis());
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnLongestAxisY) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(3, 5, 4));
    ASSERT_EQ(1, bbox.longestAxis());
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnLongestAxisZ) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(3, 4, 5));
    ASSERT_EQ(2, bbox.longestAxis());
  }

  TYPED_TEST(BoundingBoxTest, ShouldFavorLowerIndexAxisOnTie) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(5, 5, 5));
    ASSERT_EQ(0, bbox.longestAxis());

    BoundingBox<TypeParam> yzTie(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(3, 5, 5));
    ASSERT_EQ(1, yzTie.longestAxis());
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnAxisZeroForInvalidBoundingBoxLongestAxis) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(1, 1, 1), Vector3<TypeParam>(-1, -1, -1));
    ASSERT_FALSE(bbox.isValid());
    ASSERT_EQ(0, bbox.longestAxis());
  }

  TYPED_TEST(BoundingBoxTest, ShouldCompareSameInstanceForEquality) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_TRUE(bbox == bbox);
  }

  TYPED_TEST(BoundingBoxTest, ShouldCompareDifferentInstancesForEquality) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_TRUE(bbox1 == bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldCompareDifferingInstancesForEquality) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(1, 1, 1));
    ASSERT_FALSE(bbox1 == bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldCompareSameInstancesForInequality) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_FALSE(bbox != bbox);
  }

  TYPED_TEST(BoundingBoxTest, ShouldCompareDifferentInstancesForInequality) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(1, 1, 1));
    ASSERT_TRUE(bbox1 != bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludePoint) {
    BoundingBox<TypeParam> bbox;
    bbox.include(Vector3<TypeParam>::null);
    ASSERT_EQ(bbox.min(), bbox.max());
    ASSERT_EQ(Vector3<TypeParam>::null, bbox.min());
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeMultiplePoints) {
    BoundingBox<TypeParam> bbox;
    bbox.include(Vector3<TypeParam>(-1, -1, -1));
    bbox.include(Vector3<TypeParam>(1, 1, 1));
    ASSERT_EQ(Vector3<TypeParam>(-1, -1, -1), bbox.min());
    ASSERT_EQ(Vector3<TypeParam>(1, 1, 1), bbox.max());
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeBoundingBox) {
    BoundingBox<TypeParam> bbox1;
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    bbox1.include(bbox2);

    ASSERT_EQ(bbox2, bbox1);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeBoundingBoxViaOperator) {
    BoundingBox<TypeParam> bbox1;
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    ASSERT_EQ(bbox2, bbox1 | bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeOverlappingBoundingBoxes) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(2, 2, 2));

    BoundingBox<TypeParam> expected(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(2, 2, 2));

    ASSERT_EQ(expected, bbox1 | bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeInsideBoundingBoxes) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(2, 2, 2));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    ASSERT_EQ(bbox1, bbox1 | bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeOutsideBoundingBoxes) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(-1, -1, -1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(1, 1, 1));

    BoundingBox<TypeParam> expected(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(1, 1, 1));

    ASSERT_EQ(expected, bbox1 | bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeBoundingBoxViaInPlaceOperator) {
    BoundingBox<TypeParam> bbox1;
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    bbox1 |= bbox2;

    ASSERT_EQ(bbox2, bbox1);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectInsideBoundingBoxes) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(2, 2, 2));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    ASSERT_EQ(bbox2, bbox1 & bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectOverlappingBoundingBoxes) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(2, 2, 2));

    BoundingBox<TypeParam> expected(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(1, 1, 1));

    ASSERT_EQ(expected, bbox1 & bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnUndefinedBoundingBoxForEmptyIntersection) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(-1, -1, -1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(1, 1, 1));

    ASSERT_TRUE((bbox1 & bbox2).isUndefined());
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectBoundingBoxesViaInPlaceOperator) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(2, 2, 2));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    bbox1 &= bbox2;

    ASSERT_EQ(bbox2, bbox1);
  }

  TYPED_TEST(BoundingBoxTest, ShouldBeInvalidByDefault) {
    BoundingBox<TypeParam> bbox;
    ASSERT_FALSE(bbox.isValid());
  }

  TYPED_TEST(BoundingBoxTest, ShouldBeValidIfMinIsSmallerThanMax) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_TRUE(bbox.isValid());
  }

  TYPED_TEST(BoundingBoxTest, ShouldBeInvalidIfMinIsGreaterThanMax) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(1, 1, 1), Vector3<TypeParam>(-1, -1, -1));
    ASSERT_FALSE(bbox.isValid());
  }

  TYPED_TEST(BoundingBoxTest, ShouldBeDefinedByDefault) {
    BoundingBox<TypeParam> bbox;
    ASSERT_FALSE(bbox.isUndefined());
  }

  TYPED_TEST(BoundingBoxTest, ShouldBeInfiniteByDefault) {
    BoundingBox<TypeParam> bbox;
    ASSERT_TRUE(bbox.isInfinite());
  }

  TYPED_TEST(BoundingBoxTest, ShouldNotBeInfiniteForNormalBoundingBox) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(1, 1, 1));
    ASSERT_FALSE(bbox.isInfinite());
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnTrueIfPointIsInsideBox) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_TRUE(bbox.contains(Vector3<TypeParam>(0, 0, 0)));
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnFalseIfPointIsOutsideOfBox) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    ASSERT_FALSE(bbox.contains(Vector3<TypeParam>(2, 0, 0)));
  }

  TYPED_TEST(BoundingBoxTest, ShouldGrowBoundingBox) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> expected(Vector3<TypeParam>(-2, -2, -2), Vector3<TypeParam>(2, 2, 2));

    ASSERT_EQ(expected, bbox.grownBy(Vector3d::one));
  }

  TYPED_TEST(BoundingBoxTest, ShouldMoveBoundingBox) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> expected(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(2, 2, 2));

    ASSERT_EQ(expected, bbox.movedBy(Vector3d::one));
  }

  TYPED_TEST(BoundingBoxTest, ShouldMoveBoundingBoxWithPlusOperator) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> expected(Vector3<TypeParam>(0, 0, 0), Vector3<TypeParam>(2, 2, 2));

    ASSERT_EQ(expected, bbox + Vector3d::one);
  }

  TYPED_TEST(BoundingBoxTest, ShouldComputeMinkowskiSum) {
    BoundingBox<TypeParam> bbox1(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    BoundingBox<TypeParam> bbox2(Vector3<TypeParam>(-2, -3, -1), Vector3<TypeParam>(1, 3, 2));
    BoundingBox<TypeParam> expected(Vector3<TypeParam>(-3, -4, -2), Vector3<TypeParam>(2, 4, 3));

    ASSERT_EQ(expected, bbox1 + bbox2);
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnEightVertices) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    const auto vertices = bbox.vertices();
    ASSERT_EQ(8u, vertices.size());
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnVerticesInStableCornerOrder) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -2, -3), Vector3<TypeParam>(4, 5, 6));

    const auto vertices = bbox.vertices();

    ASSERT_EQ(Vector3<TypeParam>(-1, -2, -3), vertices[0]);
    ASSERT_EQ(Vector3<TypeParam>(-1, -2, 6), vertices[1]);
    ASSERT_EQ(Vector3<TypeParam>(-1, 5, -3), vertices[2]);
    ASSERT_EQ(Vector3<TypeParam>(-1, 5, 6), vertices[3]);
    ASSERT_EQ(Vector3<TypeParam>(4, -2, -3), vertices[4]);
    ASSERT_EQ(Vector3<TypeParam>(4, -2, 6), vertices[5]);
    ASSERT_EQ(Vector3<TypeParam>(4, 5, -3), vertices[6]);
    ASSERT_EQ(Vector3<TypeParam>(4, 5, 6), vertices[7]);
  }

  TYPED_TEST(BoundingBoxTest, ShouldIncludeMinAndMaxVertices) {
    vector<Vector3<TypeParam>> vertices;
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    bbox.getVertices(vertices);
    ASSERT_EQ(bbox.min(), vertices.front());
    ASSERT_EQ(bbox.max(), vertices.back());
  }

  TYPED_TEST(BoundingBoxTest, ShouldStreamBoundingBoxToString) {
    BoundingBox<TypeParam> bbox(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));

    ostringstream str;
    str << bbox;

    ASSERT_EQ("(-1, -1, -1)-(1, 1, 1)", str.str());
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectWithRayInXDirection) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector3<TypeParam>(-2, 0, 0), Vector3<TypeParam>(1, 0, 0));

    ASSERT_TRUE(box.intersects(ray));
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectWithPrecomputedInverseDirection) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector3<TypeParam>(-2, 0, 0), Vector3<TypeParam>(1, 0, 0));
    Vector3<TypeParam> inverseDirection(TypeParam(1) / TypeParam(ray.direction().x()),
                                        TypeParam(1) / TypeParam(ray.direction().y()),
                                        TypeParam(1) / TypeParam(ray.direction().z()));

    ASSERT_TRUE(box.intersects(ray, inverseDirection));
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectWithRayInYDirection) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector3<TypeParam>(0, -2, 0), Vector3<TypeParam>(0, 1, 0));

    ASSERT_TRUE(box.intersects(ray));
  }

  TYPED_TEST(BoundingBoxTest, ShouldIntersectWithRayInZDirection) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector3<TypeParam>(0, 0, -2), Vector3<TypeParam>(0, 0, 1));

    ASSERT_TRUE(box.intersects(ray));
  }

  TYPED_TEST(BoundingBoxTest, ShouldNotIntersectWithMissingRay) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector3<TypeParam>(0, 0, -2), Vector3<TypeParam>(0, 1, 0));

    ASSERT_FALSE(box.intersects(ray));
  }

  TYPED_TEST(BoundingBoxTest, ShouldNotIntersectIfBoxIsBehindRayOrigin) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector3<TypeParam>(0, 0, 2), Vector3<TypeParam>(0, 0, 1));

    ASSERT_FALSE(box.intersects(ray));
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnIntervalForHittingRay) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector4d(-3, 0, 0, 1), Vector3d(1, 0, 0));
    ::Range<TypeParam> interval(TypeParam(0), TypeParam(0));

    ASSERT_TRUE(box.intersect(ray, interval));
    // Ray along +X from x=-3: enters at x=-1 (t=2) and exits at x=+1 (t=4)
    EXPECT_NEAR(double(interval.begin()), 2.0, 1e-5);
    EXPECT_NEAR(double(interval.end()), 4.0, 1e-5);
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnIntervalWithPrecomputedInverseDirection) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    Rayd ray(Vector4d(0, -3, 0, 1), Vector3d(0, 1, 0));
    Vector3<TypeParam> inverseDirection(TypeParam(1) / TypeParam(ray.direction().x()),
                                        TypeParam(1) / TypeParam(ray.direction().y()),
                                        TypeParam(1) / TypeParam(ray.direction().z()));
    ::Range<TypeParam> interval(TypeParam(0), TypeParam(0));

    ASSERT_TRUE(box.intersect(ray, inverseDirection, interval));
    EXPECT_NEAR(double(interval.begin()), 2.0, 1e-5);
    EXPECT_NEAR(double(interval.end()), 4.0, 1e-5);
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnIntervalForMissingRay) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    // Ray moves in +Y from outside the box's X range
    Rayd ray(Vector4d(0, 0, -2, 1), Vector3d(0, 1, 0));
    ::Range<TypeParam> interval(TypeParam(0), TypeParam(0));

    ASSERT_FALSE(box.intersect(ray, interval));
    // t_enter > t_exit confirms a miss
    EXPECT_GT(double(interval.begin()), double(interval.end()));
  }

  TYPED_TEST(BoundingBoxTest, ShouldReturnNegativeExitForBoxBehindRay) {
    BoundingBox<TypeParam> box(Vector3<TypeParam>(-1, -1, -1), Vector3<TypeParam>(1, 1, 1));
    // Ray moves in +Z from z=+2 (box is behind)
    Rayd ray(Vector4d(0, 0, 2, 1), Vector3d(0, 0, 1));
    ::Range<TypeParam> interval(TypeParam(0), TypeParam(0));

    ASSERT_FALSE(box.intersect(ray, interval));
    // t_exit is negative — the box is entirely behind the ray origin
    EXPECT_LT(double(interval.end()), 0.0);
  }
}

TEST(BoundingBoxSlabs, NonUnitDirectionsAndClosedBoundaries) {
  const BoundingBox<float> box(Vector3f(2, 3, 4), Vector3f(5, 7, 9));
  EXPECT_EQ(94, box.surfaceArea());
  auto check = [&](const Rayd& ray, bool hit, float enter, float exit) {
    Range<float> interval(0, 0);
    EXPECT_EQ(hit, box.intersects(ray));
    EXPECT_EQ(hit, box.intersect(ray, interval));
    EXPECT_FLOAT_EQ(enter, interval.begin());
    EXPECT_FLOAT_EQ(exit, interval.end());
  };
  check(Rayd(Vector3d(-2, -3, 1), Vector3d(2, 3, 2)), true, 2, 10.0f / 3);
  check(Rayd(Vector3d(9, 13, 12), Vector3d(-2, -3, -2)), true, 2, 10.0f / 3);
  check(Rayd(Vector3d(-2, 1, 3), Vector3d(2, 3, 2)), true, 2, 2);
  check(Rayd(Vector3d(5, 5, 6), Vector3d(2, 3, 2)), true, -2.0f / 3, 0);
  check(Rayd(Vector3d(-2, 2, 3), Vector3d(2, 3, 2)), false, 2, 5.0f / 3);
  const BoundingBox<double> precise(Vector3d(2, 3, 4), Vector3d(5, 7, 9));
  const Rayd outward(Vector3d(5, 5, 6), Vector3d(2, 3, 2));
  Range<double> interval(0, 0);
  EXPECT_TRUE(precise.intersects(outward));
  EXPECT_TRUE(precise.intersect(outward, interval));
}
