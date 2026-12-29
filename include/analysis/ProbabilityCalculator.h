#pragma once

#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <cstddef>
#include <vector>

namespace gsv {

/**
 * @brief Computes basis-state, marked-target, and unmarked probabilities directly
 *        from a QuantumRegister without duplicating amplitude storage.
 *
 * Uses Born's rule P(i) = |a(i)|^2 and never artificially normalizes results.
 */
class ProbabilityCalculator {
public:
    static constexpr double kDefaultTolerance = 1e-9;

    ProbabilityCalculator() noexcept = default;
    ~ProbabilityCalculator() = default;

    /**
     * @brief Calculates P(index) = |a(index)|^2 for a single basis state.
     * @throws std::out_of_range if index >= quantumRegister.getNumStates().
     */
    static double calculateStateProbability(
        const QuantumRegister& quantumRegister,
        std::size_t index
    );

    /**
     * @brief Calculates P(i) = |a(i)|^2 for all N basis states.
     */
    static std::vector<double> calculateAllProbabilities(
        const QuantumRegister& quantumRegister
    );

    /**
     * @brief Calculates total probability of all marked target states.
     * @throws std::invalid_argument if register and search-space sizes differ.
     */
    static double calculateMarkedProbability(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );

    /**
     * @brief Calculates total probability of all unmarked basis states directly.
     *
     * Sums |a(i)|^2 over unmarked indices rather than computing 1 - P(marked),
     * preserving exact reporting even for unnormalized test registers.
     *
     * @throws std::invalid_argument if register and search-space sizes differ.
     */
    static double calculateUnmarkedProbability(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );

    /**
     * @brief Calculates sum_{i=0}^{N-1} |a(i)|^2 across the entire register.
     */
    static double calculateTotalProbability(
        const QuantumRegister& quantumRegister
    ) noexcept;

    /**
     * @brief Checks whether a single probability lies in [0, 1] within tolerance.
     */
    static bool isValidProbability(
        double probability,
        double tolerance = kDefaultTolerance
    ) noexcept;

    /**
     * @brief Checks whether every entry is a valid probability and their sum is ~1.
     */
    static bool isValidDistribution(
        const std::vector<double>& probabilities,
        double tolerance = kDefaultTolerance
    ) noexcept;

private:
    static void validateCompatibility(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );
};

} // namespace gsv
