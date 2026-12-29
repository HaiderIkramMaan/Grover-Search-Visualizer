#pragma once

#include <cstddef>
#include <unordered_set>
#include <vector>

namespace gsv {

/**
 * @brief Represents an unstructured search space of size N = 2^n and its marked targets.
 *
 * Uses std::unordered_set for O(1) average-time target lookup, insertion, and
 * removal while guaranteeing uniqueness of marked target indices.
 */
class SearchSpace {
public:
    static constexpr std::size_t kMinQubits = 1;
    static constexpr std::size_t kMaxQubits = 20;

    /**
     * @brief Constructs a search space of N = 2^n candidate items with no initial targets.
     * @throws std::invalid_argument if numQubits is outside [kMinQubits, kMaxQubits].
     */
    explicit SearchSpace(std::size_t numQubits);
    ~SearchSpace() = default;

    static std::size_t calculateSize(std::size_t numQubits);

    std::size_t getNumQubits() const noexcept;
    std::size_t getSize() const noexcept;

    bool isValidIndex(std::size_t index) const noexcept;

    /**
     * @brief Marks an index as a search target.
     * @return true if the target was newly added; false if it was already marked.
     * @throws std::out_of_range if index >= getSize().
     */
    bool addTarget(std::size_t index);

    /**
     * @brief Unmarks a target index if present.
     * @return true if the target existed and was removed; false if it was not marked.
     * @throws std::out_of_range if index >= getSize().
     */
    bool removeTarget(std::size_t index);

    void clearTargets() noexcept;

    /**
     * @brief Checks whether the given index is marked as a target.
     * @throws std::out_of_range if index >= getSize().
     */
    bool isTarget(std::size_t index) const;

    std::size_t getTargetCount() const noexcept;
    bool hasTargets() const noexcept;

    /**
     * @brief Returns all marked target indices sorted in ascending order.
     */
    std::vector<std::size_t> getTargets() const;

    /**
     * @brief Provides zero-copy read access to the underlying unordered target set.
     */
    const std::unordered_set<std::size_t>& getTargetSet() const noexcept;

private:
    static void validateQubitCount(std::size_t numQubits);
    void validateIndex(std::size_t index) const;

    std::size_t numQubits_{0};
    std::size_t size_{0};
    std::unordered_set<std::size_t> targetIndices_;
};

} // namespace gsv
