#include "visualization/MainWindow.h"

#include <SFML/Graphics/RectangleShape.hpp>
#include <SFML/Graphics/View.hpp>
#include <SFML/Window/VideoMode.hpp>

#include <algorithm>

namespace gsv {

MainWindow::MainWindow(
    std::uint32_t width,
    std::uint32_t height,
    const std::string& title
)
    : window_(sf::VideoMode({width, height}), title) {
    window_.setFramerateLimit(constants::kTargetFrameRate);
}

bool MainWindow::isOpen() const {
    return window_.isOpen();
}

void MainWindow::close() {
    window_.close();
}

std::optional<sf::Event> MainWindow::pollEvent() {
    return window_.pollEvent();
}

void MainWindow::handleResize(sf::Vector2u newSize) {
    const float w = static_cast<float>(std::max(newSize.x, 1U));
    const float h = static_cast<float>(std::max(newSize.y, 1U));
    window_.setView(sf::View(sf::FloatRect({0.0F, 0.0F}, {w, h})));
}

void MainWindow::clear(sf::Color backgroundColor) {
    window_.clear(backgroundColor);
}

void MainWindow::draw(const sf::Drawable& drawable) {
    window_.draw(drawable);
}

void MainWindow::display() {
    window_.display();
}

sf::RenderWindow& MainWindow::getRenderWindow() noexcept {
    return window_;
}

sf::Vector2u MainWindow::size() const {
    return window_.getSize();
}

LayoutRegions MainWindow::computeLayout(sf::Vector2u windowSize) noexcept {
    const float winW = static_cast<float>(std::max(windowSize.x, constants::kMinWindowWidth));
    const float winH = static_cast<float>(std::max(windowSize.y, constants::kMinWindowHeight));

    const float margin = UITheme::kOuterMargin;
    const float gap = UITheme::kPanelGap;
    const float contentW = winW - 2.0F * margin;

    const float headerH = 54.0F;
    const float comparisonH = 114.0F;
    const float middleH = std::clamp(winH * 0.30F, 246.0F, 272.0F);
    const float chartH =
        std::max(180.0F, winH - headerH - middleH - comparisonH - 4.0F * gap - margin);

    LayoutRegions regions;
    regions.headerRect = {{0.0F, 0.0F}, {winW, headerH}};

    const float chartY = headerH + gap;
    regions.chartRect = {{margin, chartY}, {contentW, chartH}};

    const float middleY = chartY + chartH + gap;
    const float leftW = std::floor((contentW - gap) * 0.54F);
    const float rightW = contentW - gap - leftW;
    regions.controlRect = {{margin, middleY}, {leftW, middleH}};
    regions.statsRect = {{margin + leftW + gap, middleY}, {rightW, middleH}};

    const float comparisonY = middleY + middleH + gap;
    regions.comparisonRect = {{margin, comparisonY}, {contentW, comparisonH}};

    return regions;
}

void MainWindow::drawChromeAndComparison(
    sf::RenderTarget& target,
    const sf::Font* font,
    const LayoutRegions& layout,
    const StatisticsSnapshot& stats,
    bool autoRunning
) const {
    // 1. Top Header Bar (reuses persistent SFML shapes)
    headerBgShape_.setSize(layout.headerRect.size);
    headerBgShape_.setPosition(layout.headerRect.position);
    headerBgShape_.setFillColor(UITheme::kHeaderBg);
    target.draw(headerBgShape_);

    headerRuleShape_.setSize({layout.headerRect.size.x, 2.0F});
    headerRuleShape_.setPosition({0.0F, layout.headerRect.size.y - 2.0F});
    headerRuleShape_.setFillColor(UITheme::kSecondaryCopper);
    target.draw(headerRuleShape_);

    UIComponents::drawText(
        target,
        font,
        "Grover Search Visualizer",
        {UITheme::kOuterMargin, 7.0F},
        19U,
        UITheme::kTextPrimary,
        false
    );
    UIComponents::drawText(
        target,
        font,
        constants::kApplicationSubtitle,
        {UITheme::kOuterMargin, 31.0F},
        12U,
        UITheme::kTextSecondary
    );

    // Status pill on right side of header
    const std::string statusLabel = autoRunning ? "Auto-Running" : "Interactive Ready";
    const sf::Color pillColor =
        autoRunning ? UITheme::kSecondaryFlame : UITheme::kPanelBg;
    const sf::Color pillBorder =
        autoRunning ? UITheme::kCopperSoft : UITheme::kSecondaryCopper;

    const float pillW = 148.0F;
    const float pillH = 26.0F;
    const sf::Vector2f pillPos{
        layout.headerRect.size.x - UITheme::kOuterMargin - pillW,
        14.0F
    };
    statusPillShape_.setSize({pillW, pillH});
    statusPillShape_.setPosition(pillPos);
    statusPillShape_.setFillColor(pillColor);
    statusPillShape_.setOutlineThickness(1.0F);
    statusPillShape_.setOutlineColor(pillBorder);
    target.draw(statusPillShape_);
    UIComponents::drawCenteredText(
        target,
        font,
        statusLabel,
        {pillPos.x + pillW * 0.5F, pillPos.y + pillH * 0.5F},
        11U,
        autoRunning ? UITheme::kTextOnAccent : UITheme::kTextPrimary,
        false
    );

    // 2. Bottom Algorithm Comparison Panel (Section 11)
    comparisonPanel_.setBounds(layout.comparisonRect);
    comparisonPanel_.draw(target, font);

    const sf::FloatRect content = comparisonPanel_.getContentBounds();
    const float colGap = 16.0F;
    const float colW = (content.size.x - 2.0F * colGap) / 3.0F;
    const float x0 = content.position.x;
    const float x1 = x0 + colW + colGap;
    const float x2 = x1 + colW + colGap;
    const float y = content.position.y;

    // Column dividers
    columnDividerShape_.setSize({1.0F, content.size.y});
    columnDividerShape_.setFillColor(UITheme::kGridLine);
    for (float divX : {x1 - colGap * 0.5F, x2 - colGap * 0.5F}) {
        columnDividerShape_.setPosition({divX, y});
        target.draw(columnDividerShape_);
    }

    // Column 1: Classical Linear Search
    UIComponents::drawText(
        target, font, "Classical Linear Search  [" + stats.complexity.classicalComplexityLabel + "]",
        {x0, y}, 12U, UITheme::kCopperSoft, false
    );
    UIComponents::drawText(
        target,
        font,
        "Worst-case queries: N = " + std::to_string(stats.classicalWorstCaseQueries),
        {x0, y + 20.0F},
        12U,
        UITheme::kTextPrimary
    );
    UIComponents::drawText(
        target,
        font,
        "Average-case queries: ~" + UIComponents::formatFixed(stats.classicalAverageQueries, 1) +
            "  (N/2 for M=1)",
        {x0, y + 38.0F},
        12U,
        UITheme::kTextSecondary
    );

    // Column 2: Grover Quantum Query Model
    UIComponents::drawText(
        target,
        font,
        "Grover Search  [" + stats.complexity.groverQueryComplexityLabel + "]",
        {x1, y},
        12U,
        UITheme::kSecondaryFlame,
        false
    );
    UIComponents::drawText(
        target,
        font,
        "Optimal oracle queries: " + std::to_string(stats.optimalIterations) +
            "   |   Current simulation: " + std::to_string(stats.groverOracleQueries),
        {x1, y + 20.0F},
        12U,
        UITheme::kTextPrimary
    );
    const std::string ratioText =
        stats.complexity.queryReductionRatio.has_value()
            ? ("Query reduction vs worst-case: " +
               UIComponents::formatFixed(*stats.complexity.queryReductionRatio, 2) + "x")
            : "Query reduction: N/A at r = 0 (or M = 0 / M = N)";
    UIComponents::drawText(
        target, font, ratioText, {x1, y + 38.0F}, 12U, UITheme::kCopperSoft
    );

    // Column 3: Classical Simulator Work Disclaimer
    UIComponents::drawText(
        target,
        font,
        "Classical Simulator Work  [O(r * N)]",
        {x2, y},
        12U,
        UITheme::kSecondaryCopper,
        false
    );
    UIComponents::drawText(
        target,
        font,
        "Amplitude updates performed: " + std::to_string(stats.classicalSimulatorWorkUnits) +
            "  (" + std::to_string(stats.currentIteration) + " x " +
            std::to_string(stats.searchSpaceSize) + ")",
        {x2, y + 20.0F},
        12U,
        UITheme::kTextPrimary
    );
    UIComponents::drawText(
        target,
        font,
        "Simulated on classical CPU (O(N)/step); shows query theory, not real-time speedup.",
        {x2, y + 38.0F},
        11U,
        UITheme::kTextSecondary
    );
}

} // namespace gsv
