#pragma once

#include "core/geometry/Mesh.h"
#include "render/primitives/Composite.h"

#include <memory>

namespace render::detail {
  template<class Triangle>
  void buildMeshTriangles(const Mesh* mesh, Composite* composite,
                          const std::shared_ptr<Material>& material) {
    for (const auto& triangle : *mesh) {
      auto primitive = std::make_shared<Triangle>(mesh, triangle[0], triangle[1], triangle[2]);
      primitive->setMaterial(material);
      composite->add(primitive);
    }
  }
}
