#pragma once

#include "core/SearchSpace.h"

#include <cstddef>

namespace gsv {

/**
 * @brief Closed-form analytical model for Grover's quantum search algorithm.
 *
 * Evaluates:
 *   theta = arcsin(sqrt(M / N))
 *   P(r)  = sin^2((2r + 1) * theta)
 *
 * Explicitly handles zero-target (M = 0) and all-target (M = N) boundary cases
 * without blindly applying asymptotic optimal-iteration formulas.
 */
class TheoreticalModel {
public:
    TheoreticalModel() noexcept = default;
    ~TheoreticalModel() = default;

    /**
     * @brief Computes theta = arcsin(sqrt(M / N)) in radians.
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static double calculateTheta(std::size_t numStates, std::size_t numTargets);

    /**
     * @brief Computes initial uniform-superposition success probability P(0) = M / N.
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static double calculateInitialSuccessProbability(
        std::size_t numStates,
        std::size_t numTargets
    );

    /**
     * @brief Computes analytical Grover success probability P(r) = sin^2((2r + 1) * theta).
     *
     * Boundary cases:
     *   - M == 0: returns 0.0 for all r.
     *   - M == N: returns 1.0 for all r.
     *
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static double calculateSuccessProbability(
        std::size_t numStates,
        std::size_t numTargets,
        std::size_t iterations
    );

    static double calculateSuccessProbability(
        const SearchSpace& searchSpace,
        std::size_t iterations
    );

    /**
     * @brief Computes approximate optimal Grover iteration count when 0 < M < N.
     *
     * Evaluates round((pi / 4) * sqrt(N / M) - 0.5), clamping negative results
     * (when M > N / 2) to 0. Explicitly returns 0 for M == 0 and M == N.
     *
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static std::size_t calculateOptimalIterations(
        std::size_t numStates,
        std::size_t numTargets
    );

    static std::size_t calculateOptimalIterations(const SearchSpace& searchSpace);

private:
    static void validateParameters(std::size_t numStates, std::size_t numTargets);
};

} // namespace gsv
