#include <gtest/gtest.h>

#include "core/geometry/Mesh.h"
#include "render/primitives/MeshPrimitive.h"
#include "world/import/AdditiveManufacturingSceneImporter.h"
#include "world/objects/CompiledPrimitive.h"
#include "world/objects/Group.h"
#include "world/objects/Scene.h"

#include <memory>

namespace AdditiveManufacturingSceneImporterTest {

  TEST(AdditiveManufacturingSceneImporter, ImportsStlThroughSharedParser) {
    world::AdditiveManufacturingSceneImporter importer;

    const auto result = importer.importFile("test/fixtures/stl/triangle_ascii.stl");

    ASSERT_TRUE(result.succeeded());
    ASSERT_NE(nullptr, result.sceneRoot());
    Group* root = nullptr;
    for (Element* child : result.sceneRoot()->childElements()) {
      if (auto* group = qobject_cast<Group*>(child)) {
        root = group;
        break;
      }
    }
    ASSERT_NE(nullptr, root);
    ASSERT_EQ(1, root->childElements().size());
    auto* compiled = qobject_cast<CompiledPrimitive*>(root->childElements().front());
    ASSERT_NE(nullptr, compiled);
    const auto primitive =
      std::dynamic_pointer_cast<render::MeshPrimitive>(compiled->toRaytracerPrimitive());
    ASSERT_NE(nullptr, primitive);
    ASSERT_NE(nullptr, primitive->mesh());
    EXPECT_EQ(1u, primitive->mesh()->faces().size());
  }

}
