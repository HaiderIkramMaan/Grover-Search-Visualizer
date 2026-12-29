#include "analysis/ProbabilityCalculator.h"
#include "analysis/TheoreticalModel.h"
#include "visualization/Application.h"
#include "visualization/MainWindow.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <filesystem>

namespace {
constexpr double kTolerance = 1e-9;
} // namespace

TEST(VisualizationTests, HeadlessApplicationInitializesDefaultStateConsistently) {
    gsv::Application app(false, 42U);

    EXPECT_FALSE(app.isAutoRunning());
    EXPECT_FALSE(app.isExperimentRunning());
    EXPECT_EQ(app.getSearchSpace().getNumQubits(), gsv::constants::kDefaultQubits);
    EXPECT_EQ(app.getSearchSpace().getSize(), 16U);
    EXPECT_EQ(app.getSearchSpace().getTargetCount(), 1U);
    EXPECT_TRUE(app.getSearchSpace().isTarget(gsv::constants::kDefaultTargetIndex));
    EXPECT_EQ(app.getGrover().getIterationCount(), 0U);

    // Chart and StatisticsPanel agree with engine at r = 0
    const auto& chart = app.getProbabilityChart();
    const auto& stats = app.getStatisticsPanel().getSnapshot();
    EXPECT_EQ(chart.getDisplayedBarCount(), 16U);
    EXPECT_FALSE(chart.isGrouped());
    EXPECT_NEAR(chart.getTotalMarkedProbability(), 1.0 / 16.0, kTolerance);
    EXPECT_NEAR(chart.getDisplayedProbabilitySum(), 1.0, kTolerance);

    EXPECT_EQ(stats.qubits, 4U);
    EXPECT_EQ(stats.searchSpaceSize, 16U);
    EXPECT_EQ(stats.markedTargetCount, 1U);
    EXPECT_EQ(stats.currentIteration, 0U);
    EXPECT_EQ(stats.optimalIterations, 3U);
    EXPECT_NEAR(stats.theoreticalSuccessProbability, 1.0 / 16.0, kTolerance);
    EXPECT_NEAR(stats.simulatedMarkedProbability, 1.0 / 16.0, kTolerance);
}

TEST(VisualizationTests, NextIterationRunPauseAndResetActionsWorkCorrectly) {
    gsv::Application app(false, 42U);

    // Next Iteration: executes exactly 1 Grover step (N=16, M=1 -> P(1) = 0.47265625)
    app.handleAction(gsv::ControlAction::NextIteration);
    EXPECT_EQ(app.getGrover().getIterationCount(), 1U);
    EXPECT_EQ(app.getGrover().getOracleQueryCount(), 1U);
    EXPECT_NEAR(
        app.getProbabilityChart().getTotalMarkedProbability(),
        0.47265625,
        kTolerance
    );
    EXPECT_NEAR(
        app.getStatisticsPanel().getSnapshot().simulatedMarkedProbability,
        0.47265625,
        kTolerance
    );

    // Run + update(dt) advances automatically at controlled interval; Pause stops without losing state
    app.handleAction(gsv::ControlAction::Run);
    EXPECT_TRUE(app.isAutoRunning());

    app.update(gsv::constants::kAutoStepIntervalSeconds + 0.05F);
    EXPECT_EQ(app.getGrover().getIterationCount(), 2U);

    app.handleAction(gsv::ControlAction::Pause);
    EXPECT_FALSE(app.isAutoRunning());
    app.update(2.0F);
    EXPECT_EQ(app.getGrover().getIterationCount(), 2U); // State preserved while paused

    // Reset restores equal superposition & counters while preserving search space and targets
    app.handleAction(gsv::ControlAction::Reset);
    EXPECT_EQ(app.getGrover().getIterationCount(), 0U);
    EXPECT_EQ(app.getGrover().getOracleQueryCount(), 0U);
    EXPECT_EQ(app.getSearchSpace().getSize(), 16U);
    EXPECT_TRUE(app.getSearchSpace().isTarget(5U));
    EXPECT_NEAR(app.getProbabilityChart().getTotalMarkedProbability(), 1.0 / 16.0, kTolerance);
}

TEST(VisualizationTests, MeasureAndClassicalSearchActionsIntegrateWithEngine) {
    gsv::Application app(false, 123U);

    // Advance to optimal r = 3 (P ~ 96.13%)
    app.handleAction(gsv::ControlAction::NextIteration);
    app.handleAction(gsv::ControlAction::NextIteration);
    app.handleAction(gsv::ControlAction::NextIteration);

    app.handleAction(gsv::ControlAction::Measure);
    const auto& statsAfterMeasure = app.getStatisticsPanel().getSnapshot();
    ASSERT_TRUE(statsAfterMeasure.lastMeasurement.has_value());
    EXPECT_LT(statsAfterMeasure.lastMeasurement->measuredIndex, 16U);
    EXPECT_EQ(
        statsAfterMeasure.lastMeasurement->isTarget,
        app.getSearchSpace().isTarget(statsAfterMeasure.lastMeasurement->measuredIndex)
    );

    app.handleAction(gsv::ControlAction::RunClassicalSearch);
    const auto& statsAfterLinear = app.getStatisticsPanel().getSnapshot();
    ASSERT_TRUE(statsAfterLinear.lastClassicalSearch.has_value());
    EXPECT_TRUE(statsAfterLinear.lastClassicalSearch->found);
    ASSERT_TRUE(statsAfterLinear.lastClassicalSearch->foundIndex.has_value());
    EXPECT_EQ(*statsAfterLinear.lastClassicalSearch->foundIndex, 5U);
    EXPECT_EQ(statsAfterLinear.lastClassicalSearch->queriesPerformed, 6U);
}

TEST(VisualizationTests, ConfigurationChangesValidateAtomicallyAndSupportGroupedLargeSpaces) {
    gsv::Application app(false, 42U);
    app.handleAction(gsv::ControlAction::NextIteration);
    ASSERT_EQ(app.getGrover().getIterationCount(), 1U);

    // Invalid configuration must fail cleanly and leave current state intact
    EXPECT_FALSE(app.applyConfiguration(3U, "99"));
    EXPECT_EQ(app.getSearchSpace().getNumQubits(), 4U);
    EXPECT_EQ(app.getGrover().getIterationCount(), 1U);

    EXPECT_FALSE(app.applyConfiguration(13U, "0"));
    EXPECT_EQ(app.getSearchSpace().getNumQubits(), 4U);

    // Valid multi-target configuration resets counters cleanly
    EXPECT_TRUE(app.applyConfiguration(3U, "2, 5, 7"));
    EXPECT_EQ(app.getSearchSpace().getNumQubits(), 3U);
    EXPECT_EQ(app.getSearchSpace().getSize(), 8U);
    EXPECT_EQ(app.getSearchSpace().getTargetCount(), 3U);
    EXPECT_EQ(app.getGrover().getIterationCount(), 0U);
    EXPECT_EQ(app.getProbabilityChart().getDisplayedBarCount(), 8U);
    EXPECT_NEAR(app.getProbabilityChart().getTotalMarkedProbability(), 3.0 / 8.0, kTolerance);

    // Large search space (10 qubits, N = 1024): grouped lossless 64-bin view preserves total probability = 1.0
    EXPECT_TRUE(app.applyConfiguration(10U, "17, 512"));
    const auto& chart = app.getProbabilityChart();
    EXPECT_EQ(chart.getSearchSpaceSize(), 1024U);
    EXPECT_TRUE(chart.isGrouped());
    EXPECT_EQ(chart.getDisplayedBarCount(), gsv::ProbabilityChart::kMaxDirectBars);
    EXPECT_NEAR(chart.getDisplayedProbabilitySum(), 1.0, kTolerance);
    EXPECT_NEAR(chart.getTotalMarkedProbability(), 2.0 / 1024.0, kTolerance);
}

TEST(VisualizationTests, IncrementalExperimentsRunNonBlockingAndExportCSV) {
    gsv::Application app(false, 42U);

    // Experiment A (13 incremental steps)
    app.handleAction(gsv::ControlAction::RunExperimentA);
    EXPECT_TRUE(app.isExperimentRunning());
    int ticksA = 0;
    while (app.isExperimentRunning() && ticksA < 30) {
        app.update(0.016F);
        ++ticksA;
    }
    EXPECT_FALSE(app.isExperimentRunning());
    EXPECT_EQ(app.getLastExperimentRecords().size(), 13U);

    // Experiment B (4 incremental steps) + CSV export
    app.handleAction(gsv::ControlAction::RunExperimentB);
    EXPECT_TRUE(app.isExperimentRunning());

    int safetyTicks = 0;
    while (app.isExperimentRunning() && safetyTicks < 20) {
        app.update(0.016F);
        ++safetyTicks;
    }

    EXPECT_FALSE(app.isExperimentRunning());
    EXPECT_EQ(app.getLastExperimentRecords().size(), 4U);

    const std::filesystem::path tempCsv =
        std::filesystem::temp_directory_path() / "gsv_gui_exp_b_test.csv";
    std::error_code ec;
    std::filesystem::remove(tempCsv, ec);

    EXPECT_TRUE(app.exportLastExperimentCSV(tempCsv));
    EXPECT_TRUE(std::filesystem::exists(tempCsv));
    std::filesystem::remove(tempCsv, ec);

    // Experiment C (4 incremental steps)
    app.handleAction(gsv::ControlAction::RunExperimentC);
    EXPECT_TRUE(app.isExperimentRunning());
    int ticksC = 0;
    while (app.isExperimentRunning() && ticksC < 20) {
        app.update(0.016F);
        ++ticksC;
    }
    EXPECT_FALSE(app.isExperimentRunning());
    EXPECT_EQ(app.getLastExperimentRecords().size(), 4U);
}

TEST(VisualizationTests, QubitStepperActionsRespectBounds) {
    gsv::Application app(false, 42U);
    EXPECT_EQ(app.getControlPanel().getConfiguredQubits(), 4U);

    app.handleAction(gsv::ControlAction::IncrementQubits);
    EXPECT_EQ(app.getControlPanel().getConfiguredQubits(), 5U);

    app.handleAction(gsv::ControlAction::DecrementQubits);
    EXPECT_EQ(app.getControlPanel().getConfiguredQubits(), 4U);

    // Stepping down to 1 clamps cleanly at kMinGuiQubits
    for (int i = 0; i < 10; ++i) {
        app.handleAction(gsv::ControlAction::DecrementQubits);
    }
    EXPECT_EQ(app.getControlPanel().getConfiguredQubits(), gsv::constants::kMinGuiQubits);

    // Stepping up to 12 clamps cleanly at kMaxGuiQubits
    for (int i = 0; i < 20; ++i) {
        app.handleAction(gsv::ControlAction::IncrementQubits);
    }
    EXPECT_EQ(app.getControlPanel().getConfiguredQubits(), gsv::constants::kMaxGuiQubits);
}

TEST(VisualizationTests, ResponsiveLayoutProducesNonOverlappingRegionsAcrossSizes) {
    for (const sf::Vector2u sz : {sf::Vector2u{960U, 680U}, sf::Vector2u{1360U, 860U}, sf::Vector2u{1920U, 1080U}}) {
        const gsv::LayoutRegions r = gsv::MainWindow::computeLayout(sz);
        EXPECT_GT(r.chartRect.size.x, 100.0F);
        EXPECT_GT(r.chartRect.size.y, 150.0F);
        EXPECT_GT(r.controlRect.size.x, 200.0F);
        EXPECT_GT(r.statsRect.size.x, 200.0F);
        EXPECT_GT(r.comparisonRect.size.y, 80.0F);
        // ControlPanel (left) does not overlap StatisticsPanel (right)
        EXPECT_LT(r.controlRect.position.x + r.controlRect.size.x, r.statsRect.position.x);
        // Chart (top) does not overlap middle panels
        EXPECT_LT(r.chartRect.position.y + r.chartRect.size.y, r.controlRect.position.y);
    }
}
