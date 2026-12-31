#pragma once

#include <string>
#include <vector>

#include "src/menu/game_list.h"
#include "src/ppu/frame.h"

// The list of games that the player chooses from. It only knows what to show. App
// decides which keys move the cursor and what happens with the chosen game.
class Menu {
  public:
    // Replaces the list. The cursor stays on the same game if it is still there.
    void setGames(std::vector<Game> games);

    // Moves the cursor. After the last game comes the first one again.
    void moveUp();
    void moveDown();

    // The game at the cursor, or nullptr if there are no games.
    const Game* selected() const;

    // Shows a message below the list, such as why a game did not start. It goes
    // away when the cursor moves. An empty text removes it.
    void setMessage(const std::string& message);
    const std::string& message() const;

    Frame draw() const;

  private:
    void moveTo(int index);

    std::vector<Game> games_;
    int cursor_ = 0;
    int firstShown_ = 0;  // Long lists do not fit, so they scroll.
    std::string message_;
};
