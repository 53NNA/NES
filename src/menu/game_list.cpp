#include "src/menu/game_list.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <system_error>

namespace {

std::string toLowercase(std::string text) {
    for (char& c : text) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return text;
}

// "Zelda" and "zelda" belong next to each other, so capitals only matter if the
// names are otherwise the same.
bool comesFirst(const Game& a, const Game& b) {
    std::string lowercaseA = toLowercase(a.name);
    std::string lowercaseB = toLowercase(b.name);
    return lowercaseA != lowercaseB ? lowercaseA < lowercaseB : a.name < b.name;
}

}  // namespace

std::vector<Game> findGames(const std::string& folder) {
    std::vector<Game> games;
    std::error_code error;  // Without this, a missing folder would throw.
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
        const std::filesystem::path& path = entry.path();
        if (entry.is_regular_file(error) && toLowercase(path.extension().string()) == ".nes") {
            games.push_back({path.stem().string(), path.string()});
        }
    }
    std::sort(games.begin(), games.end(), comesFirst);
    return games;
}
