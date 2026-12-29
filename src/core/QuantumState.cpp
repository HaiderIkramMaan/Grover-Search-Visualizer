#include "core/QuantumState.h"

#include <cmath>
#include <stdexcept>

namespace gsv {

QuantumState::QuantumState(std::size_t index, const Complex& amplitude)
    : index_(index), amplitude_(amplitude) {
    validateAmplitude(amplitude_);
}

std::size_t QuantumState::getIndex() const noexcept {
    return index_;
}

QuantumState::Complex QuantumState::getAmplitude() const noexcept {
    return amplitude_;
}

void QuantumState::setAmplitude(const Complex& amplitude) {
    validateAmplitude(amplitude);
    amplitude_ = amplitude;
}

double QuantumState::getProbability() const noexcept {
    // std::norm returns Re(a)^2 + Im(a)^2 = |a|^2 without an unnecessary sqrt.
    return std::norm(amplitude_);
}

void QuantumState::validateAmplitude(const Complex& amplitude) {
    if (!std::isfinite(amplitude.real()) || !std::isfinite(amplitude.imag())) {
        throw std::invalid_argument("QuantumState amplitude components must be finite numbers.");
    }
}

} // namespace gsv
