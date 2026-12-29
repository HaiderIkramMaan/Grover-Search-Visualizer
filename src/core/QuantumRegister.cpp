#include "core/QuantumRegister.h"

#include <algorithm>
#include <cmath>
#include <numeric>
#include <stdexcept>
#include <string>

namespace gsv {

QuantumRegister::QuantumRegister(std::size_t numQubits)
    : numQubits_(numQubits),
      amplitudes_(calculateNumStates(numQubits)) {
    initializeEqualSuperposition();
}

std::size_t QuantumRegister::calculateNumStates(std::size_t numQubits) {
    validateQubitCount(numQubits);
    return std::size_t{1} << numQubits;
}

std::size_t QuantumRegister::getNumQubits() const noexcept {
    return numQubits_;
}

std::size_t QuantumRegister::getNumStates() const noexcept {
    return amplitudes_.size();
}

std::uint64_t QuantumRegister::getVersion() const noexcept {
    return version_;
}

void QuantumRegister::initializeEqualSuperposition() {
    const double uniformValue = 1.0 / std::sqrt(static_cast<double>(amplitudes_.size()));
    const Complex uniformAmplitude{uniformValue, 0.0};
    std::fill(amplitudes_.begin(), amplitudes_.end(), uniformAmplitude);
    ++version_;
}

QuantumRegister::Complex QuantumRegister::getAmplitude(std::size_t index) const {
    validateIndex(index);
    return amplitudes_[index];
}

void QuantumRegister::setAmplitude(std::size_t index, const Complex& amplitude) {
    validateIndex(index);
    validateAmplitude(amplitude);
    amplitudes_[index] = amplitude;
    ++version_;
}

QuantumState QuantumRegister::getBasisState(std::size_t index) const {
    validateIndex(index);
    return QuantumState{index, amplitudes_[index]};
}

const std::vector<QuantumRegister::Complex>& QuantumRegister::getAmplitudes() const noexcept {
    return amplitudes_;
}

double QuantumRegister::getProbability(std::size_t index) const {
    validateIndex(index);
    return std::norm(amplitudes_[index]);
}

std::vector<double> QuantumRegister::getProbabilityDistribution() const {
    std::vector<double> probabilities;
    probabilities.reserve(amplitudes_.size());
    for (const Complex& amplitude : amplitudes_) {
        probabilities.push_back(std::norm(amplitude));
    }
    return probabilities;
}

double QuantumRegister::getTotalProbability() const noexcept {
    return std::accumulate(
        amplitudes_.begin(),
        amplitudes_.end(),
        0.0,
        [](double accumulated, const Complex& amplitude) {
            return accumulated + std::norm(amplitude);
        }
    );
}

bool QuantumRegister::isNormalized(double tolerance) const noexcept {
    if (tolerance < 0.0 || !std::isfinite(tolerance)) {
        return false;
    }
    return std::abs(getTotalProbability() - 1.0) <= tolerance;
}

void QuantumRegister::normalize() {
    const double totalProb = getTotalProbability();
    if (totalProb <= 0.0 || !std::isfinite(totalProb)) {
        throw std::domain_error(
            "Cannot normalize QuantumRegister with zero or non-finite total probability."
        );
    }

    const double scale = 1.0 / std::sqrt(totalProb);
    for (Complex& amplitude : amplitudes_) {
        amplitude *= scale;
    }
    ++version_;
}

void QuantumRegister::validateQubitCount(std::size_t numQubits) {
    if (numQubits < kMinQubits || numQubits > kMaxQubits) {
        throw std::invalid_argument(
            "Qubit count must be between " + std::to_string(kMinQubits) +
            " and " + std::to_string(kMaxQubits) + "."
        );
    }
}

void QuantumRegister::validateAmplitude(const Complex& amplitude) {
    if (!std::isfinite(amplitude.real()) || !std::isfinite(amplitude.imag())) {
        throw std::invalid_argument(
            "QuantumRegister amplitude components must be finite numbers."
        );
    }
}

void QuantumRegister::validateIndex(std::size_t index) const {
    if (index >= amplitudes_.size()) {
        throw std::out_of_range(
            "Basis-state index " + std::to_string(index) +
            " is out of range for register of size " +
            std::to_string(amplitudes_.size()) + "."
        );
    }
}

} // namespace gsv
