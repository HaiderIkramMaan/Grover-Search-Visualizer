#include "algorithms/LinearSearch.h"

#include <stdexcept>
#include <string>

namespace gsv {

LinearSearchResult LinearSearch::search(const SearchSpace& searchSpace) {
    LinearSearchResult result;
    const std::size_t numStates = searchSpace.getSize();

    for (std::size_t index = 0; index < numStates; ++index) {
        ++result.queriesPerformed;
        ++queryCount_;

        if (searchSpace.isTarget(index)) {
            result.found = true;
            result.foundIndex = index;
            return result;
        }
    }

    return result;
}

LinearSearchResult LinearSearch::searchSingleTarget(
    std::size_t numStates,
    std::size_t targetIndex
) {
    if (numStates == 0) {
        throw std::invalid_argument("LinearSearch requires numStates > 0.");
    }
    if (targetIndex >= numStates) {
        throw std::out_of_range(
            "Target index " + std::to_string(targetIndex) +
            " is out of bounds for search space of size " +
            std::to_string(numStates) + "."
        );
    }

    LinearSearchResult result;
    for (std::size_t index = 0; index < numStates; ++index) {
        ++result.queriesPerformed;
        ++queryCount_;

        if (index == targetIndex) {
            result.found = true;
            result.foundIndex = index;
            return result;
        }
    }

    return result;
}

LinearSearchResult LinearSearch::searchCandidates(
    const std::vector<std::size_t>& candidates,
    const SearchSpace& searchSpace
) {
    LinearSearchResult result;

    for (std::size_t candidate : candidates) {
        // Validate candidate index before counting the check so invalid inputs
        // fail cleanly without corrupting query counters.
        const bool matched = searchSpace.isTarget(candidate);
        ++result.queriesPerformed;
        ++queryCount_;

        if (matched) {
            result.found = true;
            result.foundIndex = candidate;
            return result;
        }
    }

    return result;
}

std::size_t LinearSearch::getQueryCount() const noexcept {
    return queryCount_;
}

void LinearSearch::resetQueryCount() noexcept {
    queryCount_ = 0;
}

} // namespace gsv
