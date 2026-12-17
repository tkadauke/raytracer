#include <gtest/gtest.h>

#include "core/geometry/Mesh.h"
#include "render/primitives/MeshPrimitive.h"
#include "test/helpers/TempTree.h"
#include "world/import/AdditiveManufacturingSceneImporter.h"
#include "world/objects/CompiledPrimitive.h"
#include "world/objects/Scene.h"

#include <memory>

namespace AdditiveManufacturingSceneImporterTest {
  std::shared_ptr<render::MeshPrimitive> importedMesh(const world::ImportResult& result) {
    const auto findMesh = [](const auto& self, Element* element)
      -> std::shared_ptr<render::MeshPrimitive> {
      if (auto* compiled = dynamic_cast<CompiledPrimitive*>(element)) {
        if (auto mesh =
              std::dynamic_pointer_cast<render::MeshPrimitive>(compiled->toRaytracerPrimitive()))
          return mesh;
      }
      for (Element* child : element->childElements()) {
        if (auto mesh = self(self, child))
          return mesh;
      }
      return nullptr;
    };
    return result.sceneRoot() ? findMesh(findMesh, result.sceneRoot()) : nullptr;
  }

  TEST(AdditiveManufacturingSceneImporter, ImportsAsciiStlThroughSharedParser) {
    world::AdditiveManufacturingSceneImporter importer;

    const auto result = importer.importFile("test/fixtures/additive/wedge.stl");

    ASSERT_TRUE(result.succeeded());
    const auto primitive = importedMesh(result);
    ASSERT_NE(nullptr, primitive);
    ASSERT_NE(nullptr, primitive->mesh());
    EXPECT_EQ(2u, primitive->mesh()->faces().size());
    EXPECT_EQ(Vector3d(12, 0, 0), primitive->mesh()->vertices()[1].point);
  }

  TEST(AdditiveManufacturingSceneImporter, ImportsBinaryStlThroughSharedParser) {
    world::AdditiveManufacturingSceneImporter importer;

    const auto result = importer.importFile("test/fixtures/stl/triangle_binary.stl");

    ASSERT_TRUE(result.succeeded());
    const auto primitive = importedMesh(result);
    ASSERT_NE(nullptr, primitive);
    ASSERT_NE(nullptr, primitive->mesh());
    EXPECT_EQ(2u, primitive->mesh()->faces().size());
  }

  TEST(AdditiveManufacturingSceneImporter, RejectsAsciiStlWithoutTriangles) {
    test::TempTree tree("additive-empty-ascii-stl-");
    const auto path = tree.write("empty.stl", "solid empty\nendsolid empty\n");
    world::AdditiveManufacturingSceneImporter importer;

    const auto result = importer.importFile(QString::fromStdString(path.string()));

    ASSERT_TRUE(result.failed());
    ASSERT_EQ(1u, result.diagnostics().size());
    EXPECT_TRUE(result.diagnostics().front().message.contains("ASCII STL did not contain any facets"));
  }

  TEST(AdditiveManufacturingSceneImporter, RejectsBinaryStlWithoutTriangles) {
    test::TempTree tree("additive-empty-binary-stl-");
    const auto path = tree.write("empty.stl", std::string(84, '\0'));
    world::AdditiveManufacturingSceneImporter importer;

    const auto result = importer.importFile(QString::fromStdString(path.string()));

    ASSERT_TRUE(result.failed());
    ASSERT_EQ(1u, result.diagnostics().size());
    EXPECT_TRUE(
      result.diagnostics().front().message.contains("binary STL did not contain any triangles"));
  }
}
