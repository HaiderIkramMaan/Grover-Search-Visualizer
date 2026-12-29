#pragma once

#include "core/QuantumRegister.h"
#include "core/SearchSpace.h"
#include "visualization/UIComponents.h"

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/System/Vector2.hpp>

#include <cstddef>
#include <optional>
#include <vector>

namespace gsv {

/**
 * @brief Single displayed bar representing either one basis state or a lossless range bin.
 */
struct ChartBar {
    std::size_t startIndex{0};
    std::size_t endIndex{0};
    double probability{0.0};
    bool containsTarget{false};
    bool containsMeasured{false};
};

/**
 * @brief Interactive SFML 3 probability bar chart backed by ProbabilityCalculator.
 *
 * Displays every basis state directly for N <= 64, and partitions larger spaces
 * (up to N = 4096) into 64 exhaustive lossless range bins so no state or target
 * is ever silently omitted. Reuses sf::VertexArray geometry across frames.
 */
class ProbabilityChart {
public:
    static constexpr std::size_t kMaxDirectBars = 64U;

    ProbabilityChart();
    ~ProbabilityChart() = default;

    void setBounds(const sf::FloatRect& bounds);
    sf::FloatRect getBounds() const noexcept;

    /**
     * @brief Pulls probabilities directly from ProbabilityCalculator & QuantumRegister.
     */
    void syncFromEngine(
        const QuantumRegister& quantumRegister,
        const SearchSpace& searchSpace,
        std::optional<std::size_t> lastMeasuredIndex = std::nullopt
    );

    void handleMouseMove(sf::Vector2f mousePos) noexcept;

    void draw(sf::RenderTarget& target, const sf::Font* font) const;

    // Headless inspection accessors for unit testing
    std::size_t getSearchSpaceSize() const noexcept;
    std::size_t getDisplayedBarCount() const noexcept;
    bool isGrouped() const noexcept;
    double getTotalMarkedProbability() const noexcept;
    double getDisplayedProbabilitySum() const noexcept;
    const std::vector<double>& getRawProbabilities() const noexcept;
    const std::vector<ChartBar>& getBars() const noexcept;
    std::optional<std::size_t> getHoveredBarIndex() const noexcept;

private:
    void rebuildBars(const SearchSpace& searchSpace);
    void rebuildGeometry();
    sf::FloatRect computePlotRect() const noexcept;

    UIPanel panel_;
    sf::FloatRect plotRect_{{0.0F, 0.0F}, {0.0F, 0.0F}};

    std::size_t searchSpaceSize_{0};
    double totalMarkedProbability_{0.0};
    bool grouped_{false};
    std::optional<std::size_t> lastMeasuredIndex_{std::nullopt};
    std::optional<std::size_t> hoveredBarIndex_{std::nullopt};

    std::vector<double> rawProbabilities_;
    std::vector<ChartBar> bars_;

    // Persistent SFML 3 geometry & legend shapes reused across frames
    sf::VertexArray gridVertices_{sf::PrimitiveType::Lines};
    sf::VertexArray barVertices_{sf::PrimitiveType::Triangles};
    sf::VertexArray outlineVertices_{sf::PrimitiveType::Lines};
    mutable sf::RectangleShape targetSwatchShape_;
    mutable sf::RectangleShape nonTargetSwatchShape_;
    mutable sf::RectangleShape measuredSwatchShape_;
};

} // namespace gsv
