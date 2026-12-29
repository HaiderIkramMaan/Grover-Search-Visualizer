#include "algorithms/LinearSearch.h"
#include "core/SearchSpace.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <stdexcept>
#include <vector>

TEST(LinearSearchTests, FindsTargetAtFirstMiddleAndFinalIndices) {
    gsv::LinearSearch linear;

    // Best case: target at index 0 -> 1 check
    const auto firstResult = linear.searchSingleTarget(8U, 0U);
    EXPECT_TRUE(firstResult.found);
    ASSERT_TRUE(firstResult.foundIndex.has_value());
    EXPECT_EQ(*firstResult.foundIndex, 0U);
    EXPECT_EQ(firstResult.queriesPerformed, 1U);

    // Middle target: index 4 -> 5 checks
    const auto middleResult = linear.searchSingleTarget(8U, 4U);
    EXPECT_TRUE(middleResult.found);
    ASSERT_TRUE(middleResult.foundIndex.has_value());
    EXPECT_EQ(*middleResult.foundIndex, 4U);
    EXPECT_EQ(middleResult.queriesPerformed, 5U);

    // Worst case: final index N - 1 -> N checks
    const auto finalResult = linear.searchSingleTarget(8U, 7U);
    EXPECT_TRUE(finalResult.found);
    ASSERT_TRUE(finalResult.foundIndex.has_value());
    EXPECT_EQ(*finalResult.foundIndex, 7U);
    EXPECT_EQ(finalResult.queriesPerformed, 8U);

    // Cumulative counter: 1 + 5 + 8 = 14
    EXPECT_EQ(linear.getQueryCount(), 14U);
    linear.resetQueryCount();
    EXPECT_EQ(linear.getQueryCount(), 0U);
}

TEST(LinearSearchTests, ScansAllItemsWhenTargetIsMissing) {
    gsv::SearchSpace emptySpace(3U); // N = 8, M = 0
    gsv::LinearSearch linear;

    const auto result = linear.search(emptySpace);
    EXPECT_FALSE(result.found);
    EXPECT_FALSE(result.foundIndex.has_value());
    EXPECT_EQ(result.queriesPerformed, 8U);
    EXPECT_EQ(linear.getQueryCount(), 8U);
}

TEST(LinearSearchTests, StopsAtFirstMatchForMultipleTargets) {
    gsv::SearchSpace space(3U); // N = 8
    space.addTarget(3U);
    space.addTarget(5U);
    space.addTarget(7U); // M = 3 marked targets

    gsv::LinearSearch linear;
    const auto result = linear.search(space);

    // First marked index in 0..7 is 3 -> 4 checks (indices 0, 1, 2, 3)
    EXPECT_TRUE(result.found);
    ASSERT_TRUE(result.foundIndex.has_value());
    EXPECT_EQ(*result.foundIndex, 3U);
    EXPECT_EQ(result.queriesPerformed, 4U);
}

TEST(LinearSearchTests, SupportsCustomAndEmptyCandidateCollections) {
    gsv::SearchSpace space(3U); // N = 8
    space.addTarget(2U);
    space.addTarget(6U);

    gsv::LinearSearch linear;

    // Empty candidate collection performs 0 checks
    const auto emptyResult = linear.searchCandidates({}, space);
    EXPECT_FALSE(emptyResult.found);
    EXPECT_FALSE(emptyResult.foundIndex.has_value());
    EXPECT_EQ(emptyResult.queriesPerformed, 0U);

    // Custom order encounters target 6 on the 3rd check
    const std::vector<std::size_t> order{5U, 1U, 6U, 2U};
    const auto foundResult = linear.searchCandidates(order, space);
    EXPECT_TRUE(foundResult.found);
    ASSERT_TRUE(foundResult.foundIndex.has_value());
    EXPECT_EQ(*foundResult.foundIndex, 6U);
    EXPECT_EQ(foundResult.queriesPerformed, 3U);

    // Subset containing no marked targets checks all provided candidates
    const std::vector<std::size_t> missOrder{0U, 1U, 3U};
    const auto missResult = linear.searchCandidates(missOrder, space);
    EXPECT_FALSE(missResult.found);
    EXPECT_FALSE(missResult.foundIndex.has_value());
    EXPECT_EQ(missResult.queriesPerformed, 3U);
}

TEST(LinearSearchTests, RejectsInvalidTargetAndCandidateInputs) {
    gsv::LinearSearch linear;
    EXPECT_THROW(linear.searchSingleTarget(0U, 0U), std::invalid_argument);
    EXPECT_THROW(linear.searchSingleTarget(8U, 8U), std::out_of_range);

    gsv::SearchSpace space(3U); // Valid indices: 0..7
    space.addTarget(2U);
    EXPECT_THROW(
        linear.searchCandidates({0U, 8U}, space),
        std::out_of_range
    );
}
