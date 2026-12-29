#pragma once

#include "algorithms/GroverAlgorithm.h"
#include "algorithms/LinearSearch.h"
#include "analysis/ComplexityAnalyzer.h"
#include "analysis/Measurement.h"
#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"
#include "visualization/UIComponents.h"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>

#include <cstddef>
#include <optional>
#include <string>

namespace gsv {

/**
 * @brief Immutable snapshot of live metrics sourced strictly from engine & analysis modules.
 */
struct StatisticsSnapshot {
    std::size_t qubits{0};
    std::size_t searchSpaceSize{0};
    std::size_t markedTargetCount{0};
    std::size_t currentIteration{0};
    std::size_t optimalIterations{0};
    std::size_t groverOracleQueries{0};
    std::size_t classicalWorstCaseQueries{0};
    double classicalAverageQueries{0.0};
    std::size_t classicalSimulatorWorkUnits{0};

    double theoreticalSuccessProbability{0.0};
    double simulatedMarkedProbability{0.0};

    std::optional<MeasurementOutcome> lastMeasurement{std::nullopt};
    std::optional<LinearSearchResult> lastClassicalSearch{std::nullopt};

    ComplexityComparison complexity;
};

/**
 * @brief Renders real-time quantum & classical statistics retrieved from core/analysis classes.
 */
class StatisticsPanel {
public:
    StatisticsPanel();
    ~StatisticsPanel() = default;

    void setBounds(const sf::FloatRect& bounds);
    sf::FloatRect getBounds() const noexcept;

    /**
     * @brief Refreshes all displayed values directly from engine and analysis modules.
     *
     * Does not duplicate any mathematical formulas inside the GUI layer.
     */
    void syncFromEngine(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace,
        const GroverAlgorithm& grover,
        std::optional<MeasurementOutcome> lastMeasurement = std::nullopt,
        std::optional<LinearSearchResult> lastClassicalSearch = std::nullopt
    );

    const StatisticsSnapshot& getSnapshot() const noexcept;

    void draw(sf::RenderTarget& target, const sf::Font* font) const;

private:
    UIPanel panel_;
    StatisticsSnapshot snapshot_;
    mutable sf::RectangleShape dividerShape_;
};

} // namespace gsv
