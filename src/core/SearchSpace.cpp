#include "core/SearchSpace.h"

#include <algorithm>
#include <stdexcept>
#include <string>

namespace gsv {

SearchSpace::SearchSpace(std::size_t numQubits)
    : numQubits_(numQubits),
      size_(calculateSize(numQubits)) {}

std::size_t SearchSpace::calculateSize(std::size_t numQubits) {
    validateQubitCount(numQubits);
    return std::size_t{1} << numQubits;
}

std::size_t SearchSpace::getNumQubits() const noexcept {
    return numQubits_;
}

std::size_t SearchSpace::getSize() const noexcept {
    return size_;
}

bool SearchSpace::isValidIndex(std::size_t index) const noexcept {
    return index < size_;
}

bool SearchSpace::addTarget(std::size_t index) {
    validateIndex(index);
    return targetIndices_.insert(index).second;
}

bool SearchSpace::removeTarget(std::size_t index) {
    validateIndex(index);
    return targetIndices_.erase(index) > 0;
}

void SearchSpace::clearTargets() noexcept {
    targetIndices_.clear();
}

bool SearchSpace::isTarget(std::size_t index) const {
    validateIndex(index);
    return targetIndices_.find(index) != targetIndices_.end();
}

std::size_t SearchSpace::getTargetCount() const noexcept {
    return targetIndices_.size();
}

bool SearchSpace::hasTargets() const noexcept {
    return !targetIndices_.empty();
}

std::vector<std::size_t> SearchSpace::getTargets() const {
    std::vector<std::size_t> sortedTargets(targetIndices_.begin(), targetIndices_.end());
    std::sort(sortedTargets.begin(), sortedTargets.end());
    return sortedTargets;
}

const std::unordered_set<std::size_t>& SearchSpace::getTargetSet() const noexcept {
    return targetIndices_;
}

void SearchSpace::validateQubitCount(std::size_t numQubits) {
    if (numQubits < kMinQubits || numQubits > kMaxQubits) {
        throw std::invalid_argument(
            "Qubit count must be between " + std::to_string(kMinQubits) +
            " and " + std::to_string(kMaxQubits) + "."
        );
    }
}

void SearchSpace::validateIndex(std::size_t index) const {
    if (!isValidIndex(index)) {
        throw std::out_of_range(
            "Target index " + std::to_string(index) +
            " is out of bounds for search space of size " +
            std::to_string(size_) + "."
        );
    }
}

} // namespace gsv
