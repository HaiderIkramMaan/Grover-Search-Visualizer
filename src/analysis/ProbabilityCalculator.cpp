#include "analysis/ProbabilityCalculator.h"

#include <cmath>
#include <complex>
#include <numeric>
#include <stdexcept>
#include <string>

namespace gsv {

double ProbabilityCalculator::calculateStateProbability(
    const QuantumRegister& quantumRegister,
    std::size_t index
) {
    return std::norm(quantumRegister.getAmplitude(index));
}

std::vector<double> ProbabilityCalculator::calculateAllProbabilities(
    const QuantumRegister& quantumRegister
) {
    const auto& amplitudes = quantumRegister.getAmplitudes();
    std::vector<double> probabilities;
    probabilities.reserve(amplitudes.size());

    for (const std::complex<double>& amplitude : amplitudes) {
        probabilities.push_back(std::norm(amplitude));
    }

    return probabilities;
}

double ProbabilityCalculator::calculateMarkedProbability(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    validateCompatibility(quantumRegister, searchSpace);

    const auto& amplitudes = quantumRegister.getAmplitudes();
    double markedProbability = 0.0;

    for (std::size_t targetIndex : searchSpace.getTargetSet()) {
        markedProbability += std::norm(amplitudes[targetIndex]);
    }

    return markedProbability;
}

double ProbabilityCalculator::calculateUnmarkedProbability(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    validateCompatibility(quantumRegister, searchSpace);

    const auto& amplitudes = quantumRegister.getAmplitudes();
    const auto& targetSet = searchSpace.getTargetSet();
    double unmarkedProbability = 0.0;

    for (std::size_t i = 0; i < amplitudes.size(); ++i) {
        if (targetSet.find(i) == targetSet.end()) {
            unmarkedProbability += std::norm(amplitudes[i]);
        }
    }

    return unmarkedProbability;
}

double ProbabilityCalculator::calculateTotalProbability(
    const QuantumRegister& quantumRegister
) noexcept {
    const auto& amplitudes = quantumRegister.getAmplitudes();
    return std::accumulate(
        amplitudes.begin(),
        amplitudes.end(),
        0.0,
        [](double sum, const std::complex<double>& amplitude) {
            return sum + std::norm(amplitude);
        }
    );
}

bool ProbabilityCalculator::isValidProbability(
    double probability,
    double tolerance
) noexcept {
    if (!std::isfinite(probability) || !std::isfinite(tolerance) || tolerance < 0.0) {
        return false;
    }
    return probability >= -tolerance && probability <= 1.0 + tolerance;
}

bool ProbabilityCalculator::isValidDistribution(
    const std::vector<double>& probabilities,
    double tolerance
) noexcept {
    if (probabilities.empty() || !std::isfinite(tolerance) || tolerance < 0.0) {
        return false;
    }

    double sum = 0.0;
    for (double p : probabilities) {
        if (!isValidProbability(p, tolerance)) {
            return false;
        }
        sum += p;
    }

    return std::abs(sum - 1.0) <= tolerance;
}

void ProbabilityCalculator::validateCompatibility(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    if (quantumRegister.getNumQubits() != searchSpace.getNumQubits() ||
        quantumRegister.getNumStates() != searchSpace.getSize()) {
        throw std::invalid_argument(
            "ProbabilityCalculator requires compatible QuantumRegister (qubits=" +
            std::to_string(quantumRegister.getNumQubits()) + ", N=" +
            std::to_string(quantumRegister.getNumStates()) +
            ") and SearchSpace (qubits=" +
            std::to_string(searchSpace.getNumQubits()) + ", N=" +
            std::to_string(searchSpace.getSize()) + ")."
        );
    }
}

} // namespace gsv
