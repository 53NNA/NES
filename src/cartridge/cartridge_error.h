#pragma once

#include <stdexcept>

// Thrown when a cartridge cannot be loaded. what() says why, in plain words.
class CartridgeError : public std::runtime_error {
  public:
    using std::runtime_error::runtime_error;
};
