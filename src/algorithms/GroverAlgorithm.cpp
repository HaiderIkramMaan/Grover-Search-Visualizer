#include "algorithms/GroverAlgorithm.h"

#include <cmath>
#include <stdexcept>
#include <string>

namespace gsv {

namespace {
constexpr double kPi = 3.14159265358979323846;
} // namespace

GroverAlgorithm::GroverAlgorithm(
    QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
)
    : quantumRegister_(quantumRegister),
      searchSpace_(searchSpace) {
    validateCompatibility(quantumRegister_, searchSpace_);
}

void GroverAlgorithm::step() {
    oracle_.apply(quantumRegister_, searchSpace_);
    diffusion_.apply(quantumRegister_);
    ++iterationCount_;
}

void GroverAlgorithm::runIterations(std::size_t count) {
    for (std::size_t i = 0; i < count; ++i) {
        step();
    }
}

void GroverAlgorithm::reset() {
    quantumRegister_.initializeEqualSuperposition();
    oracle_.resetQueryCount();
    iterationCount_ = 0;
}

std::size_t GroverAlgorithm::getIterationCount() const noexcept {
    return iterationCount_;
}

std::size_t GroverAlgorithm::getOracleQueryCount() const noexcept {
    return oracle_.getQueryCount();
}

const QuantumRegister& GroverAlgorithm::getRegister() const noexcept {
    return quantumRegister_;
}

const SearchSpace& GroverAlgorithm::getSearchSpace() const noexcept {
    return searchSpace_;
}

std::vector<double> GroverAlgorithm::getProbabilityDistribution() const {
    return quantumRegister_.getProbabilityDistribution();
}

double GroverAlgorithm::getTargetSuccessProbability() const {
    double successProbability = 0.0;
    for (std::size_t targetIndex : searchSpace_.getTargetSet()) {
        successProbability += quantumRegister_.getProbability(targetIndex);
    }
    return successProbability;
}

std::size_t GroverAlgorithm::getOptimalIterations() const {
    return calculateOptimalIterations(
        searchSpace_.getSize(),
        searchSpace_.getTargetCount()
    );
}

std::size_t GroverAlgorithm::calculateOptimalIterations(
    std::size_t numStates,
    std::size_t numTargets
) {
    if (numStates == 0 || numTargets > numStates) {
        throw std::invalid_argument(
            "Invalid search space parameters for optimal iteration count (N=" +
            std::to_string(numStates) + ", M=" + std::to_string(numTargets) + ")."
        );
    }

    // Edge cases:
    // - M == 0: no marked states exist to amplify.
    // - M == N: every state is already a target (P(0) = 1.0), so 0 iterations are optimal.
    if (numTargets == 0 || numTargets == numStates) {
        return 0;
    }

    const double ratio =
        static_cast<double>(numStates) / static_cast<double>(numTargets);
    const double rawEstimate = (kPi * 0.25) * std::sqrt(ratio) - 0.5;

    if (rawEstimate <= 0.0) {
        return 0;
    }

    return static_cast<std::size_t>(std::llround(rawEstimate));
}

void GroverAlgorithm::validateCompatibility(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace
) {
    if (quantumRegister.getNumQubits() != searchSpace.getNumQubits() ||
        quantumRegister.getNumStates() != searchSpace.getSize()) {
        throw std::invalid_argument(
            "GroverAlgorithm requires compatible QuantumRegister (qubits=" +
            std::to_string(quantumRegister.getNumQubits()) + ", N=" +
            std::to_string(quantumRegister.getNumStates()) +
            ") and SearchSpace (qubits=" +
            std::to_string(searchSpace.getNumQubits()) + ", N=" +
            std::to_string(searchSpace.getSize()) + ")."
        );
    }
}

} // namespace gsv
