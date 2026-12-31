#include "src/io/controller.h"

void Controller::setButton(Button button, bool pressed) {
    uint8_t bit = static_cast<uint8_t>(button);
    if (pressed) {
        buttons_ |= bit;
    } else {
        buttons_ &= ~bit;
    }
}

bool Controller::isPressed(Button button) const {
    return (buttons_ & static_cast<uint8_t>(button)) != 0;
}

void Controller::setStrobe(bool on) {
    // The register follows the buttons for as long as the strobe is on, so when
    // it turns off we need the buttons as they are at that moment.
    if (on || strobe_) {
        shiftRegister_ = buttons_;
    }
    strobe_ = on;
}

uint8_t Controller::read() {
    if (strobe_) {
        return buttons_ & 1;
    }
    uint8_t bit = shiftRegister_ & 1;
    // Ones move in from the left, which is why reads after the eighth give 1.
    shiftRegister_ = (shiftRegister_ >> 1) | 0x80;
    return bit;
}
