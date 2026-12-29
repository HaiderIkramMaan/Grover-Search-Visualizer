#pragma once

#include "core/QuantumState.h"

#include <complex>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace gsv {

/**
 * @brief Owns and manages the complete n-qubit quantum state vector of size N = 2^n.
 *
 * The internal std::vector<std::complex<double>> is the single source of truth
 * for all basis-state amplitudes in the simulator.
 */
class QuantumRegister {
public:
    using Complex = std::complex<double>;

    static constexpr std::size_t kMinQubits = 1;
    static constexpr std::size_t kMaxQubits = 20;
    static constexpr double kDefaultNormalizationTolerance = 1e-9;

    /**
     * @brief Constructs an n-qubit register (N = 2^n states) in equal superposition.
     * @throws std::invalid_argument if numQubits is outside [kMinQubits, kMaxQubits].
     */
    explicit QuantumRegister(std::size_t numQubits);
    ~QuantumRegister() = default;

    /**
     * @brief Validates numQubits and computes N = 2^n safely without overflow.
     */
    static std::size_t calculateNumStates(std::size_t numQubits);

    std::size_t getNumQubits() const noexcept;
    std::size_t getNumStates() const noexcept;

    /**
     * @brief Monotonic state revision counter incremented on every amplitude mutation.
     *
     * Enables O(1) cache-staleness detection in Measurement without duplicating
     * the amplitude vector.
     */
    std::uint64_t getVersion() const noexcept;

    /**
     * @brief Resets all N amplitudes to the uniform superposition 1 / sqrt(N).
     */
    void initializeEqualSuperposition();

    Complex getAmplitude(std::size_t index) const;

    /**
     * @brief Updates a single basis-state amplitude without auto-normalizing.
     *
     * Amplitudes are not silently renormalized on individual updates because
     * callers may update multiple entries sequentially or apply unitary
     * transformations whose norm invariance is verified separately.
     */
    void setAmplitude(std::size_t index, const Complex& amplitude);

    QuantumState getBasisState(std::size_t index) const;
    const std::vector<Complex>& getAmplitudes() const noexcept;

    double getProbability(std::size_t index) const;
    std::vector<double> getProbabilityDistribution() const;
    double getTotalProbability() const noexcept;

    bool isNormalized(double tolerance = kDefaultNormalizationTolerance) const noexcept;

    /**
     * @brief Explicitly normalizes the state vector so that sum_i |a_i|^2 == 1.
     *
     * Useful after preparing custom non-unitary test states or correcting
     * accumulated floating-point drift across many simulation steps.
     *
     * @throws std::domain_error if total probability is zero.
     */
    void normalize();

private:
    static void validateQubitCount(std::size_t numQubits);
    static void validateAmplitude(const Complex& amplitude);
    void validateIndex(std::size_t index) const;

    std::size_t numQubits_{0};
    std::vector<Complex> amplitudes_;
    std::uint64_t version_{0};
};

} // namespace gsv
