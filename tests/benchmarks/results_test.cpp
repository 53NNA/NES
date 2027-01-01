#include "benchmarks/results.h"

#include <gtest/gtest.h>

#include <sstream>

TEST(Results, SummarizesAllRuns) {
    std::vector<double> run;
    for (int i = 1; i <= 100; i++) {
        run.push_back(i);
    }
    Result result = summarize("game", {run, run});
    EXPECT_DOUBLE_EQ(result.mean, 50.5);
    EXPECT_DOUBLE_EQ(result.median, 51);
    EXPECT_DOUBLE_EQ(result.p95, 96);
    EXPECT_DOUBLE_EQ(result.p99, 100);
    EXPECT_DOUBLE_EQ(result.totalSeconds, 10.1);
    EXPECT_DOUBLE_EQ(result.spread, 0);
    EXPECT_NEAR(result.framesPerSecond(), 19.8, 0.01);
}

TEST(Results, SpreadShowsHowMuchTheRunsDiffer) {
    EXPECT_DOUBLE_EQ(summarize("game", {{9, 9}, {11, 11}}).spread, 10);
}

TEST(Results, CanBeSavedAndReadAgain) {
    std::stringstream file;
    writeResults(file, {summarize("one", {{1, 2}}), summarize("two", {{4}})});
    std::vector<Result> results = readResults(file);
    ASSERT_EQ(results.size(), 2u);
    EXPECT_EQ(results[0].game, "one");
    EXPECT_DOUBLE_EQ(results[0].mean, 1.5);
    EXPECT_DOUBLE_EQ(results[1].mean, 4);
}

TEST(Results, ComparesOnlyGamesInBothLists) {
    std::ostringstream out;
    printComparison(out, {summarize("one", {{8}}), summarize("old", {{1}})},
                    {summarize("one", {{2}}), summarize("new", {{1}})});
    EXPECT_NE(out.str().find("4.00x"), std::string::npos);
    EXPECT_EQ(out.str().find("old"), std::string::npos);
    EXPECT_EQ(out.str().find("new"), std::string::npos);
}
