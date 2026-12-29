#include "visualization/ProbabilityChart.h"

#include "analysis/ProbabilityCalculator.h"

#include <algorithm>
#include <numeric>
#include <string>

namespace gsv {

namespace {

void appendQuad(
    sf::VertexArray& vertices,
    float left,
    float top,
    float width,
    float height,
    sf::Color color
) {
    const float right = left + width;
    const float bottom = top + height;

    vertices.append(sf::Vertex{{left, top}, color});
    vertices.append(sf::Vertex{{right, top}, color});
    vertices.append(sf::Vertex{{right, bottom}, color});

    vertices.append(sf::Vertex{{left, top}, color});
    vertices.append(sf::Vertex{{right, bottom}, color});
    vertices.append(sf::Vertex{{left, bottom}, color});
}

void appendRectOutline(
    sf::VertexArray& lines,
    float left,
    float top,
    float width,
    float height,
    sf::Color color
) {
    const float right = left + width;
    const float bottom = top + height;

    lines.append(sf::Vertex{{left, top}, color});
    lines.append(sf::Vertex{{right, top}, color});

    lines.append(sf::Vertex{{right, top}, color});
    lines.append(sf::Vertex{{right, bottom}, color});

    lines.append(sf::Vertex{{right, bottom}, color});
    lines.append(sf::Vertex{{left, bottom}, color});

    lines.append(sf::Vertex{{left, bottom}, color});
    lines.append(sf::Vertex{{left, top}, color});
}

} // namespace

ProbabilityChart::ProbabilityChart() : panel_("Probability Distribution") {
    targetSwatchShape_.setSize({10.0F, 10.0F});
    targetSwatchShape_.setFillColor(UITheme::kSecondaryFlame);

    nonTargetSwatchShape_.setSize({10.0F, 10.0F});
    nonTargetSwatchShape_.setFillColor(UITheme::kAccentBlue);

    measuredSwatchShape_.setSize({10.0F, 10.0F});
    measuredSwatchShape_.setFillColor(sf::Color::Transparent);
    measuredSwatchShape_.setOutlineThickness(1.5F);
    measuredSwatchShape_.setOutlineColor(UITheme::kMeasuredGold);
}

void ProbabilityChart::setBounds(const sf::FloatRect& bounds) {
    panel_.setBounds(bounds);
    plotRect_ = computePlotRect();
    rebuildGeometry();
}

sf::FloatRect ProbabilityChart::getBounds() const noexcept {
    return panel_.getBounds();
}

void ProbabilityChart::syncFromEngine(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace,
    std::optional<std::size_t> lastMeasuredIndex
) {
    rawProbabilities_ =
        ProbabilityCalculator::calculateAllProbabilities(quantumRegister);
    totalMarkedProbability_ =
        ProbabilityCalculator::calculateMarkedProbability(quantumRegister, searchSpace);
    searchSpaceSize_ = quantumRegister.getNumStates();
    lastMeasuredIndex_ = lastMeasuredIndex;

    rebuildBars(searchSpace);
    if (hoveredBarIndex_.has_value() && *hoveredBarIndex_ >= bars_.size()) {
        hoveredBarIndex_.reset();
    }
    rebuildGeometry();
}

void ProbabilityChart::handleMouseMove(sf::Vector2f mousePos) noexcept {
    const std::optional<std::size_t> previousHover = hoveredBarIndex_;
    hoveredBarIndex_.reset();

    if (!bars_.empty() && plotRect_.size.x > 0.0F && plotRect_.contains(mousePos)) {
        const float relativeX = mousePos.x - plotRect_.position.x;
        const float slotWidth = plotRect_.size.x / static_cast<float>(bars_.size());
        if (slotWidth > 0.0F) {
            const auto index = static_cast<std::size_t>(relativeX / slotWidth);
            if (index < bars_.size()) {
                hoveredBarIndex_ = index;
            }
        }
    }

    if (hoveredBarIndex_ != previousHover) {
        rebuildGeometry();
    }
}

void ProbabilityChart::draw(sf::RenderTarget& target, const sf::Font* font) const {
    panel_.draw(target, font);

    const sf::FloatRect panelBounds = panel_.getBounds();
    const sf::FloatRect content = panel_.getContentBounds();

    // Header summary: Total Marked Probability + Legend
    const std::string markedBadge =
        "Total Marked P(success): " +
        UIComponents::formatPercent(totalMarkedProbability_, 2) +
        " (" + UIComponents::formatFixed(totalMarkedProbability_, 4) + ")";
    UIComponents::drawRightAlignedText(
        target,
        font,
        markedBadge,
        {panelBounds.position.x + panelBounds.size.x - UITheme::kPanelPadding,
         panelBounds.position.y + 6.0F},
        13U,
        UITheme::kTargetGreenBright,
        true
    );

    // Legend & Grouping / Hover status strip inside top of content (reuses persistent shapes)
    const float legendY = content.position.y;
    targetSwatchShape_.setPosition({content.position.x, legendY + 3.0F});
    target.draw(targetSwatchShape_);
    UIComponents::drawText(
        target, font, "Marked Target", {content.position.x + 15.0F, legendY}, 12U, UITheme::kTextSecondary
    );

    nonTargetSwatchShape_.setPosition({content.position.x + 118.0F, legendY + 3.0F});
    target.draw(nonTargetSwatchShape_);
    UIComponents::drawText(
        target, font, "Non-Target", {content.position.x + 133.0F, legendY}, 12U, UITheme::kTextSecondary
    );

    measuredSwatchShape_.setPosition({content.position.x + 215.0F, legendY + 3.0F});
    target.draw(measuredSwatchShape_);
    UIComponents::drawText(
        target, font, "Last Measured", {content.position.x + 230.0F, legendY}, 12U, UITheme::kTextSecondary
    );

    std::string rightInfo;
    sf::Color rightColor = UITheme::kTextMuted;
    if (hoveredBarIndex_.has_value() && *hoveredBarIndex_ < bars_.size()) {
        const ChartBar& bar = bars_[*hoveredBarIndex_];
        if (bar.startIndex == bar.endIndex) {
            rightInfo = "Inspect |" + std::to_string(bar.startIndex) + "> : P = " +
                        UIComponents::formatFixed(bar.probability, 5) + " (" +
                        UIComponents::formatPercent(bar.probability, 2) + ")";
        } else {
            rightInfo = "Bin [" + std::to_string(bar.startIndex) + ".." +
                        std::to_string(bar.endIndex) + "] : Sum P = " +
                        UIComponents::formatFixed(bar.probability, 5) + " (" +
                        UIComponents::formatPercent(bar.probability, 2) + ")";
        }
        if (bar.containsTarget) {
            rightInfo += " [TARGET]";
            rightColor = UITheme::kTargetGreenBright;
        } else {
            rightColor = UITheme::kAccentCyan;
        }
    } else if (grouped_) {
        rightInfo = "Grouped: " + std::to_string(bars_.size()) +
                    " lossless bins covering all " + std::to_string(searchSpaceSize_) +
                    " states (hover bar to inspect)";
    } else {
        rightInfo = "Showing all " + std::to_string(searchSpaceSize_) +
                    " basis states (hover any bar to inspect)";
    }
    UIComponents::drawRightAlignedText(
        target,
        font,
        rightInfo,
        {content.position.x + content.size.x, legendY},
        12U,
        rightColor
    );

    // Draw cached grid lines, bars, and highlights
    target.draw(gridVertices_);
    target.draw(barVertices_);
    target.draw(outlineVertices_);

    if (plotRect_.size.x <= 0.0F || plotRect_.size.y <= 0.0F) {
        return;
    }

    // Y-axis scale labels (0%, 25%, 50%, 75%, 100%)
    for (int step = 0; step <= 4; ++step) {
        const float fraction = static_cast<float>(step) * 0.25F;
        const float y = plotRect_.position.y + plotRect_.size.y * (1.0F - fraction);
        const std::string label = std::to_string(step * 25) + "%";
        UIComponents::drawRightAlignedText(
            target,
            font,
            label,
            {plotRect_.position.x - 8.0F, y - 7.0F},
            11U,
            UITheme::kTextSecondary
        );
    }

    if (bars_.empty()) {
        return;
    }

    const float slotWidth = plotRect_.size.x / static_cast<float>(bars_.size());
    const std::size_t indexStep =
        (bars_.size() <= 16U) ? 1U : (bars_.size() <= 32U ? 2U : 8U);

    for (std::size_t i = 0; i < bars_.size(); ++i) {
        const ChartBar& bar = bars_[i];
        const float centerX = plotRect_.position.x + (static_cast<float>(i) + 0.5F) * slotWidth;

        // X-axis index labels (show all when <= 16, strided cleanly otherwise, always show target when <= 32)
        const bool showIndex =
            (i % indexStep == 0U) || (i + 1U == bars_.size()) ||
            (bars_.size() <= 32U && bar.containsTarget);
        if (showIndex) {
            const std::string idxLabel = std::to_string(bar.startIndex);
            UIComponents::drawCenteredText(
                target,
                font,
                idxLabel,
                {centerX, plotRect_.position.y + plotRect_.size.y + 11.0F},
                11U,
                bar.containsTarget ? UITheme::kTargetGreenBright : UITheme::kTextSecondary,
                bar.containsTarget
            );
        }

        // Probability text labels directly above bars when N <= 16 (or for target bars when <= 32)
        if ((bars_.size() <= 16U) || (bars_.size() <= 32U && bar.containsTarget)) {
            const double clampedProb = std::clamp(bar.probability, 0.0, 1.0);
            const float barHeight = static_cast<float>(clampedProb) * plotRect_.size.y;
            const float labelY =
                std::max(plotRect_.position.y - 2.0F, plotRect_.position.y + plotRect_.size.y - barHeight - 10.0F);
            UIComponents::drawCenteredText(
                target,
                font,
                UIComponents::formatPercent(bar.probability, 1),
                {centerX, labelY},
                10U,
                bar.containsTarget ? UITheme::kTargetGreenBright : UITheme::kTextSecondary,
                bar.containsTarget
            );
        }
    }
}

std::size_t ProbabilityChart::getSearchSpaceSize() const noexcept {
    return searchSpaceSize_;
}

std::size_t ProbabilityChart::getDisplayedBarCount() const noexcept {
    return bars_.size();
}

bool ProbabilityChart::isGrouped() const noexcept {
    return grouped_;
}

double ProbabilityChart::getTotalMarkedProbability() const noexcept {
    return totalMarkedProbability_;
}

double ProbabilityChart::getDisplayedProbabilitySum() const noexcept {
    return std::accumulate(
        bars_.begin(),
        bars_.end(),
        0.0,
        [](double sum, const ChartBar& bar) { return sum + bar.probability; }
    );
}

const std::vector<double>& ProbabilityChart::getRawProbabilities() const noexcept {
    return rawProbabilities_;
}

const std::vector<ChartBar>& ProbabilityChart::getBars() const noexcept {
    return bars_;
}

std::optional<std::size_t> ProbabilityChart::getHoveredBarIndex() const noexcept {
    return hoveredBarIndex_;
}

void ProbabilityChart::rebuildBars(const SearchSpace& searchSpace) {
    bars_.clear();
    if (rawProbabilities_.empty()) {
        grouped_ = false;
        return;
    }

    const std::size_t n = rawProbabilities_.size();
    if (n <= kMaxDirectBars) {
        grouped_ = false;
        bars_.reserve(n);
        for (std::size_t i = 0; i < n; ++i) {
            ChartBar bar;
            bar.startIndex = i;
            bar.endIndex = i;
            bar.probability = rawProbabilities_[i];
            bar.containsTarget = searchSpace.isTarget(i);
            bar.containsMeasured =
                lastMeasuredIndex_.has_value() && (*lastMeasuredIndex_ == i);
            bars_.push_back(bar);
        }
        return;
    }

    // Lossless range grouping into 64 exhaustive bins covering [0, N)
    grouped_ = true;
    bars_.reserve(kMaxDirectBars);
    for (std::size_t bin = 0; bin < kMaxDirectBars; ++bin) {
        const std::size_t startIdx = (bin * n) / kMaxDirectBars;
        const std::size_t endExclusive = ((bin + 1U) * n) / kMaxDirectBars;
        if (startIdx >= endExclusive) {
            continue;
        }

        ChartBar bar;
        bar.startIndex = startIdx;
        bar.endIndex = endExclusive - 1U;
        for (std::size_t idx = startIdx; idx < endExclusive; ++idx) {
            bar.probability += rawProbabilities_[idx];
            if (searchSpace.isTarget(idx)) {
                bar.containsTarget = true;
            }
            if (lastMeasuredIndex_.has_value() && *lastMeasuredIndex_ == idx) {
                bar.containsMeasured = true;
            }
        }
        bars_.push_back(bar);
    }
}

sf::FloatRect ProbabilityChart::computePlotRect() const noexcept {
    const sf::FloatRect content = panel_.getContentBounds();
    constexpr float kLeftAxisMargin = 44.0F;
    constexpr float kRightMargin = 10.0F;
    constexpr float kTopLegendMargin = 26.0F;
    constexpr float kBottomAxisMargin = 24.0F;

    return sf::FloatRect{
        {content.position.x + kLeftAxisMargin, content.position.y + kTopLegendMargin},
        {std::max(0.0F, content.size.x - kLeftAxisMargin - kRightMargin),
         std::max(0.0F, content.size.y - kTopLegendMargin - kBottomAxisMargin)}
    };
}

void ProbabilityChart::rebuildGeometry() {
    gridVertices_.clear();
    barVertices_.clear();
    outlineVertices_.clear();

    if (plotRect_.size.x <= 1.0F || plotRect_.size.y <= 1.0F) {
        return;
    }

    const float left = plotRect_.position.x;
    const float right = plotRect_.position.x + plotRect_.size.x;
    const float top = plotRect_.position.y;
    const float bottom = plotRect_.position.y + plotRect_.size.y;

    // Horizontal grid lines at 0%, 25%, 50%, 75%, 100%
    for (int step = 0; step <= 4; ++step) {
        const float fraction = static_cast<float>(step) * 0.25F;
        const float y = bottom - plotRect_.size.y * fraction;
        const sf::Color lineColor = (step == 0) ? UITheme::kPanelBorder : UITheme::kGridLine;
        gridVertices_.append(sf::Vertex{{left, y}, lineColor});
        gridVertices_.append(sf::Vertex{{right, y}, lineColor});
    }

    // Vertical Y-axis line
    gridVertices_.append(sf::Vertex{{left, top}, UITheme::kPanelBorder});
    gridVertices_.append(sf::Vertex{{left, bottom}, UITheme::kPanelBorder});

    if (bars_.empty()) {
        return;
    }

    const float slotWidth = plotRect_.size.x / static_cast<float>(bars_.size());
    const float gap = std::clamp(slotWidth * 0.16F, 1.0F, 8.0F);
    const float barWidth = std::max(1.5F, slotWidth - gap);

    for (std::size_t i = 0; i < bars_.size(); ++i) {
        const ChartBar& bar = bars_[i];
        const double clampedProb = std::clamp(bar.probability, 0.0, 1.0);
        float barHeight = static_cast<float>(clampedProb) * plotRect_.size.y;
        if (bar.probability > 0.0 && barHeight < 2.0F) {
            barHeight = 2.0F;
        }

        const float barLeft = left + static_cast<float>(i) * slotWidth + gap * 0.5F;
        const float barTop = bottom - barHeight;

        const bool isHovered = hoveredBarIndex_.has_value() && (*hoveredBarIndex_ == i);
        sf::Color fillColor =
            bar.containsTarget ? UITheme::kSecondaryFlame : UITheme::kAccentBlue;
        if (isHovered) {
            fillColor =
                bar.containsTarget ? UITheme::kCopperSoft : UITheme::kSecondaryCopper;
        }

        appendQuad(barVertices_, barLeft, barTop, barWidth, barHeight, fillColor);

        if (bar.containsMeasured) {
            appendRectOutline(
                outlineVertices_,
                barLeft - 1.0F,
                std::max(top, barTop - 2.0F),
                barWidth + 2.0F,
                barHeight + 2.0F,
                UITheme::kMeasuredGold
            );
        } else if (isHovered) {
            appendRectOutline(
                outlineVertices_,
                barLeft,
                barTop,
                barWidth,
                barHeight,
                UITheme::kTextPrimary
            );
        }
    }
}

} // namespace gsv
