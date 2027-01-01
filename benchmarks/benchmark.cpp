// Measures Console::runFrame() while it plays real games. There is no window, no
// speaker and no waiting, and nothing is read from or written to the disk.
//
//   benchmark <scenario folder> <rom folder> [options]
//     --runs N        how often to play each game (5)
//     --frames N      how many frames to measure in each run (3000)
//     --only GAME     just this one
//     --save FILE     write the results to a file
//     --compare FILE  compare with results that were saved before

#include <chrono>
#include <exception>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "benchmarks/results.h"
#include "benchmarks/scenario.h"
#include "benchmarks/state_hash.h"
#include "src/cartridge/ines_loader.h"

namespace {

using Timer = std::chrono::steady_clock;

constexpr int kWarmUpFrames = 300;

struct Options {
    std::string scenarioFolder;
    std::string romFolder;
    int runs = 5;
    int frames = 3000;
    std::string only;
    std::string save;
    std::string compare;
};

// Plays one game from the start and returns the time of each measured frame.
// `check` becomes a number that depends on everything the emulator produced. Since
// we use that number, the compiler cannot leave any of the work out.
std::vector<double> playOnce(const Scenario& scenario, const Cartridge& cartridge, int frames,
                             uint64_t& check) {
    Console console(cartridge);  // without a save file
    Hash hash;
    std::vector<double> times;
    times.reserve(frames);

    int firstMeasured = scenario.setupFrames + kWarmUpFrames;
    for (int frame = 0; frame < firstMeasured + frames; frame++) {
        scenario.pressButtons(console, frame);

        Timer::time_point start = Timer::now();
        console.runFrame();
        Timer::time_point end = Timer::now();

        // Not measured, but a real player needs the sound of every frame too.
        std::vector<float> samples = console.takeSamples();
        hash.add(samples.data(), samples.size() * sizeof(float));
        if (frame >= firstMeasured) {
            times.push_back(std::chrono::duration<double, std::milli>(end - start).count());
        }
    }
    StateHashes state = hashState(console, {});
    for (uint64_t part : {state.picture, state.cpu, state.memory, state.ppu}) {
        hash.addNumber(part);
    }
    check = hash.value();
    return times;
}

Result measure(const std::string& game, const Scenario& scenario, const Options& options) {
    Cartridge cartridge = loadInesFile(options.romFolder + "/" + scenario.rom);
    std::vector<std::vector<double>> runs;
    uint64_t firstCheck = 0;
    for (int i = 0; i < options.runs; i++) {
        uint64_t check = 0;
        runs.push_back(playOnce(scenario, cartridge, options.frames, check));
        if (i == 0) {
            firstCheck = check;
        } else if (check != firstCheck) {
            throw std::runtime_error(game + " did not do the same in every run");
        }
    }
    std::cerr << game << " done, check " << std::hex << firstCheck << std::dec << std::endl;
    return summarize(game, runs);
}

Options parseOptions(int argc, char** argv) {
    Options options;
    std::vector<std::string> folders;
    for (int i = 1; i < argc; i++) {
        std::string word = argv[i];
        if (word.rfind("--", 0) != 0) {
            folders.push_back(word);
            continue;
        }
        if (i + 1 == argc) {
            throw std::runtime_error(word + " needs a value");
        }
        std::string value = argv[++i];
        if (word == "--runs") {
            options.runs = std::stoi(value);
        } else if (word == "--frames") {
            options.frames = std::stoi(value);
        } else if (word == "--only") {
            options.only = value;
        } else if (word == "--save") {
            options.save = value;
        } else if (word == "--compare") {
            options.compare = value;
        } else {
            throw std::runtime_error("unknown option " + word);
        }
    }
    if (folders.size() != 2 || options.runs < 1 || options.frames < 1) {
        throw std::runtime_error("usage: benchmark <scenario folder> <rom folder> [options]");
    }
    options.scenarioFolder = folders[0];
    options.romFolder = folders[1];
    return options;
}

void run(const Options& options) {
    std::vector<Result> results;
    for (const std::string& path : findScenarios(options.scenarioFolder)) {
        std::string game = std::filesystem::path(path).stem().string();
        Scenario scenario = loadScenario(path);
        if (!options.only.empty() && game != options.only) {
            continue;
        }
        if (!std::filesystem::exists(options.romFolder + "/" + scenario.rom)) {
            std::cerr << game << " skipped: there is no " << scenario.rom << std::endl;
            continue;
        }
        results.push_back(measure(game, scenario, options));
    }
    if (results.empty()) {
        throw std::runtime_error("there was no game to play");
    }

    printResults(std::cout, results);
    if (!options.compare.empty()) {
        std::ifstream file(options.compare);
        if (!file) {
            throw std::runtime_error("cannot open " + options.compare);
        }
        std::cout << "\nCompared with " << options.compare << ":\n";
        printComparison(std::cout, readResults(file), results);
    }
    if (!options.save.empty()) {
        std::ofstream file(options.save);
        writeResults(file, results);
        if (!file) {
            throw std::runtime_error("cannot write " + options.save);
        }
    }
}

}  // namespace

int main(int argc, char** argv) {
    try {
        run(parseOptions(argc, argv));
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << std::endl;
        return 1;
    }
    return 0;
}
