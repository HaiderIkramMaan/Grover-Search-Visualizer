#pragma once

#include "core/SearchSpace.h"

#include <cstddef>
#include <optional>
#include <vector>

namespace gsv {

/**
 * @brief Result returned by a classical linear search scan.
 */
struct LinearSearchResult {
    bool found{false};
    std::optional<std::size_t> foundIndex{std::nullopt};
    std::size_t queriesPerformed{0};
};

/**
 * @brief Classical sequential linear search baseline with explicit query counting.
 *
 * Examines candidate indices one by one and stops at the first marked target
 * encountered (first-match stopping rule).
 *
 * Time complexity: O(1) best case, O(N) average/worst case.
 * Auxiliary space: O(1).
 */
class LinearSearch {
public:
    LinearSearch() noexcept = default;
    ~LinearSearch() = default;

    /**
     * @brief Scans indices 0..N-1 in searchSpace until the first marked target is found.
     *
     * If no target is marked, scans all N candidates and returns found == false
     * with queriesPerformed == N.
     */
    LinearSearchResult search(const SearchSpace& searchSpace);

    /**
     * @brief Scans an ordered search space of size numStates for a single targetIndex.
     *
     * For targetIndex == k (0-based), performs exactly k + 1 candidate checks.
     *
     * @throws std::invalid_argument if numStates == 0.
     * @throws std::out_of_range if targetIndex >= numStates.
     */
    LinearSearchResult searchSingleTarget(
        std::size_t numStates,
        std::size_t targetIndex
    );

    /**
     * @brief Scans a custom sequence of candidate indices against marked targets in searchSpace.
     *
     * Stops at the first candidate index marked as a target. An empty candidate
     * vector performs 0 checks and returns found == false.
     *
     * @throws std::out_of_range if any candidate index is outside [0, searchSpace.getSize()).
     */
    LinearSearchResult searchCandidates(
        const std::vector<std::size_t>& candidates,
        const SearchSpace& searchSpace
    );

    /**
     * @brief Returns cumulative candidate checks performed since the last reset.
     */
    std::size_t getQueryCount() const noexcept;

    void resetQueryCount() noexcept;

private:
    std::size_t queryCount_{0};
};

} // namespace gsv
