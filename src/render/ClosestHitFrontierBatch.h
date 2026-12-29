#pragma once

#include "CountArithmetic.h"
#include "core/util/ScopedTimer.h"
#include "render/Integrator.h"
#include "render/State.h"
#include "render/WavefrontIntersectionBackend.h"

#include <cstddef>
#include <memory>
#include <utility>
#include <vector>

namespace render::detail {
  /// Keeps the backend frontier alive while the integrator consumes its hits.
  class ClosestHitFrontierBatch {
  public:
    void intersect(const Scene& scene, const WavefrontIntersectionBackend& backend,
                   IntegratorBatchMetrics* metrics) {
      WavefrontIntersectionQueryTiming timing;
      core::util::ScopedTimer timer(metrics ? &metrics->intersectionWorkerSeconds : nullptr);
      m_frontier = backend.createClosestHitFrontier(std::move(m_queries));
      requirePresent(m_frontier, m_missingFrontier);
      m_hits = backend.intersectClosestFrontier(scene, *m_frontier, &timing);
      validateResultCount(m_hits.size(), m_expectedHitCount, m_hitCountMismatch);
      if (metrics) {
        metrics->recordClosestHitFrontierQuery(backend, *m_frontier, timing);
      }
    }

  protected:
    ClosestHitFrontierBatch(std::size_t count, const char* missingFrontier,
                            const char* hitCountMismatch)
        : m_expectedHitCount(count),
          m_missingFrontier(missingFrontier),
          m_hitCountMismatch(hitCountMismatch) {
      m_queries.reserve(count);
    }

    void addQuery(const Rayd& ray, State& state) {
      state.recurseIn();
      m_queries.push_back(WavefrontClosestHitQuery{ray, &state});
    }

    [[nodiscard]] const WavefrontClosestHitResult* hit(std::size_t index) const {
      if (index >= m_hits.size() || !m_hits[index].hit()) {
        return nullptr;
      }
      return &m_hits[index];
    }

    [[nodiscard]] std::size_t size() const {
      return m_expectedHitCount;
    }

  private:
    std::size_t m_expectedHitCount;
    const char* m_missingFrontier;
    const char* m_hitCountMismatch;
    std::vector<WavefrontClosestHitQuery> m_queries;
    std::unique_ptr<WavefrontClosestHitFrontier> m_frontier;
    std::vector<WavefrontClosestHitResult> m_hits;
  };
}
