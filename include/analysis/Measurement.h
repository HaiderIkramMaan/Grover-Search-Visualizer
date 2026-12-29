#pragma once

#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <cstddef>
#include <cstdint>
#include <random>
#include <vector>

namespace gsv {

/**
 * @brief Result of a single probabilistic quantum measurement against a SearchSpace.
 */
struct MeasurementOutcome {
    std::size_t measuredIndex{0};
    bool isTarget{false};
    double stateProbability{0.0};
};

/**
 * @brief Empirical statistics collected across repeated independent measurement trials.
 */
struct MeasurementSummary {
    std::size_t totalTrials{0};
    std::size_t successfulTrials{0};
    double empiricalSuccessRate{0.0};
    std::vector<std::size_t> outcomeCounts;
};

/**
 * @brief Simulates Born-rule measurement using prefix-sum and binary-search sampling.
 *
 * Complexity:
 *   - Prefix-sum construction: O(N) time, O(N) space.
 *   - Binary-search sampling (std::upper_bound): O(log N) time, O(1) extra space.
 *   - Single sample on a new/modified register: O(N).
 *   - K repeated samples on an unchanged register: O(N + K log N).
 *
 * Cache safety:
 *   Caches the cumulative distribution keyed by (register address, register version).
 *   Any amplitude mutation increments QuantumRegister::getVersion(), automatically
 *   triggering an O(N) rebuild so stale probabilities are never sampled.
 */
class Measurement {
public:
    static constexpr double kDefaultNormalizationTolerance = 1e-6;

    Measurement();
    explicit Measurement(std::uint32_t seed);
    ~Measurement() = default;

    void setSeed(std::uint32_t seed);
    void invalidateCache() noexcept;

    /**
     * @brief Validates probabilities and builds cumulative prefix sums C(i) = sum_{j<=i} p_j.
     *
     * Complexity: O(N) time, O(N) space.
     * Clamps the final entry to 1.0 after verifying normalization within tolerance
     * to guard against floating-point rounding near 1.0.
     *
     * @throws std::invalid_argument if probabilities is empty, contains negative or
     *         non-finite entries, sums to 0, or deviates from 1.0 beyond tolerance.
     */
    static std::vector<double> buildPrefixSums(
        const std::vector<double>& probabilities,
        double tolerance = kDefaultNormalizationTolerance
    );

    static std::vector<double> buildPrefixSums(
        const QuantumRegister& quantumRegister,
        double tolerance = kDefaultNormalizationTolerance
    );

    /**
     * @brief Selects a basis-state index in O(log N) using std::upper_bound on prefixSums.
     *
     * Using upper_bound guarantees that zero-probability states are skipped even
     * when randomValue == 0.0.
     *
     * @throws std::invalid_argument if prefixSums is empty or randomValue is not in [0, 1).
     */
    static std::size_t selectIndexFromPrefixSums(
        const std::vector<double>& prefixSums,
        double randomValue
    );

    /**
     * @brief Measures one basis state from quantumRegister according to |a_i|^2.
     */
    std::size_t measure(const QuantumRegister& quantumRegister);

    /**
     * @brief Measures one basis state and reports whether it is a marked target.
     * @throws std::invalid_argument if register and search-space dimensions differ.
     */
    MeasurementOutcome measureWithSearchSpace(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );

    /**
     * @brief Samples a single outcome directly from an explicit probability vector.
     */
    std::size_t measureDistribution(const std::vector<double>& probabilities);

    /**
     * @brief Draws `trials` independent samples from quantumRegister.
     *
     * Reuses a single O(N) prefix-sum table so all `trials` samples complete in
     * O(N + trials * log N) total time.
     *
     * @throws std::invalid_argument if trials == 0.
     */
    std::vector<std::size_t> measureMultiple(
        const QuantumRegister& quantumRegister,
        std::size_t trials
    );

    /**
     * @brief Runs `trials` independent measurements and aggregates target hit statistics.
     * @throws std::invalid_argument if trials == 0 or register/space sizes differ.
     */
    MeasurementSummary runTrials(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace,
        std::size_t trials
    );

private:
    void ensureCacheUpToDate(const QuantumRegister& quantumRegister);
    static void validateCompatibility(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );

    std::mt19937 rng_;
    std::uniform_real_distribution<double> uniformDist_{0.0, 1.0};

    const QuantumRegister* cachedRegister_{nullptr};
    std::uint64_t cachedVersion_{0};
    std::vector<double> cachedPrefixSums_;
};

} // namespace gsv
