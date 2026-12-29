#include "src/apu/mixer.h"

#include <vector>

namespace {

constexpr int kVolumes = 16;     // pulse, triangle and noise: 0-15
constexpr int kDmcLevels = 128;  // DMC: 0-127

// These formulas are from the NESdev wiki, made from measurements of real chips.
float pulseLevel(int bothPulses) {
    return bothPulses == 0 ? 0 : 95.88f / (8128.0f / bothPulses + 100);
}

float otherLevel(int triangle, int noise, int dmc) {
    float sum = triangle / 8227.0f + noise / 12241.0f + dmc / 22638.0f;
    return sum == 0 ? 0 : 159.79f / (1 / sum + 100);
}

// We need a result 1.8 million times per second, so work them all out once.
std::vector<float> makePulseTable() {
    std::vector<float> table;
    for (int i = 0; i < 2 * kVolumes; i++) {
        table.push_back(pulseLevel(i));
    }
    return table;
}

std::vector<float> makeOtherTable() {
    std::vector<float> table;
    for (int triangle = 0; triangle < kVolumes; triangle++) {
        for (int noise = 0; noise < kVolumes; noise++) {
            for (int dmc = 0; dmc < kDmcLevels; dmc++) {
                table.push_back(otherLevel(triangle, noise, dmc));
            }
        }
    }
    return table;
}

const std::vector<float> kPulseTable = makePulseTable();
const std::vector<float> kOtherTable = makeOtherTable();

}  // namespace

float mix(int pulse1, int pulse2, int triangle, int noise, int dmc) {
    int other = (triangle * kVolumes + noise) * kDmcLevels + dmc;
    return kPulseTable[pulse1 + pulse2] + kOtherTable[other];
}
