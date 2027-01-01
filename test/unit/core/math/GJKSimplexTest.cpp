#include <gtest/gtest.h>
#include "core/math/GJKSimplex.h"

TEST(GJKSimplex, ClosestPointAndWitnessesThroughTetrahedron) {
  GJKSimplex simplex;
  EXPECT_TRUE(simplex.isEmpty());
  const Vector3d offset(4, -2, 5);
  const Vector3d points[] = {{2, 0, 0}, {0, 3, 0}, {0, 0, 6}, {-1, -2, -3}};
  const Vector3d expected[] = {
    {2, 0, 0}, {18.0 / 13, 12.0 / 13, 0}, {9.0 / 7, 6.0 / 7, 3.0 / 7}, {0, 0, 0}};
  for (int i = 0; i < 4; ++i) {
    simplex.addPoint(points[i], points[i] + offset, offset);
    Vector3d closest, a, b;
    ASSERT_TRUE(simplex.computeClosestPoint(closest));
    EXPECT_FALSE(simplex.isEmpty());
    EXPECT_TRUE(simplex.isPointInGJKSimplex(points[i]));
    simplex.computeClosestPointsOfAandB(a, b);
    EXPECT_NEAR(0, (closest - expected[i]).length(), 1e-13);
    EXPECT_NEAR(0, (a - b - expected[i]).length(), 1e-13);
    EXPECT_NEAR(0, (b - offset).length(), 1e-13);
  }
  EXPECT_TRUE(simplex.isFull());
}

TEST(GJKSimplex, OriginOnFaceDoesNotRequireFourthVertex) {
  GJKSimplex simplex;
  Vector3d closest;
  for (const Vector3d& point :
       {Vector3d(0, 0, 2), Vector3d(1, 0, 0), Vector3d(0, 1, 0), Vector3d(-1, -1, 0)}) {
    simplex.addPoint(point, point, Vector3d::zero);
    ASSERT_TRUE(simplex.computeClosestPoint(closest));
  }
  EXPECT_FALSE(simplex.isFull());
  EXPECT_EQ(Vector3d::zero, closest);
}

TEST(GJKSimplex, ObliqueTetrahedronEnclosesOrigin) {
  GJKSimplex simplex;
  Vector3d closest;
  for (const Vector3d& point :
       {Vector3d(3, 1, -1), Vector3d(-1, 2, 1), Vector3d(1, -2, 4), Vector3d(-3, -1, -4)}) {
    simplex.addPoint(point, point, Vector3d::zero);
    ASSERT_TRUE(simplex.computeClosestPoint(closest));
  }
  EXPECT_TRUE(simplex.isFull());
  EXPECT_NEAR(0, closest.length(), 1e-13);
}
