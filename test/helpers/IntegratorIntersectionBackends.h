#pragma once

#include "render/WavefrontIntersectionBackend.h"

#include <cstddef>
#include <cstdint>
#include <memory>
#include <utility>
#include <vector>

namespace test::helpers {
  class CountingIntersectionBackend : public render::WavefrontIntersectionBackend {
  public:
    const char* name() const override {
      return "counting_cpu";
    }

    const render::Primitive*
    intersectClosest(const render::Scene& scene, const Rayd& ray, HitPointInterval& hitPoints,
                     render::State& state,
                     render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++scalarQueries;
      return render::CpuWavefrontIntersectionBackend::instance().intersectClosest(
        scene, ray, hitPoints, state, timing);
    }

    bool intersectAny(const render::Scene& scene, const Rayd& ray, double maxDistance,
                      render::State& state,
                      render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++anyQueries;
      anyMaxDistances.push_back(maxDistance);
      return render::CpuWavefrontIntersectionBackend::instance().intersectAny(
        scene, ray, maxDistance, state, timing);
    }

    render::WavefrontOcclusionFlags
    intersectAnyBatch(const render::Scene& scene,
                      const std::vector<render::WavefrontAnyHitQuery>& queries,
                      render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++anyBatchQueries;
      anyBatchSizes.push_back(queries.size());
      return render::WavefrontIntersectionBackend::intersectAnyBatch(scene, queries, timing);
    }

    bool prefersClosestHitBatch(std::uint64_t submittedRays) const override {
      return preferClosestHitBatch && submittedRays > 1;
    }

    bool prefersAnyHitBatch(std::uint64_t submittedRays) const override {
      return preferAnyHitBatch && submittedRays > 0;
    }

    std::vector<render::WavefrontClosestHitResult> intersectClosestBatch(
      const render::Scene& scene, const std::vector<render::WavefrontClosestHitQuery>& queries,
      render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++closestHitBatchQueries;
      closestHitBatchSizes.push_back(queries.size());
      return render::WavefrontIntersectionBackend::intersectClosestBatch(scene, queries, timing);
    }

    render::WavefrontOcclusionFlags intersectAnyFrontier(
      const render::Scene& scene, const render::WavefrontAnyHitFrontier& frontier,
      render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++anyHitFrontierQueries;
      anyHitFrontierQuerySizes.push_back(frontier.rayCount());
      return render::WavefrontIntersectionBackend::intersectAnyFrontier(scene, frontier, timing);
    }

    render::WavefrontDirectLightVisibilityBatchResult resolveDirectLightVisibilityBatch(
      const render::Scene& scene,
      std::vector<render::WavefrontAnyHitQuery> queries) const override {
      ++directLightVisibilityBatches;
      directLightVisibilityBatchSizes.push_back(queries.size());
      return render::WavefrontIntersectionBackend::resolveDirectLightVisibilityBatch(
        scene, std::move(queries));
    }

    render::PrimitivePacketHit4 intersectPacketClosest(
      const render::Scene& scene, const Ray4& rays, const render::PrimitivePacketState4& states,
      render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++packet4Queries;
      return render::CpuWavefrontIntersectionBackend::instance().intersectPacketClosest(
        scene, rays, states, timing);
    }

    render::PrimitivePacketHit8 intersectPacketClosest(
      const render::Scene& scene, const Ray8& rays, const render::PrimitivePacketState8& states,
      render::WavefrontIntersectionQueryTiming* timing = nullptr) const override {
      ++packet8Queries;
      return render::CpuWavefrontIntersectionBackend::instance().intersectPacketClosest(
        scene, rays, states, timing);
    }

    std::unique_ptr<render::WavefrontClosestHitFrontier>
    createClosestHitFrontier(std::vector<render::WavefrontClosestHitQuery> queries) const override {
      ++closestHitFrontiers;
      closestHitFrontierSizes.push_back(queries.size());
      return render::WavefrontIntersectionBackend::createClosestHitFrontier(std::move(queries));
    }

    std::unique_ptr<render::WavefrontAnyHitFrontier>
    createAnyHitFrontier(std::vector<render::WavefrontAnyHitQuery> queries) const override {
      ++anyHitFrontiers;
      anyHitFrontierSizes.push_back(queries.size());
      return render::WavefrontIntersectionBackend::createAnyHitFrontier(std::move(queries));
    }

    mutable int closestHitFrontiers{0};
    mutable std::vector<std::size_t> closestHitFrontierSizes;
    mutable int anyHitFrontiers{0};
    mutable std::vector<std::size_t> anyHitFrontierSizes;
    mutable int scalarQueries{0};
    mutable int closestHitBatchQueries{0};
    mutable std::vector<std::size_t> closestHitBatchSizes;
    mutable int anyHitFrontierQueries{0};
    mutable std::vector<std::uint64_t> anyHitFrontierQuerySizes;
    mutable int directLightVisibilityBatches{0};
    mutable std::vector<std::size_t> directLightVisibilityBatchSizes;
    mutable int packet4Queries{0};
    mutable int packet8Queries{0};
    mutable int anyQueries{0};
    mutable int anyBatchQueries{0};
    mutable std::vector<double> anyMaxDistances;
    mutable std::vector<std::size_t> anyBatchSizes;
    bool preferClosestHitBatch{false};
    bool preferAnyHitBatch{false};
  };

  class ShortClosestHitFrontierBackend final : public CountingIntersectionBackend {
  public:
    ShortClosestHitFrontierBackend() {
      preferClosestHitBatch = true;
    }

    std::vector<render::WavefrontClosestHitResult>
    intersectClosestFrontier(const render::Scene&,
                             const render::WavefrontClosestHitFrontier& frontier,
                             render::WavefrontIntersectionQueryTiming* = nullptr) const override {
      requestedRayCounts.push_back(frontier.rayCount());
      if (frontier.rayCount() == 0) {
        return {};
      }
      return std::vector<render::WavefrontClosestHitResult>(
        static_cast<std::size_t>(frontier.rayCount() - 1));
    }

    mutable std::vector<std::uint64_t> requestedRayCounts;
  };

  class NullClosestHitFrontierBackend final : public CountingIntersectionBackend {
  public:
    NullClosestHitFrontierBackend() {
      preferClosestHitBatch = true;
    }

    std::unique_ptr<render::WavefrontClosestHitFrontier>
    createClosestHitFrontier(std::vector<render::WavefrontClosestHitQuery> queries) const override {
      requestedRayCounts.push_back(queries.size());
      return nullptr;
    }

    mutable std::vector<std::size_t> requestedRayCounts;
  };

  class ShortAnyHitFrontierBackend final : public CountingIntersectionBackend {
  public:
    render::WavefrontOcclusionFlags
    intersectAnyFrontier(const render::Scene&, const render::WavefrontAnyHitFrontier& frontier,
                         render::WavefrontIntersectionQueryTiming* = nullptr) const override {
      requestedRayCounts.push_back(frontier.rayCount());
      if (frontier.rayCount() == 0) {
        return {};
      }
      return render::WavefrontOcclusionFlags(static_cast<std::size_t>(frontier.rayCount() - 1));
    }

    mutable std::vector<std::uint64_t> requestedRayCounts;
  };

  class NullDirectLightVisibilityFrontierBackend final : public CountingIntersectionBackend {
  public:
    render::WavefrontDirectLightVisibilityBatchResult resolveDirectLightVisibilityBatch(
      const render::Scene&, std::vector<render::WavefrontAnyHitQuery> queries) const override {
      requestedQueryCounts.push_back(queries.size());
      render::WavefrontDirectLightVisibilityBatchResult result;
      result.occluded = render::WavefrontOcclusionFlags(queries.size(), 0U);
      return result;
    }

    mutable std::vector<std::size_t> requestedQueryCounts;
  };

  class ShortDirectLightVisibilityFrontierBackend final : public CountingIntersectionBackend {
  public:
    render::WavefrontDirectLightVisibilityBatchResult resolveDirectLightVisibilityBatch(
      const render::Scene&, std::vector<render::WavefrontAnyHitQuery> queries) const override {
      requestedQueryCounts.push_back(queries.size());
      std::vector<render::WavefrontAnyHitQuery> frontierQueries = queries;
      if (!frontierQueries.empty()) {
        frontierQueries.pop_back();
      }
      render::WavefrontDirectLightVisibilityBatchResult result;
      result.frontier =
        render::WavefrontIntersectionBackend::createAnyHitFrontier(std::move(frontierQueries));
      result.occluded = render::WavefrontOcclusionFlags(queries.size(), 0U);
      return result;
    }

    mutable std::vector<std::size_t> requestedQueryCounts;
  };
}
