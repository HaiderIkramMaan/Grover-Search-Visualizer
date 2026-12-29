#include "analysis/Measurement.h"
#include "analysis/ProbabilityCalculator.h"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <string>

namespace gsv {

Measurement::Measurement()
    : rng_(std::random_device{}()) {}

Measurement::Measurement(std::uint32_t seed)
    : rng_(seed) {}

void Measurement::setSeed(std::uint32_t seed) {
    rng_.seed(seed);
}

void Measurement::invalidateCache() noexcept {
    cachedRegister_ = nullptr;
    cachedVersion_ = 0;
    cachedPrefixSums_.clear();
}

std::vector<double> Measurement::buildPrefixSums(
    const std::vector<double>& probabilities,
    double tolerance
) {
    if (probabilities.empty()) {
        throw std::invalid_argument("Cannot build prefix sums from an empty probability distribution.");
    }
    if (!std::isfinite(tolerance) || tolerance < 0.0) {
        throw std::invalid_argument("Normalization tolerance must be finite and non-negative.");
    }

    std::vector<double> prefixSums;
    prefixSums.reserve(probabilities.size());

    double cumulative = 0.0;
    for (std::size_t i = 0; i < probabilities.size(); ++i) {
        const double p = probabilities[i];
        if (!std::isfinite(p) || p < 0.0) {
            throw std::invalid_argument(
                "Probability distribution contains negative or non-finite value at index " +
                std::to_string(i) + "."
            );
        }
        cumulative += p;
        prefixSums.push_back(cumulative);
    }

    if (cumulative <= 0.0 || std::abs(cumulative - 1.0) > tolerance) {
        throw std::invalid_argument(
            "Probability distribution is not normalized (total probability = " +
            std::to_string(cumulative) + ")."
        );
    }

    // Clamp the final cumulative entry to 1.0 so floating-point sums like
    // 0.9999999999999998 never cause x in [0, 1) to overshoot the final bin.
    prefixSums.back() = 1.0;
    return prefixSums;
}

std::vector<double> Measurement::buildPrefixSums(
    const QuantumRegister& quantumRegister,
    double tolerance
) {
    const std::vector<double> probabilities =
        ProbabilityCalculator::calculateAllProbabilities(quantumRegister);
    return buildPrefixSums(probabilities, tolerance);
}

std::size_t Measurement::selectIndexFromPrefixSums(
    const std::vector<double>& prefixSums,
    double randomValue
) {
    if (prefixSums.empty()) {
        throw std::invalid_argument("Prefix-sum array cannot be empty.");
    }
    if (!std::isfinite(randomValue) || randomValue < 0.0 || randomValue >= 1.0) {
        throw std::invalid_argument("Random sample value must lie in [0.0, 1.0).");
    }

    // upper_bound finds the first C(i) > randomValue in O(log N), naturally
    // skipping zero-width intervals where p_i == 0.
    const auto it = std::upper_bound(prefixSums.begin(), prefixSums.end(), randomValue);
    if (it == prefixSums.end()) {
        return prefixSums.size() - 1U;
    }

    return static_cast<std::size_t>(std::distance(prefixSums.begin(), it));
}

std::size_t Measurement::measure(const QuantumRegister& quantumRegister) {
    ensureCacheUpToDate(quantumRegister);
    const double sample = uniformDist_(rng_);
    return selectIndexFromPrefixSums(cachedPrefixSums_, sample);
}

MeasurementOutcome Measurement::measureWithSearchSpace(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    validateCompatibility(quantumRegister, searchSpace);

    const std::size_t index = measure(quantumRegister);
    MeasurementOutcome outcome;
    outcome.measuredIndex = index;
    outcome.isTarget = searchSpace.isTarget(index);
    outcome.stateProbability =
        ProbabilityCalculator::calculateStateProbability(quantumRegister, index);
    return outcome;
}

std::size_t Measurement::measureDistribution(const std::vector<double>& probabilities) {
    const std::vector<double> prefixSums = buildPrefixSums(probabilities);
    const double sample = uniformDist_(rng_);
    return selectIndexFromPrefixSums(prefixSums, sample);
}

std::vector<std::size_t> Measurement::measureMultiple(
    const QuantumRegister& quantumRegister,
    std::size_t trials
) {
    if (trials == 0) {
        throw std::invalid_argument("Number of measurement trials must be greater than 0.");
    }

    ensureCacheUpToDate(quantumRegister);

    std::vector<std::size_t> results;
    results.reserve(trials);
    for (std::size_t t = 0; t < trials; ++t) {
        const double sample = uniformDist_(rng_);
        results.push_back(selectIndexFromPrefixSums(cachedPrefixSums_, sample));
    }

    return results;
}

MeasurementSummary Measurement::runTrials(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace,
    std::size_t trials
) {
    validateCompatibility(quantumRegister, searchSpace);
    if (trials == 0) {
        throw std::invalid_argument("Number of measurement trials must be greater than 0.");
    }

    ensureCacheUpToDate(quantumRegister);

    MeasurementSummary summary;
    summary.totalTrials = trials;
    summary.outcomeCounts.assign(quantumRegister.getNumStates(), 0U);

    for (std::size_t t = 0; t < trials; ++t) {
        const double sample = uniformDist_(rng_);
        const std::size_t measuredIndex =
            selectIndexFromPrefixSums(cachedPrefixSums_, sample);
        ++summary.outcomeCounts[measuredIndex];

        if (searchSpace.isTarget(measuredIndex)) {
            ++summary.successfulTrials;
        }
    }

    summary.empiricalSuccessRate =
        static_cast<double>(summary.successfulTrials) /
        static_cast<double>(summary.totalTrials);
    return summary;
}

void Measurement::ensureCacheUpToDate(const QuantumRegister& quantumRegister) {
    if (cachedRegister_ == &quantumRegister &&
        cachedVersion_ == quantumRegister.getVersion() &&
        cachedPrefixSums_.size() == quantumRegister.getNumStates()) {
        return;
    }

    cachedPrefixSums_ = buildPrefixSums(quantumRegister);
    cachedRegister_ = &quantumRegister;
    cachedVersion_ = quantumRegister.getVersion();
}

void Measurement::validateCompatibility(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    if (quantumRegister.getNumQubits() != searchSpace.getNumQubits() ||
        quantumRegister.getNumStates() != searchSpace.getSize()) {
        throw std::invalid_argument(
            "Measurement requires compatible QuantumRegister (qubits=" +
            std::to_string(quantumRegister.getNumQubits()) + ", N=" +
            std::to_string(quantumRegister.getNumStates()) +
            ") and SearchSpace (qubits=" +
            std::to_string(searchSpace.getNumQubits()) + ", N=" +
            std::to_string(searchSpace.getSize()) + ")."
        );
    }
}

} // namespace gsv
