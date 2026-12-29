#include "visualization/StatisticsPanel.h"

#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"

#include <string>

namespace gsv {

StatisticsPanel::StatisticsPanel() : panel_("Simulation Statistics") {}

void StatisticsPanel::setBounds(const sf::FloatRect& bounds) {
    panel_.setBounds(bounds);
}

sf::FloatRect StatisticsPanel::getBounds() const noexcept {
    return panel_.getBounds();
}

void StatisticsPanel::syncFromEngine(
    const QuantumRegister& quantumRegister,
    const SearchSpace& searchSpace,
    const GroverAlgorithm& grover,
    std::optional<MeasurementOutcome> lastMeasurement,
    std::optional<LinearSearchResult> lastClassicalSearch
) {
    snapshot_.qubits = searchSpace.getNumQubits();
    snapshot_.searchSpaceSize = searchSpace.getSize();
    snapshot_.markedTargetCount = searchSpace.getTargetCount();
    snapshot_.currentIteration = grover.getIterationCount();
    snapshot_.groverOracleQueries = grover.getOracleQueryCount();

    snapshot_.optimalIterations =
        TheoreticalModel::calculateOptimalIterations(searchSpace);
    snapshot_.theoreticalSuccessProbability =
        TheoreticalModel::calculateSuccessProbability(
            searchSpace,
            snapshot_.currentIteration
        );
    snapshot_.simulatedMarkedProbability =
        ProbabilityCalculator::calculateMarkedProbability(
            quantumRegister,
            searchSpace
        );

    snapshot_.complexity = ComplexityAnalyzer::analyze(grover);
    snapshot_.classicalWorstCaseQueries = snapshot_.complexity.classicalWorstCaseQueries;
    snapshot_.classicalAverageQueries = snapshot_.complexity.classicalAverageQueries;
    snapshot_.classicalSimulatorWorkUnits = snapshot_.complexity.classicalSimulatorWorkUnits;

    snapshot_.lastMeasurement = lastMeasurement;
    snapshot_.lastClassicalSearch = lastClassicalSearch;
}

const StatisticsSnapshot& StatisticsPanel::getSnapshot() const noexcept {
    return snapshot_;
}

void StatisticsPanel::draw(sf::RenderTarget& target, const sf::Font* font) const {
    panel_.draw(target, font);

    const sf::FloatRect content = panel_.getContentBounds();
    const float leftX = content.position.x;
    const float rightX = content.position.x + content.size.x;
    const float rowStep = 22.0F;
    float y = content.position.y;

    auto drawRow = [&](const std::string& label,
                       const std::string& value,
                       sf::Color valueColor = UITheme::kTextPrimary) {
        UIComponents::drawText(target, font, label, {leftX, y}, 13U, UITheme::kTextSecondary);
        UIComponents::drawRightAlignedText(target, font, value, {rightX, y}, 13U, valueColor, true);
        y += rowStep;
    };

    drawRow(
        "Qubits (n)  /  Search Space (N = 2^n):",
        std::to_string(snapshot_.qubits) + " qubits  |  N = " +
            std::to_string(snapshot_.searchSpaceSize)
    );
    drawRow(
        "Marked Targets (M):",
        std::to_string(snapshot_.markedTargetCount),
        UITheme::kTargetGreenBright
    );
    drawRow(
        "Current Iteration (r)  /  Approx. Optimal:",
        std::to_string(snapshot_.currentIteration) + "  /  " +
            std::to_string(snapshot_.optimalIterations),
        UITheme::kAccentCyan
    );
    drawRow(
        "Theoretical Success Probability P(r):",
        UIComponents::formatPercent(snapshot_.theoreticalSuccessProbability, 2) + " (" +
            UIComponents::formatFixed(snapshot_.theoreticalSuccessProbability, 5) + ")",
        UITheme::kAccentCyan
    );
    drawRow(
        "Simulated Marked-State Probability:",
        UIComponents::formatPercent(snapshot_.simulatedMarkedProbability, 2) + " (" +
            UIComponents::formatFixed(snapshot_.simulatedMarkedProbability, 5) + ")",
        UITheme::kTargetGreenBright
    );
    drawRow(
        "Grover Oracle Queries:",
        std::to_string(snapshot_.groverOracleQueries),
        UITheme::kAccentCyan
    );

    const std::string classicalQueryText =
        snapshot_.lastClassicalSearch.has_value()
            ? (std::to_string(snapshot_.lastClassicalSearch->queriesPerformed) +
               " checks (worst-case " +
               std::to_string(snapshot_.classicalWorstCaseQueries) + ")")
            : ("Worst: " + std::to_string(snapshot_.classicalWorstCaseQueries) +
               " | Avg: " + UIComponents::formatFixed(snapshot_.classicalAverageQueries, 1));
    drawRow("Classical Linear Search Queries:", classicalQueryText, UITheme::kWarningAmber);

    // Subtle divider before live outcome readouts (reuses persistent shape)
    dividerShape_.setSize({content.size.x, 1.0F});
    dividerShape_.setPosition({leftX, y + 2.0F});
    dividerShape_.setFillColor(UITheme::kGridLine);
    target.draw(dividerShape_);
    y += 10.0F;

    if (snapshot_.lastMeasurement.has_value()) {
        const MeasurementOutcome& m = *snapshot_.lastMeasurement;
        const std::string text =
            "State |" + std::to_string(m.measuredIndex) + ">  " +
            (m.isTarget ? "[TARGET HIT]" : "[Non-Target]") + "  (P=" +
            UIComponents::formatPercent(m.stateProbability, 2) + ")";
        drawRow(
            "Last Measurement:",
            text,
            m.isTarget ? UITheme::kTargetGreenBright : UITheme::kWarningAmber
        );
    } else {
        drawRow("Last Measurement:", "Click 'Measure' to sample register", UITheme::kTextMuted);
    }

    if (snapshot_.lastClassicalSearch.has_value()) {
        const LinearSearchResult& c = *snapshot_.lastClassicalSearch;
        const std::string text =
            c.found && c.foundIndex.has_value()
                ? ("Found |" + std::to_string(*c.foundIndex) + "> in " +
                   std::to_string(c.queriesPerformed) + " checks")
                : ("Not found after " + std::to_string(c.queriesPerformed) + " checks");
        drawRow(
            "Last Classical Scan:",
            text,
            c.found ? UITheme::kAccentCyan : UITheme::kDangerRed
        );
    } else {
        drawRow("Last Classical Scan:", "Click 'Run Classical Search'", UITheme::kTextMuted);
    }
}

} // namespace gsv
