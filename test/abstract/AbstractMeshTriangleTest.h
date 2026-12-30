#ifndef ABSTRACT_MESH_TRIANGLE_TEST_H
#define ABSTRACT_MESH_TRIANGLE_TEST_H

#include "core/geometry/Mesh.h"
#include "core/math/Ray.h"
#include "core/math/RayPacket.h"
#include "core/math/HitPointInterval.h"
#include "render/State.h"
#include "render/primitives/Composite.h"
#include "test/helpers/PrimitiveTestHelper.h"
#include "test/helpers/VectorTestHelper.h"

namespace testing {
  using namespace render;
  using test::helpers::PacketStates4;

  template<class MT>
  struct AbstractMeshTriangleTest : public ::testing::Test {
    inline void SetUp() {
      mesh.addVertex(Vector3d(-1, -1, 0), Vector3d(0, 0, 1), Vector2d(0, 0));
      mesh.addVertex(Vector3d(-1, 1, 0), Vector3d(0, 0, 1), Vector2d(0, 1));
      mesh.addVertex(Vector3d(1, -1, 0), Vector3d(0, 0, 1), Vector2d(1, 0));
    }

    Mesh mesh;
  };

  TYPED_TEST_SUITE_P(AbstractMeshTriangleTest);

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldInitializeWithValues) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldBuildFromMesh) {
    this->mesh.addFace({0, 1, 2});
    Composite composite;
    TypeParam::build(&this->mesh, &composite, nullptr);
    ASSERT_EQ(1u, composite.primitives().size());
    const auto& triangle = composite.primitives().front();
    ASSERT_NE(nullptr, dynamic_cast<const TypeParam*>(triangle.get()));

    State state;
    HitPointInterval hits;
    const Rayd ray(Vector3d(-0.5, 0, -1), Vector3d(0, 0, 1));
    ASSERT_EQ(triangle.get(), triangle->intersect(ray, hits, state));
    EXPECT_EQ(Vector2d(0.25, 0.5), hits.min().uv());
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldIntersectWithRay) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    Rayd ray(Vector3d(0, 0, -1), Vector3d(0, 0, 1));

    State state;
    HitPointInterval hitPoints;
    auto primitive = triangle.intersect(ray, hitPoints, state);
    ASSERT_EQ(primitive, &triangle);
    ASSERT_EQ(Vector3d(0, 0, 0), hitPoints.min().point());
    ASSERT_EQ(Vector3d(0, 0, 1), hitPoints.min().normal());
    ASSERT_EQ(1, hitPoints.min().distance());
    ASSERT_EQ(1, state.intersectionHits);
    ASSERT_EQ(0, state.intersectionMisses);
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldNotIntersectWithMissingRay) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    Rayd ray(Vector3d(0, 4, -1), Vector3d(0, 0, 1));

    State state;
    HitPointInterval hitPoints;
    auto primitive = triangle.intersect(ray, hitPoints, state);

    ASSERT_EQ(0, primitive);
    ASSERT_TRUE(hitPoints.min().isUndefined());
    ASSERT_EQ(0, state.intersectionHits);
    ASSERT_EQ(1, state.intersectionMisses);
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldNotIntersectIfPointIsBehindRayOrigin) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    Rayd ray(Vector3d(0, 0, -1), Vector3d(0, 0, -1));

    State state;
    HitPointInterval hitPoints;
    auto primitive = triangle.intersect(ray, hitPoints, state);

    ASSERT_EQ(0, primitive);
    ASSERT_TRUE(hitPoints.min().isUndefined());
    ASSERT_EQ(0, state.intersectionHits);
    ASSERT_EQ(1, state.intersectionMisses);
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldIntersectRay4PacketLikeScalarRays) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    const std::array<Rayf, 4> rayArray{Rayf(Vector3f(0, 0, -1), Vector3f(0, 0, 1)),
                                       Rayf(Vector3f(0, 4, -1), Vector3f(0, 0, 1)),
                                       Rayf(Vector3f(0, 0, -1), Vector3f(0, 0, -1)),
                                       Rayf(Vector3f(-0.5f, -0.5f, -1), Vector3f(0, 0, 1))};

    State packetState;
    const auto result = triangle.intersectPacket(Ray4(rayArray), packetState);

    for (std::size_t lane = 0; lane != Ray4::lanes; ++lane) {
      State scalarState;
      HitPointInterval hitPoints;
      const auto primitive = triangle.intersect(Rayd(rayArray[lane]), hitPoints, scalarState);
      ASSERT_EQ(primitive != nullptr, result.hit(lane)) << "lane " << lane;
      if (primitive != nullptr) {
        ASSERT_NEAR(hitPoints.min().distance(), result.tNear[lane], 1e-5) << "lane " << lane;
      }
    }
    ASSERT_EQ(2, packetState.intersectionHits);
    ASSERT_EQ(2, packetState.intersectionMisses);
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldMaterializeRay4PacketHitsLikeScalarRays) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    const std::array<Rayf, 4> rayArray{Rayf(Vector3f(0, 0, -1), Vector3f(0, 0, 1)),
                                       Rayf(Vector3f(0, 4, -1), Vector3f(0, 0, 1)),
                                       Rayf(Vector3f(0, 0, -1), Vector3f(0, 0, -1)),
                                       Rayf(Vector3f(-0.5f, -0.5f, -1), Vector3f(0, 0, 1))};

    PacketStates4 ps;
    const auto result = triangle.intersectPacketHits(Ray4(rayArray), ps.states);

    for (std::size_t lane = 0; lane != Ray4::lanes; ++lane) {
      State scalarState;
      HitPointInterval hitPoints;
      const auto primitive = triangle.intersect(Rayd(rayArray[lane]), hitPoints, scalarState);
      ASSERT_EQ(primitive != nullptr, result.hit(lane)) << "lane " << lane;
      if (primitive == nullptr) {
        continue;
      }

      const HitPoint& expected = hitPoints.min();
      const HitPoint& actual = result.hitPoint(lane);
      ASSERT_EQ(&triangle, result.primitive(lane)) << "lane " << lane;
      ASSERT_NEAR(expected.distance(), actual.distance(), 1e-5) << "lane " << lane;
      ASSERT_VECTOR_NEAR(expected.point(), actual.point(), 1e-5);
      ASSERT_VECTOR_NEAR(expected.normal(), actual.normal(), 1e-5);
      ASSERT_VECTOR_NEAR(expected.uv(), actual.uv(), 1e-5);
      ASSERT_EQ(1, ps.lanes[lane].intersectionHits) << "lane " << lane;
      ASSERT_EQ(0, ps.lanes[lane].intersectionMisses) << "lane " << lane;
    }
    ASSERT_EQ(1, ps.lanes[1].intersectionMisses);
    ASSERT_EQ(1, ps.lanes[2].intersectionMisses);
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldReturnTrueForIntersectsIfThereIsAIntersection) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    Rayd ray(Vector3d(0, 0, -1), Vector3d(0, 0, 1));

    State state;
    ASSERT_TRUE(triangle.intersects(ray, state));
  }

  TYPED_TEST_P(AbstractMeshTriangleTest, ShouldReturnFalseForIntersectsIfThereIsNoIntersection) {
    TypeParam triangle(&this->mesh, 0, 1, 2);
    Rayd ray(Vector3d(0, 0, -1), Vector3d(0, 0, -1));

    State state;
    ASSERT_FALSE(triangle.intersects(ray, state));
  }

  REGISTER_TYPED_TEST_SUITE_P(AbstractMeshTriangleTest, ShouldInitializeWithValues,
                              ShouldBuildFromMesh, ShouldIntersectWithRay,
                              ShouldNotIntersectWithMissingRay,
                              ShouldNotIntersectIfPointIsBehindRayOrigin,
                              ShouldIntersectRay4PacketLikeScalarRays,
                              ShouldMaterializeRay4PacketHitsLikeScalarRays,
                              ShouldReturnTrueForIntersectsIfThereIsAIntersection,
                              ShouldReturnFalseForIntersectsIfThereIsNoIntersection);
}

#endif
