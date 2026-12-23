#pragma once

#include "world/objects/Element.h"
#include "world/objects/VectorNormalization.h"
#include "core/math/Number.h"
#include "core/math/Vector.h"
#include "core/math/Matrix.h"

namespace render {
  class Composite;
  class Scene;
}

struct StepPlaybackStyle;

/**
  * Represents an object with a position, size and/or orientation. This includes
  * all visible objects, and lights.
  *
  * Visible `Surface` objects convert this user-facing position / rotation /
  * scale state into a render::Instance transform. The runtime documentation on
  * render::Instance includes an interactive widget showing how those matrices
  * transform rays and normals during intersection.
  *
  * @see render::Instance
  */
class Transformable : public Element {
  Q_OBJECT
  Q_PROPERTY(Vector3d position READ position WRITE setPosition)
  Q_PROPERTY(Vector3d rotation READ rotation WRITE setRotation)
  Q_PROPERTY(Vector3d scale READ scale WRITE setScale)

public:
  /**
    * Default constructor.
    */
  explicit Transformable(Element* parent = nullptr);

  /**
    * @returns the object's position vector.
    */
  inline const Vector3d& position() const {
    return m_position;
  }

  /**
    * Sets the object's position.
    * 
    * <table><tr>
    * <td>@image html transformable_position_1.png "Position 1"</td>
    * <td>@image html transformable_position_2.png "Position 2"</td>
    * <td>@image html transformable_position_3.png "Position 3"</td>
    * <td>@image html transformable_position_4.png "Position 4"</td>
    * <td>@image html transformable_position_5.png "Position 5"</td>
    * </tr></table>
    */
  inline void setPosition(const Vector3d& position) {
    m_position = position;
  }

  /**
    * @returns the object's rotation vector, containing the three Euler angles,
    * which describe this object's orientation. The Euler angles are in radians.
    */
  inline const Vector3d& rotation() const {
    return m_rotation;
  }

  /**
    * Sets the object's rotation vector, which is a vector of Euler angles in
    * radians.
    * 
    * <table><tr>
    * <td>@image html transformable_rotation_1.png "Rotation 1"</td>
    * <td>@image html transformable_rotation_2.png "Rotation 2"</td>
    * <td>@image html transformable_rotation_3.png "Rotation 3"</td>
    * <td>@image html transformable_rotation_4.png "Rotation 4"</td>
    * <td>@image html transformable_rotation_5.png "Rotation 5"</td>
    * </tr></table>
    */
  inline void setRotation(const Vector3d& rotation) {
    m_rotation = rotation;
  }

  /**
    * @returns the object's scale vector, containing the scale factors along the
    * x, y, and z axes.
    */
  inline const Vector3d& scale() const {
    return m_scale;
  }

  /**
    * Sets the scale vector for the x, y, and z axes.
    * 
    * <table><tr>
    * <td>@image html transformable_scale_1.png "Scale 1"</td>
    * <td>@image html transformable_scale_2.png "Scale 2"</td>
    * <td>@image html transformable_scale_3.png "Scale 3"</td>
    * <td>@image html transformable_scale_4.png "Scale 4"</td>
    * <td>@image html transformable_scale_5.png "Scale 5"</td>
    * </tr></table>
    */
  inline void setScale(const Vector3d& scale) {
    m_scale = world_objects::detail::absoluteComponentsAtLeast(scale, 0.000001);
  }

  /**
    * Extracts the position, rotation and scale vectors from matrix.
    */
  void setMatrix(const Matrix4d& matrix);

  /**
    * @returns the local transformation matrix from the position, rotation, and
    * scale vectors.
    */
  Matrix4d localTransform() const;

  /**
    * @returns the global transformation matrix by recursively multiplying the
    * local transformation matrix with this object's parent's global
    * transformation matrix. Effectively, the result is the transformation in
    * world coordinate space.
    */
  Matrix4d globalTransform() const;

  bool canHaveChild(Element* child) const override;

  /**
    * Moves the object by vector. If global is true, the object is moved
    * relative to world coordinates. If it is false, it is moved relative to
    * local coordinates.
    */
  void moveBy(const Vector3d& vector, bool global = false);

protected:
  /**
    * @returns true if child is a Surface, Light or Group, i.e. one of the
    * element kinds that grouping containers (Group, Surface) accept.
    */
  bool canContainSceneObject(const Element* child) const;

  void leaveParent() override;
  void joinParent() override;

  /**
    * Converts each child Surface/Group into a runtime primitive and adds it
    * to @p composite, and registers each visible child Light with @p scene.
    * Shared by Surface::toRaytracer and Group::toRaytracer.
    */
  void addChildPrimitivesTo(render::Composite& composite, render::Scene* scene,
                            const StepPlaybackStyle& style) const;

private:
  Vector3d m_position;
  Vector3d m_rotation;
  Vector3d m_scale;
};
