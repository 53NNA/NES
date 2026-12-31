#pragma once

#include <cstdint>

// Each button is one bit, in the order the controller reports them.
enum class Button : uint8_t {
    A = 1 << 0,
    B = 1 << 1,
    Select = 1 << 2,
    Start = 1 << 3,
    Up = 1 << 4,
    Down = 1 << 5,
    Left = 1 << 6,
    Right = 1 << 7,
};

// A standard NES controller.
//
// It has 8 buttons but only one data wire, so it reports them one at a time.
// Inside is an 8-bit shift register. The program:
//
//   1. turns the strobe on, which copies all the buttons into the register
//   2. turns the strobe off, which keeps that copy
//   3. reads 8 times: each read gives the next button and shifts the register
class Controller {
  public:
    // Called by whatever handles the player's input.
    void setButton(Button button, bool pressed);

    // Is the player pressing this button right now? The program in the console
    // cannot ask this. It has to use the strobe and read().
    bool isPressed(Button button) const;

    void setStrobe(bool on);

    // Returns 1 if the next button is pressed, or 0 if not. While the strobe is
    // on this is always button A, because the register keeps being reloaded.
    // After all 8 buttons it is always 1.
    uint8_t read();

  private:
    uint8_t buttons_ = 0;  // what the player is pressing right now
    uint8_t shiftRegister_ = 0;
    bool strobe_ = false;
};
