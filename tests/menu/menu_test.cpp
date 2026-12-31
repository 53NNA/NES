#include "src/menu/menu.h"

#include <gtest/gtest.h>

#include "tests/end_to_end/picture.h"

namespace {

std::vector<Game> makeGames(int count) {
    std::vector<Game> games;
    for (int i = 1; i <= count; i++) {
        std::string name = "Game " + std::to_string(i);
        games.push_back({name, "roms/" + name + ".nes"});
    }
    return games;
}

Menu makeMenu(int games) {
    Menu menu;
    menu.setGames(makeGames(games));
    return menu;
}

// We looked at each of these pictures before writing down its checksum.
void expectPicture(const Menu& menu, const std::string& name, uint32_t checksum) {
    Frame frame = menu.draw();
    uint32_t actual = pictureChecksum(frame);
    if (actual != checksum) {
        ADD_FAILURE() << name << " looks different. Its checksum is 0x" << std::hex << actual
                      << ". See " << savePicture(frame, name);
    }
}

}  // namespace

TEST(Menu, StartsAtTheFirstGame) { EXPECT_EQ(makeMenu(3).selected()->name, "Game 1"); }

TEST(Menu, MovesAndWrapsAround) {
    Menu menu = makeMenu(3);
    for (std::string expected : {"Game 2", "Game 3", "Game 1", "Game 2"}) {
        menu.moveDown();
        EXPECT_EQ(menu.selected()->name, expected);
    }
    for (std::string expected : {"Game 1", "Game 3", "Game 2"}) {
        menu.moveUp();
        EXPECT_EQ(menu.selected()->name, expected);
    }
}

TEST(Menu, WorksWithoutGames) {
    Menu menu;
    menu.moveUp();
    menu.moveDown();
    EXPECT_EQ(menu.selected(), nullptr);
    menu.setGames({});
    EXPECT_EQ(menu.selected(), nullptr);
}

TEST(Menu, KeepsItsPlaceInANewList) {
    Menu menu = makeMenu(3);
    menu.moveDown();
    std::vector<Game> games = makeGames(3);
    games.insert(games.begin(), {"A new one", "roms/A new one.nes"});
    menu.setGames(games);
    EXPECT_EQ(menu.selected()->name, "Game 2");

    menu.setGames(makeGames(1));  // Game 2 is gone.
    EXPECT_EQ(menu.selected()->name, "Game 1");
}

TEST(Menu, FillsTheScreenWhenTheListGetsShorter) {
    Menu menu = makeMenu(25);
    for (int i = 0; i < 10; i++) {
        menu.moveUp();  // to the last game, and then up to the first one shown
    }
    ASSERT_EQ(menu.selected()->name, "Game 16");
    menu.setGames(makeGames(16));

    // Now it is the last one, with the games before it above.
    Menu expected = makeMenu(16);
    expected.moveUp();
    EXPECT_EQ(pictureChecksum(menu.draw()), pictureChecksum(expected.draw()));
}

TEST(Menu, MessageStaysUntilTheCursorMoves) {
    Menu menu = makeMenu(3);
    menu.setMessage("something went wrong");
    EXPECT_EQ(menu.message(), "something went wrong");
    menu.moveDown();
    EXPECT_EQ(menu.message(), "");
    menu.setMessage("again");
    menu.moveUp();
    EXPECT_EQ(menu.message(), "");
}

TEST(MenuPicture, FewGames) {
    std::vector<Game> games = makeGames(2);
    games.push_back({"A game with a very long name (World)", "long.nes"});
    Menu menu;
    menu.setGames(games);
    menu.moveDown();
    expectPicture(menu, "few_games", 0x5b2a3686);
}

TEST(MenuPicture, LongListsScroll) {
    Menu menu = makeMenu(25);
    expectPicture(menu, "scroll_top", 0xddcdb6f0);
    for (int i = 0; i < 12; i++) {
        menu.moveDown();
    }
    expectPicture(menu, "scroll_middle", 0x5fbed1b4);  // Game 13 is at the bottom.
    for (int i = 0; i < 10; i++) {
        menu.moveUp();
    }
    expectPicture(menu, "scroll_up", 0x2e5b2b08);  // Game 3 is at the top.
    for (int i = 0; i < 3; i++) {
        menu.moveUp();
    }
    expectPicture(menu, "scroll_end", 0x58db07a8);  // From the first to the last.
}

TEST(MenuPicture, NoGames) { expectPicture(Menu(), "no_games", 0x48938578); }

TEST(MenuPicture, Message) {
    Menu menu = makeMenu(12);
    menu.setMessage(
        "Game 1: the save file /a/very/long/folder/name/without/spaces.sav has 3 bytes");
    expectPicture(menu, "message", 0xc575e058);
}
