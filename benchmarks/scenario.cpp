#include "benchmarks/scenario.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

namespace {

const std::map<std::string, Button> kButtons = {
    {"A", Button::A},         {"B", Button::B},         {"Select", Button::Select},
    {"Start", Button::Start}, {"Up", Button::Up},       {"Down", Button::Down},
    {"Left", Button::Left},   {"Right", Button::Right},
};

Button buttonNamed(const std::string& name) {
    auto found = kButtons.find(name);
    if (found == kButtons.end()) {
        throw std::runtime_error("there is no button called '" + name + "'");
    }
    return found->second;
}

}  // namespace

void Scenario::pressButtons(Console& console, int frame) const {
    for (const auto& [name, button] : kButtons) {
        bool pressed = false;
        for (const ButtonPress& press : presses) {
            if (press.button == button && frame >= press.first && frame < press.last) {
                pressed = true;
            }
        }
        console.controller1().setButton(button, pressed);
    }
}

Scenario parseScenario(std::istream& text) {
    Scenario scenario;
    std::string line;
    while (std::getline(text, line)) {
        std::istringstream words(line);
        std::string command;
        if (!(words >> command) || command[0] == '#') {
            continue;
        }

        std::string button;
        int first = 0;
        int last = 0;
        int every = 0;
        int hold = 0;
        if (command == "rom") {
            // The name can contain spaces.
            std::getline(words >> std::ws, scenario.rom);
        } else if (command == "setup") {
            words >> scenario.setupFrames;
        } else if (command == "press") {
            words >> button >> first >> last;
            scenario.presses.push_back({buttonNamed(button), first, last});
        } else if (command == "repeat") {
            words >> button >> first >> last >> every >> hold;
            if (every <= 0) {
                throw std::runtime_error("cannot understand: " + line);
            }
            for (int frame = first; frame < last; frame += every) {
                scenario.presses.push_back({buttonNamed(button), frame, frame + hold});
            }
        } else {
            throw std::runtime_error("cannot understand: " + line);
        }
        if (words.fail()) {
            throw std::runtime_error("cannot understand: " + line);
        }
    }
    if (scenario.rom.empty()) {
        throw std::runtime_error("the scenario does not say which rom to use");
    }
    return scenario;
}

Scenario loadScenario(const std::string& path) {
    std::ifstream file(path);
    if (!file) {
        throw std::runtime_error("cannot open " + path);
    }
    return parseScenario(file);
}

std::vector<std::string> findScenarios(const std::string& folder) {
    std::vector<std::string> paths;
    for (const auto& entry : std::filesystem::directory_iterator(folder)) {
        if (entry.path().extension() == ".txt") {
            paths.push_back(entry.path().string());
        }
    }
    std::sort(paths.begin(), paths.end());
    return paths;
}
