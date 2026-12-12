#pragma once

#include "core/math/Matrix.h"
#include "core/math/Vector.h"
#include "core/math/Rect.h"
#include "core/InequalityOperator.h"

#include <vector>
#include <algorithm>
#include <memory>

namespace render {
  class Sampler;

  /**
    * Controls how the camera's view rectangle is sized when the
    * framebuffer's aspect ratio differs from the camera's intrinsic
    * aspect ratio.
    */
  enum class AspectMode {
    /// Fixed 8×6 world-space extents regardless of buffer shape.
    /// Geometric proportions distort when the buffer is not 4:3.
    /// Matches the pre-AspectMode rendering behavior exactly.
    Stretch,

    /// Horizontal FOV is constant (8 world units wide). Vertical FOV
    /// derived from the buffer's height/width ratio. Pixels are square;
    /// geometry is never distorted. The default for interactive widgets.
    FitWidth,

    /// Vertical FOV is constant (6 world units tall). Horizontal FOV
    /// derived from the buffer's width/height ratio. Pixels are square.
    FitHeight,

    /// Camera has an explicit intrinsic aspect ratio. The view rect is
    /// the largest sub-rectangle of the framebuffer that matches that
    /// ratio. Pixels outside the inner rect stay black (pillarbox /
    /// letterbox bars).
    FitExact,
  };

  /**
    * @brief The 2D pixel grid the camera projects rays through —
    *        plus the iteration order the renderer walks it in.
    *
    * A `ViewPlane` is two things bundled together:
    *
    *  1. A **plane in 3D space** at unit distance in front of the
    *     camera, oriented by the camera's `matrix()`. `pixelAt(x, y)`
    *     converts pixel coordinates `(0..width, 0..height)` into
    *     the 3D world-space point on that plane that the camera
    *     should fire a ray through. The renderer's primary-ray loop
    *     in `Camera::render` calls this on every iteration.
    *  2. An **iteration strategy** — `begin(rect)` returns an
    *     `Iterator` that walks the pixels in some order. The base
    *     `ViewPlane` walks row-by-row left-to-right; the various
    *     subclasses (`PointInterlacedViewPlane`,
    *     `RowInterlacedViewPlane`, `PointShuffledViewPlane`,
    *     `RowShuffledViewPlane`, `TiledViewPlane`) walk the same
    *     rect in different orders so a partial render shows useful
    *     coverage early instead of "filling top to bottom over 30
    *     seconds." That matters in interactive previews — by the
    *     time `Display::paintEvent` fires, the top-left of the
    *     image is rendered but the bottom is unstarted, vs.
    *     interlaced where you see a low-resolution version of the
    *     whole frame within a second or two.
    *
    * @htmlonly
    * <script type="text/javascript" src="figure.js"></script>
    * <script type="text/javascript" src="viewplane_iteration_order.js"></script>
    * @endhtmlonly
    *
    * The pixel `Iterator` is type-erased over the concrete
    * `IteratorBase` subclass each `ViewPlane` returns from
    * `begin()`, so the `Camera::render` loop is a single `for (it
    * = plane->begin(rect); it != plane->end(rect); ++it)` regardless
    * of which subclass is in use.
    *
    * The `pixelSize` field controls the magnification — cameras
    * with a `zoom` setting (Pinhole, Orthographic, ThinLens) push
    * `1.0 / zoom` in here so a higher zoom shrinks the per-pixel
    * delta on the view plane.
    *
    * The attached `Sampler` is what feeds the per-pixel sub-pixel
    * jitter (and, via `Sampler::stream`, any extra stochastic
    * dimensions a camera consumes — see `SampleStream`).
    *
    * @see Camera::render — the consumer of this iteration.
    * @see Sampler — supplies the sub-pixel offsets per iteration.
    */
  class ViewPlane {
  public:
    /**
      * @brief Type-erased base for the concrete iteration strategy
      *        a `ViewPlane` exposes.
      *
      * Subclasses implement `advance()` to step to the next pixel
      * in whatever order they're modelling (regular row-major,
      * interlaced, tiled, ...). The renderer doesn't see this
      * directly — it goes through the wrapping `Iterator` below.
      */
    class IteratorBase : public InequalityOperator<IteratorBase> {
    public:
      /// Begin iterator: starts at the first pixel of `rect`.
      explicit IteratorBase(const ViewPlane* plane, const Recti& rect);
      /// End iterator: positioned past the last pixel of `rect`.
      explicit IteratorBase(const ViewPlane* plane, const Recti& rect, bool end);
      virtual ~IteratorBase() {
      }

      /// @returns the 3D world-space point on the view plane for
      /// the current pixel, computed via `ViewPlane::pixelAt`.
      Vector3d current() const;

      /// Step to the next pixel in this iterator's traversal order.
      /// Subclasses implement the order they're modelling.
      virtual void advance() = 0;

      inline bool operator==(const IteratorBase& other) const {
        return m_row == other.m_row && m_column == other.m_column;
      }

      /// @returns the current absolute pixel column (rect.left() +
      /// internal offset).
      inline int column() const {
        return m_rect.left() + m_column;
      }

      /// @returns the current absolute pixel row (rect.top() +
      /// internal offset).
      inline int row() const {
        return m_rect.top() + m_row;
      }

      /// @returns the size of the current pixel block in screen
      /// pixels — interlaced strategies start with large blocks and
      /// shrink them on later passes for progressive refinement.
      /// Regular iteration always returns 1.
      inline int pixelSize() const {
        return m_pixelSize;
      }

    protected:
      const ViewPlane* m_plane;
      Recti m_rect;
      int m_column, m_row, m_pixelSize;
    };

    /// Plain row-major iterator. The default for `ViewPlane`
    /// itself; subclasses override `begin()` to swap in their own.
    class RegularIterator : public IteratorBase {
    public:
      explicit RegularIterator(const ViewPlane* plane, const Recti& rect);
      explicit RegularIterator(const ViewPlane* plane, const Recti& rect, bool);

      virtual void advance();
    };

    /**
      * @brief Type-erased iterator wrapper the renderer actually
      *        consumes. Owns the `IteratorBase*` it's constructed
      *        with — `delete`s on destruction.
      *
      * The wrapper allows `Camera::render` to write a single
      * `for (it = plane->begin(rect); it != plane->end(rect); ++it)`
      * loop regardless of which `ViewPlane` subclass produced the
      * begin iterator.
      */
    class Iterator : public InequalityOperator<Iterator> {
    public:
      inline explicit Iterator(IteratorBase* iteratorImpl) {
        m_iteratorImpl = iteratorImpl;
      }

      inline ~Iterator() {
        delete m_iteratorImpl;
      }

      /// @returns the 3D point for the current pixel.
      inline Vector3d operator*() const {
        return m_iteratorImpl->current();
      }

      /// @returns the current pixel coordinates as `(column, row)`.
      /// Used by `Camera::render` to combine with sub-pixel jitter.
      inline Vector2d pixel() const {
        return Vector2d(column(), row());
      }

      inline virtual Iterator& operator++() {
        m_iteratorImpl->advance();
        return *this;
      }

      inline bool operator==(const Iterator& other) const {
        return *m_iteratorImpl == *(other.m_iteratorImpl);
      }

      inline int column() const {
        return m_iteratorImpl->column();
      }

      inline int row() const {
        return m_iteratorImpl->row();
      }

      inline int pixelSize() const {
        return m_iteratorImpl->pixelSize();
      }

      Recti footprintWithin(const Recti& bounds) const;

    protected:
      IteratorBase* m_iteratorImpl;
    };

    /// Default-constructs an empty plane. `setup()` must be called
    /// before iteration.
    ViewPlane();

    /// Construct with the camera matrix and pixel-rect already
    /// known. Equivalent to default-construct + `setup`.
    explicit ViewPlane(const Matrix4d& matrix, const Recti& window);

    virtual ~ViewPlane();

    /// Clone the view plane for an isolated render job. The sampler is
    /// shared because samplers are read-only after setup, while traversal
    /// state and setup vectors stay private to the clone.
    virtual std::shared_ptr<ViewPlane> clone() const;

    /**
      * Re-orient the plane in front of a new camera position /
      * target and resize for a new window. Called by the
      * `Raytracer` before each render so the plane stays in sync
      * with camera and buffer changes. Recomputes the cached
      * `topLeft` / `right` / `down` basis vectors via
      * `setupVectors`.
      */
    inline void setup(const Matrix4d& matrix, const Recti& window) {
      m_matrix = matrix;
      m_window = window;
      setupVectors();
    }

    /// @returns the pixel-rect width.
    inline int width() const {
      return m_window.width();
    }

    /// @returns the pixel-rect height.
    inline int height() const {
      return m_window.height();
    }

    /// @returns the full pixel window used by the most recent setup call.
    inline const Recti& window() const {
      return m_window;
    }

    /**
      * Convert homogeneous clip coordinates into framebuffer pixel
      * coordinates without validating the clip vector. Intended for
      * engines that have already proven the point is projectable.
      */
    inline Vector3d screenFromClipUnchecked(const Vector4d& clip) const {
      const double invW = 1.0 / clip.w();
      const double ndcX = clip.x() * invW;
      const double ndcY = clip.y() * invW;
      return Vector3d(m_window.left() + (ndcX + 1.0) * width() / 2.0,
                      m_window.top() + (ndcY + 1.0) * height() / 2.0, clip.z());
    }

    /**
      * Convert homogeneous clip coordinates into framebuffer pixel
      * coordinates, returning `Vector3d::undefined` when the
      * perspective divide would be invalid.
      */
    inline Vector3d screenFromClip(const Vector4d& clip) const {
      if (clip.isUndefined() || clip.w() <= 0.0)
        return Vector3d::undefined;
      return screenFromClipUnchecked(clip);
    }

    /**
      * @returns an iterator over `rect` in this plane's traversal
      * order. The base implementation returns a `RegularIterator`;
      * interlaced / shuffled / tiled subclasses override.
      *
      * `rect` is in window-relative coordinates and may be a strict
      * subset of the full plane — the renderer subdivides the image
      * into tiles and asks each worker thread for its own iterator
      * over its tile.
      */
    virtual Iterator begin(const Recti& rect) const;

    /**
      * @returns an iterator over `rect` in one-pixel row-major order, ignoring
      * any progressive/interlaced traversal strategy a subclass normally uses.
      *
      * Accumulation renderers use this when every pixel needs exactly one
      * sample slot. Display renderers can keep using `begin()` when they want
      * coarse-to-fine footprint publishing.
      */
    Iterator pixelBegin(const Recti& rect) const;

    /// @returns the past-the-end iterator for `rect`.
    inline Iterator end(const Recti& rect) const {
      return Iterator(new RegularIterator(this, rect, true));
    }

    /// World-space corner used by `pixelAt` as the origin of the
    /// pixel grid. Derived from the camera matrix in `setupVectors`.
    inline const Vector3d& topLeft() const {
      return m_topLeft;
    }

    /// World-space "+x" basis vector — one screen pixel rightward.
    inline const Vector3d& right() const {
      return m_right;
    }

    /// World-space "+y" basis vector — one screen pixel downward.
    inline const Vector3d& down() const {
      return m_down;
    }

    /// @returns the per-pixel scale factor, set by zoomed cameras.
    inline double pixelSize() const {
      return m_pixelSize;
    }

    /// Sets the per-pixel scale factor — typically `1.0 / zoom` for
    /// zoomed cameras. Larger values render a wider field of view.
    inline void setPixelSize(double pixelSize) {
      m_pixelSize = pixelSize;
      setupScaledVectors();
    }

    /**
      * @returns the world-space 3D point on the plane for pixel
      * `(x, y)`. Pixel coordinates are window-relative; non-integer
      * inputs are valid (and used by the sub-pixel jitter path,
      * which adds `[0, 1)` offsets to the integer pixel coords).
      *
      * `pixelSize` scales the view plane around the camera position
      * (`m_matrix.translationVector()`), not around world origin.
      * Scaling around world origin — what an earlier version did —
      * made the camera's effective FOV depend on its absolute world
      * position, so two cameras with identical intrinsics in
      * different scenes saw the world differently. Scaling around
      * the camera makes pixelSize a pure FOV knob: smaller pixelSize
      * = narrower FOV (zoomed in) regardless of where the camera
      * sits.
      */
    inline Vector3d pixelAt(double x, double y) const {
      return m_scaledTopLeft + m_scaledRight * x + m_scaledDown * y;
    }

    /**
      * Convert a point on the camera-space view plane into framebuffer
      * pixel coordinates. This is the inverse of the camera-space portion
      * of `pixelAt` and accounts for zoom and any letterbox / pillarbox
      * offset in `innerRect`.
      */
    inline Vector2d pixelForCameraPoint(const Vector2d& point) const {
      const double localX = point.x() / m_pixelSize;
      const double localY = point.y() / m_pixelSize;
      return Vector2d(m_innerRect.left() + (localX + m_hSpan / 2.0) * m_innerRect.width() / m_hSpan,
                      m_innerRect.top() +
                        (localY + m_vSpan / 2.0) * m_innerRect.height() / m_vSpan);
    }

    /**
      * Replace the active sampler. Cameras like ThinLens that need
      * a multi-sample sampler call this from their `setViewPlane`
      * override; rendercli wires the user's `--sampler` choice
      * through here.
      */
    inline void setSampler(std::shared_ptr<render::Sampler> sampler) {
      m_sampler = sampler;
    }

    /// @returns the active sampler. The shading loop pulls
    /// per-pixel sub-pixel jitter (and via `Sampler::stream` any
    /// extra stochastic dimensions cameras consume) from this.
    inline std::shared_ptr<render::Sampler> sampler() const {
      return m_sampler;
    }

    /// Sets the aspect mode used by `setupVectors()`. Changing this
    /// takes effect on the next `setup()` call.
    inline void setAspectMode(AspectMode mode) {
      m_aspectMode = mode;
    }

    /// @returns the current aspect mode.
    inline AspectMode aspectMode() const {
      return m_aspectMode;
    }

    /// Sets the intrinsic aspect ratio (width / height) used by
    /// `FitExact` mode. Values ≤ 0 default to 4:3. Ignored in other
    /// modes.
    inline void setAspectRatio(double ratio) {
      m_aspectRatio = ratio;
    }

    /// @returns the intrinsic aspect ratio used by `FitExact` mode.
    inline double aspectRatio() const {
      return m_aspectRatio;
    }

    /// @returns the pixel rectangle within the buffer that `FitExact`
    /// actually renders into. Pixels outside this rect stay at the
    /// buffer's cleared value (black bars). For other modes this is
    /// the full buffer rect.
    inline const Recti& innerRect() const {
      return m_innerRect;
    }

    /// @returns the total horizontal world-space span of the view
    /// plane (width in camera-space units). Cameras use this for
    /// their forward-projection inverses so they stay correct across
    /// all aspect modes.
    inline double hSpan() const {
      return m_hSpan;
    }

    /// @returns the total vertical world-space span of the view plane.
    inline double vSpan() const {
      return m_vSpan;
    }

  protected:
    /// Recompute `m_topLeft` / `m_right` / `m_down` after a
    /// `setup` call. Called automatically; not for direct use.
    void setupVectors();
    void setupScaledVectors();

    friend class Iterator;

    Matrix4d m_matrix;
    Recti m_window;
    Vector3d m_topLeft, m_right, m_down;
    Vector3d m_scaledTopLeft, m_scaledRight, m_scaledDown;
    float m_pixelSize;
    AspectMode m_aspectMode;
    double m_aspectRatio;
    Recti m_innerRect;
    double m_hSpan, m_vSpan;

    std::shared_ptr<render::Sampler> m_sampler;
  };
}
