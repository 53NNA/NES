#include "tests/end_to_end/picture.h"

#include <cstdlib>
#include <fstream>

#include "src/ppu/colors.h"

uint32_t pictureChecksum(const Frame& frame) {
    uint32_t checksum = 2166136261u;  // The FNV-1a algorithm
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            checksum = (checksum ^ frame.at(x, y)) * 16777619u;
        }
    }
    return checksum;
}

std::string savePicture(const Frame& frame, const std::string& name) {
    const char* folder = std::getenv("TEST_UNDECLARED_OUTPUTS_DIR");
    std::string path = std::string(folder != nullptr ? folder : ".") + "/" + name + ".ppm";
    std::ofstream file(path, std::ios::binary);
    file << "P6 " << kFrameWidth << " " << kFrameHeight << " 255\n";
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            Rgb color = toRgb(frame.at(x, y));
            file.put(static_cast<char>(color.red));
            file.put(static_cast<char>(color.green));
            file.put(static_cast<char>(color.blue));
        }
    }
    return path;
}
