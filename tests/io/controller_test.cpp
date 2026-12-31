#include "src/io/controller.h"

#include <gtest/gtest.h>

#include <vector>

namespace {

// Turns the strobe on and off, which takes a snapshot of the buttons.
void strobe(Controller& controller) {
    controller.setStrobe(true);
    controller.setStrobe(false);
}

std::vector<int> readBits(Controller& controller, int count) {
    std::vector<int> bits;
    for (int i = 0; i < count; i++) {
        bits.push_back(controller.read());
    }
    return bits;
}

}  // namespace

TEST(Controller, ReportsNothingPressed) {
    Controller controller;
    strobe(controller);
    EXPECT_EQ(readBits(controller, 8), std::vector<int>(8, 0));
}

TEST(Controller, ReportsEachButtonInOrder) {
    const std::vector<Button> order = {Button::A,  Button::B,    Button::Select, Button::Start,
                                       Button::Up, Button::Down, Button::Left,   Button::Right};
    for (size_t i = 0; i < order.size(); i++) {
        SCOPED_TRACE(i);
        Controller controller;
        controller.setButton(order[i], true);
        strobe(controller);
        std::vector<int> expected(8, 0);
        expected[i] = 1;
        EXPECT_EQ(readBits(controller, 8), expected);
    }
}

TEST(Controller, ReportsSeveralButtonsAtOnce) {
    Controller controller;
    controller.setButton(Button::B, true);
    controller.setButton(Button::Start, true);
    controller.setButton(Button::Right, true);
    strobe(controller);
    EXPECT_EQ(readBits(controller, 8), (std::vector<int>{0, 1, 0, 1, 0, 0, 0, 1}));
}

TEST(Controller, ReleasingAButtonLeavesTheOthersPressed) {
    Controller controller;
    controller.setButton(Button::A, true);
    controller.setButton(Button::B, true);
    controller.setButton(Button::A, false);
    strobe(controller);
    EXPECT_EQ(readBits(controller, 8), (std::vector<int>{0, 1, 0, 0, 0, 0, 0, 0}));
}

TEST(Controller, GivesOnesAfterTheEighthRead) {
    Controller controller;
    strobe(controller);
    readBits(controller, 8);
    EXPECT_EQ(readBits(controller, 20), std::vector<int>(20, 1));
}

TEST(Controller, KeepsReportingButtonAWhileTheStrobeIsOn) {
    Controller controller;
    controller.setStrobe(true);
    EXPECT_EQ(readBits(controller, 3), (std::vector<int>{0, 0, 0}));
    controller.setButton(Button::A, true);
    EXPECT_EQ(readBits(controller, 3), (std::vector<int>{1, 1, 1}));

    // Those reads did not use up any buttons.
    controller.setStrobe(false);
    EXPECT_EQ(readBits(controller, 8), (std::vector<int>{1, 0, 0, 0, 0, 0, 0, 0}));
}

TEST(Controller, SnapshotIsTakenWhenTheStrobeTurnsOff) {
    Controller controller;
    controller.setStrobe(true);
    controller.setButton(Button::B, true);  // still counts
    controller.setStrobe(false);
    controller.setButton(Button::Select, true);  // too late
    EXPECT_EQ(readBits(controller, 8), (std::vector<int>{0, 1, 0, 0, 0, 0, 0, 0}));

    strobe(controller);
    EXPECT_EQ(readBits(controller, 8), (std::vector<int>{0, 1, 1, 0, 0, 0, 0, 0}));
}

TEST(Controller, TurningTheStrobeOffTwiceDoesNotReload) {
    Controller controller;
    controller.setButton(Button::A, true);
    strobe(controller);
    EXPECT_EQ(controller.read(), 1);
    controller.setStrobe(false);
    EXPECT_EQ(controller.read(), 0);  // B, not A again
}

TEST(Controller, KnowsWhichButtonsArePressed) {
    Controller controller;
    controller.setButton(Button::Start, true);
    controller.setButton(Button::Right, true);
    EXPECT_TRUE(controller.isPressed(Button::Start));
    EXPECT_TRUE(controller.isPressed(Button::Right));
    EXPECT_FALSE(controller.isPressed(Button::Select));
    controller.setButton(Button::Start, false);
    EXPECT_FALSE(controller.isPressed(Button::Start));
}
