#include "src/menu/game_list.h"

#include <gtest/gtest.h>

#include "tests/save/temporary_folder.h"

namespace {

std::vector<std::string> namesIn(const std::string& folder) {
    std::vector<std::string> names;
    for (const Game& game : findGames(folder)) {
        names.push_back(game.name);
    }
    return names;
}

}  // namespace

TEST(GameList, FindsGamesSortedByName) {
    TemporaryFolder folder;
    for (std::string name : {"b", "a", "Zelda", "mario", "c 2", "C"}) {
        folder.write("roms/" + name + ".nes", {1});
    }
    EXPECT_EQ(namesIn(folder.path("roms")),
              (std::vector<std::string>{"a", "b", "C", "c 2", "mario", "Zelda"}));
}

TEST(GameList, KnowsWhereTheGameIs) {
    TemporaryFolder folder;
    folder.write("roms/Mr. X (World).nes", {1});
    std::vector<Game> games = findGames(folder.path("roms"));
    ASSERT_EQ(games.size(), 1u);
    EXPECT_EQ(games[0].name, "Mr. X (World)");
    EXPECT_EQ(games[0].path, folder.path("roms/Mr. X (World).nes"));
}

TEST(GameList, IgnoresEverythingElse) {
    TemporaryFolder folder;
    folder.write("roms/capitals.NES", {1});
    folder.write("roms/notes.txt", {1});
    folder.write("roms/nes", {1});
    folder.write("roms/.gitkeep", {1});
    folder.write("roms/folder.nes/inside.nes", {1});
    EXPECT_EQ(namesIn(folder.path("roms")), std::vector<std::string>{"capitals"});
}

TEST(GameList, NoGames) {
    TemporaryFolder folder;
    folder.write("roms/.gitkeep", {1});
    EXPECT_TRUE(findGames(folder.path("roms")).empty());
    EXPECT_TRUE(findGames(folder.path("no_such_folder")).empty());
}
