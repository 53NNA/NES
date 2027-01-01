// Plays a scenario and prints a line of numbers for every frame. Two versions of
// the emulator behave the same if they print the same lines. See scripts/compare-replays.sh.
//
//   replay <scenario> <rom folder> <frames> [options]
//     --step          use Console::step(), and also check every single instruction
//     --random SEED   press random buttons once the scenario's setup is over
//     --picture FILE  save the last picture

#include <cinttypes>
#include <cstdio>
#include <exception>
#include <fstream>
#include <iostream>
#include <random>
#include <string>

#include "benchmarks/scenario.h"
#include "benchmarks/state_hash.h"
#include "src/cartridge/ines_loader.h"
#include "src/ppu/colors.h"

namespace {

// Like Console::runFrame(), but returns a hash of where the program was, and when.
uint64_t stepFrame(Console& console) {
    Hash trace;
    uint64_t finished = console.ppu().finishedPictures();
    while (console.ppu().finishedPictures() == finished) {
        int cycles = console.step();
        trace.addNumber(console.cpu().reg.pc);
        trace.addNumber(cycles);
    }
    return trace.value();
}

void pressRandomButtons(Console& console, std::mt19937& random) {
    for (int bit = 0; bit < 8; bit++) {
        if (random() % 20 == 0) {
            Button button = static_cast<Button>(1 << bit);
            console.controller1().setButton(button, random() % 2 == 0);
        }
    }
}

void savePicture(const Frame& frame, const std::string& path) {
    std::ofstream file(path, std::ios::binary);
    file << "P6 " << kFrameWidth << " " << kFrameHeight << " 255\n";
    for (int y = 0; y < kFrameHeight; y++) {
        for (int x = 0; x < kFrameWidth; x++) {
            Rgb color = toRgb(frame.at(x, y));
            file.put(color.red).put(color.green).put(color.blue);
        }
    }
}

int run(int argc, char** argv) {
    if (argc < 4) {
        std::cerr << "usage: replay <scenario> <rom folder> <frames> [--step] [--random SEED] "
                     "[--picture FILE]\n";
        return 2;
    }
    Scenario scenario = loadScenario(argv[1]);
    int frames = std::stoi(argv[3]);
    bool useSteps = false;
    bool useRandom = false;
    std::mt19937 random;
    std::string picture;
    for (int i = 4; i < argc; i++) {
        std::string option = argv[i];
        if (option == "--step") {
            useSteps = true;
        } else if (option == "--random" && i + 1 < argc) {
            useRandom = true;
            random.seed(std::stoul(argv[++i]));
        } else if (option == "--picture" && i + 1 < argc) {
            picture = argv[++i];
        } else {
            std::cerr << "unknown option: " << option << "\n";
            return 2;
        }
    }

    Console console(loadInesFile(std::string(argv[2]) + "/" + scenario.rom));
    for (int frame = 0; frame < frames; frame++) {
        if (useRandom && frame >= scenario.setupFrames) {
            pressRandomButtons(console, random);
        } else {
            scenario.pressButtons(console, frame);
        }
        uint64_t trace = 0;
        if (useSteps) {
            trace = stepFrame(console);
        } else {
            console.runFrame();
        }
        StateHashes now = hashState(console, console.takeSamples());
        std::printf("%d picture %016" PRIx64 " sound %016" PRIx64 " cpu %016" PRIx64
                    " memory %016" PRIx64 " ppu %016" PRIx64 " trace %016" PRIx64 "\n",
                    frame, now.picture, now.sound, now.cpu, now.memory, now.ppu, trace);
    }
    if (!picture.empty()) {
        savePicture(console.frame(), picture);
    }
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    try {
        return run(argc, argv);
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << std::endl;
        return 1;
    }
}
