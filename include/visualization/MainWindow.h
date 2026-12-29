#pragma once

#include "utils/Constants.h"
#include "visualization/StatisticsPanel.h"
#include "visualization/UIComponents.h"

#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/System/Vector2.hpp>
#include <SFML/Window/Event.hpp>

#include <cstdint>
#include <optional>
#include <string>

namespace gsv {

/**
 * @brief Responsive panel geometry computed from the current window size.
 */
struct LayoutRegions {
    sf::FloatRect headerRect;
    sf::FloatRect chartRect;
    sf::FloatRect controlRect;
    sf::FloatRect statsRect;
    sf::FloatRect comparisonRect;
};

/**
 * @brief Manages the SFML 3 desktop window, responsive layout, header, and comparison band.
 */
class MainWindow {
public:
    MainWindow(
        std::uint32_t width = constants::kDefaultWindowWidth,
        std::uint32_t height = constants::kDefaultWindowHeight,
        const std::string& title = constants::kApplicationTitle
    );

    ~MainWindow() = default;

    MainWindow(const MainWindow&) = delete;
    MainWindow& operator=(const MainWindow&) = delete;

    bool isOpen() const;
    void close();

    std::optional<sf::Event> pollEvent();
    void handleResize(sf::Vector2u newSize);

    void clear(sf::Color backgroundColor = UITheme::kBackground);
    void draw(const sf::Drawable& drawable);
    void display();

    sf::RenderWindow& getRenderWindow() noexcept;
    sf::Vector2u size() const;

    /**
     * @brief Computes responsive bounding rectangles for all dashboard sections.
     */
    static LayoutRegions computeLayout(sf::Vector2u windowSize) noexcept;

    /**
     * @brief Renders the top title header bar and bottom Algorithm Comparison band.
     */
    void drawChromeAndComparison(
        sf::RenderTarget& target,
        const sf::Font* font,
        const LayoutRegions& layout,
        const StatisticsSnapshot& stats,
        bool autoRunning
    ) const;

private:
    sf::RenderWindow window_;
    mutable sf::RectangleShape headerBgShape_;
    mutable sf::RectangleShape headerRuleShape_;
    mutable sf::RectangleShape statusPillShape_;
    mutable sf::RectangleShape columnDividerShape_;
    mutable UIPanel comparisonPanel_{
        "Algorithm Comparison — Quantum Query Complexity vs. Classical Simulation"
    };
};

} // namespace gsv
