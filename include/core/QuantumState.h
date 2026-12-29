#pragma once

#include <complex>
#include <cstddef>

namespace gsv {

/**
 * @brief Represents a single computational basis state |i> and its complex amplitude.
 *
 * Lightweight value object representing an individual basis state. The complete
 * state vector is owned exclusively by QuantumRegister without duplication.
 */
class QuantumState {
public:
    using Complex = std::complex<double>;

    QuantumState() noexcept = default;
    QuantumState(std::size_t index, const Complex& amplitude = Complex{0.0, 0.0});
    ~QuantumState() = default;

    std::size_t getIndex() const noexcept;
    Complex getAmplitude() const noexcept;
    void setAmplitude(const Complex& amplitude);

    /**
     * @brief Computes the Born-rule measurement probability P(i) = |a(i)|^2.
     */
    double getProbability() const noexcept;

private:
    static void validateAmplitude(const Complex& amplitude);

    std::size_t index_{0};
    Complex amplitude_{0.0, 0.0};
};

} // namespace gsv
