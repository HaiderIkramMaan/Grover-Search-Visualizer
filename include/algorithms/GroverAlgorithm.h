#pragma once

#include "algorithms/DiffusionOperator.h"
#include "algorithms/Oracle.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"

#include <cstddef>
#include <vector>

namespace gsv {

/**
 * @brief Coordinates Grover's quantum search iterations on a QuantumRegister.
 *
 * Each Grover iteration applies:
 *   1. Oracle phase flip on marked targets
 *   2. DiffusionOperator inversion about the mean
 *   3. Iteration counter increment
 *
 * Operates on an external QuantumRegister and SearchSpace by reference so the
 * state vector is never duplicated.
 */
class GroverAlgorithm {
public:
    /**
     * @brief Constructs a Grover coordinator bound to a compatible register and search space.
     * @throws std::invalid_argument if register and search-space sizes differ.
     */
    GroverAlgorithm(QuantumRegister& quantumRegister, const SearchSpace& searchSpace);
    ~GroverAlgorithm() = default;

    /**
     * @brief Executes a single Grover iteration (Oracle -> Diffusion).
     */
    void step();

    /**
     * @brief Executes the specified number of Grover iterations sequentially.
     */
    void runIterations(std::size_t count);

    /**
     * @brief Reinitializes the register to equal superposition and resets all counters.
     */
    void reset();

    std::size_t getIterationCount() const noexcept;
    std::size_t getOracleQueryCount() const noexcept;

    const QuantumRegister& getRegister() const noexcept;
    const SearchSpace& getSearchSpace() const noexcept;
    std::vector<double> getProbabilityDistribution() const;

    /**
     * @brief Computes the combined simulated probability of all marked target states.
     */
    double getTargetSuccessProbability() const;

    /**
     * @brief Computes the approximate optimal Grover iteration count for the bound space.
     *
     * Returns 0 for edge cases where M == 0 (no targets to amplify) or M == N
     * (all states are already marked with initial success probability 1.0).
     */
    std::size_t getOptimalIterations() const;

    /**
     * @brief Evaluates r_opt = round((pi / 4) * sqrt(N / M) - 0.5) safely.
     *
     * Returns 0 when numTargets == 0 or numTargets == numStates, and clamps
     * negative rounded values (when M > N / 2) to 0.
     *
     * @throws std::invalid_argument if numStates == 0 or numTargets > numStates.
     */
    static std::size_t calculateOptimalIterations(
        std::size_t numStates,
        std::size_t numTargets
    );

private:
    static void validateCompatibility(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace
    );

    QuantumRegister& quantumRegister_;
    const SearchSpace& searchSpace_;
    Oracle oracle_;
    DiffusionOperator diffusion_;
    std::size_t iterationCount_{0};
};

} // namespace gsv
