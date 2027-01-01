#pragma once
#include "render/State.h"
#include "render/primitives/Primitive.h"

#include <array>
#include <string>

namespace render {
  // Grid traversal and moving transforms use each lane's own state. These
  // are native packet paths, so they do not record a scalar fallback.
  template<auto Intersect = &Primitive::intersect, typename Shape, typename Packet>
  PrimitivePacketHit<Packet> intersectHitsByLane(
    const Shape& shape, const Packet& rays, const std::array<State*, Packet::lanes>& states) {
    PrimitivePacketHit<Packet> result;
    for (std::size_t lane = 0; lane != Packet::lanes; ++lane) {
      if (!states[lane]) {
        continue;
      }
      HitPointInterval hitPoints;
      const Primitive* primitive = (shape.*Intersect)(rays.rayd(lane), hitPoints, *states[lane]);
      const HitPoint hitPoint = hitPoints.minWithPositiveDistance();
      if (primitive && !hitPoint.isUndefined()) {
        result.setHit(lane, primitive, hitPoint);
      }
    }
    return result;
  }

  inline void packetHit(State& state, const Primitive* primitive, const std::string& reason) {
    if (state.traceEvents) {
      state.hit(primitive, reason);
    } else {
      ++state.intersectionHits;
    }
  }

  inline void packetMiss(State& state, const Primitive* primitive, const std::string& reason) {
    if (state.traceEvents) {
      state.miss(primitive, reason);
    } else {
      ++state.intersectionMisses;
    }
  }
}
