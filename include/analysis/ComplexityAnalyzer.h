#pragma once

#include "algorithms/GroverAlgorithm.h"
#include "core/SearchSpace.h"

#include <cstddef>
#include <optional>
#include <string>

namespace gsv {

/**
 * @brief Structured comparison between classical Linear Search and Grover Search.
 *
 * Explicitly separates:
 *   1. Theoretical quantum oracle query complexity: O(sqrt(N / M))
 *   2. Classical linear search worst-case query complexity: O(N)
 *   3. Classical state-vector simulator work: O(r * N)
 */
struct ComplexityComparison {
    std::size_t numStates{0};
    std::size_t numTargets{0};

    std::size_t classicalWorstCaseQueries{0};
    double classicalAverageQueries{0.0};

    std::size_t groverIterations{0};
    std::size_t groverOracleQueries{0};
    std::size_t optimalGroverQueries{0};

    std::size_t classicalSimulatorWorkUnits{0};
    std::optional<double> queryReductionRatio{std::nullopt};

    std::string classicalComplexityLabel;
    std::string groverQueryComplexityLabel;
    std::string classicalSimulatorComplexityLabel;
    std::string statusNote;
};

/**
 * @brief Compares classical Linear Search and Grover Search query complexities.
 */
class ComplexityAnalyzer {
public:
    ComplexityAnalyzer() noexcept = default;
    ~ComplexityAnalyzer() = default;

    /**
     * @brief Classical linear search worst-case query count (N).
     * @throws std::invalid_argument if numStates == 0.
     */
    static std::size_t calculateClassicalWorstCaseQueries(std::size_t numStates);

    /**
     * @brief Expected linear search queries under uniform random target placement.
     *
     * Returns N when numTargets == 0 (full scan without finding a target), and
     * (N + 1) / (M + 1) when 1 <= M <= N.
     *
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static double calculateClassicalAverageQueries(
        std::size_t numStates,
        std::size_t numTargets
    );

    /**
     * @brief Grover oracle query count for a given number of iterations (1 query/iteration).
     */
    static std::size_t calculateGroverQueryCount(std::size_t iterations) noexcept;

    /**
     * @brief Approximate optimal Grover oracle query count for (N, M).
     *
     * Explicitly returns 0 for M == 0 and M == N.
     */
    static std::size_t calculateOptimalGroverQueries(
        std::size_t numStates,
        std::size_t numTargets
    );

    /**
     * @brief Computes worst-case classical queries divided by Grover oracle queries.
     *
     * Returns std::nullopt when groverQueries == 0 (no meaningful finite ratio).
     */
    static std::optional<double> calculateQueryReductionRatio(
        std::size_t classicalQueries,
        std::size_t groverQueries
    ) noexcept;

    static std::string getClassicalComplexityLabel();
    static std::string getGroverQueryComplexityLabel(
        std::size_t numStates,
        std::size_t numTargets
    );
    static std::string getClassicalSimulatorComplexityLabel();

    /**
     * @brief Produces a full comparison report for explicit (N, M, r) parameters.
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static ComplexityComparison analyze(
        std::size_t numStates,
        std::size_t numTargets,
        std::size_t groverIterations
    );

    /**
     * @brief Produces a comparison report using the optimal Grover iteration count for searchSpace.
     */
    static ComplexityComparison analyzeOptimal(const SearchSpace& searchSpace);

    /**
     * @brief Produces a comparison report from a live GroverAlgorithm instance.
     */
    static ComplexityComparison analyze(const GroverAlgorithm& grover);

private:
    static void validateParameters(std::size_t numStates, std::size_t numTargets);
};

} // namespace gsv
