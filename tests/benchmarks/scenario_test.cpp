#include "benchmarks/scenario.h"

#include <gtest/gtest.h>

#include <sstream>
#include <stdexcept>

#include "tests/mapper/test_cartridge.h"

namespace {

Scenario parse(const std::string& text) {
    std::istringstream stream(text);
    return parseScenario(stream);
}

}  // namespace

TEST(Scenario, ReadsTheRomAndTheSetup) {
    Scenario scenario = parse("# A comment\n\nrom My Game (USA).nes\nsetup 120\n");
    EXPECT_EQ(scenario.rom, "My Game (USA).nes");
    EXPECT_EQ(scenario.setupFrames, 120);
    EXPECT_TRUE(scenario.presses.empty());
}

TEST(Scenario, HoldsAButtonFromTheFirstFrameUpToTheLast) {
    Scenario scenario = parse("rom a.nes\npress Start 10 12\n");
    Console console(makeCartridge(1, 1));
    for (int frame : {9, 10, 11, 12}) {
        scenario.pressButtons(console, frame);
        EXPECT_EQ(console.controller1().isPressed(Button::Start), frame == 10 || frame == 11)
            << frame;
        EXPECT_FALSE(console.controller1().isPressed(Button::A));
    }
}

TEST(Scenario, RepeatsAPress) {
    Scenario scenario = parse("rom a.nes\nrepeat A 100 130 10 3\n");
    ASSERT_EQ(scenario.presses.size(), 3u);
    EXPECT_EQ(scenario.presses[2].first, 120);
    EXPECT_EQ(scenario.presses[2].last, 123);
}

TEST(Scenario, RejectsMistakes) {
    EXPECT_THROW(parse(""), std::runtime_error);
    EXPECT_THROW(parse("rom a.nes\njump 1 2\n"), std::runtime_error);
    EXPECT_THROW(parse("rom a.nes\npress Turbo 1 2\n"), std::runtime_error);
    EXPECT_THROW(parse("rom a.nes\npress A 1\n"), std::runtime_error);
    EXPECT_THROW(parse("rom a.nes\nrepeat A 1 5 0 1\n"), std::runtime_error);
}
