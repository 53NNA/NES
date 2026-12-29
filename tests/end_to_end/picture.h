#pragma once

#include <cstdint>
#include <string>

#include "src/ppu/frame.h"

// A number that stands for the whole picture. If one pixel changes, so does the
// checksum.
uint32_t pictureChecksum(const Frame& frame);

// Saves the picture as an image where Bazel collects the files of a test, and
// returns its path. It is a PPM file, which most image viewers can open.
std::string savePicture(const Frame& frame, const std::string& name);
