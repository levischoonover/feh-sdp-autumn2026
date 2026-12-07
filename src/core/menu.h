#ifndef MENU_H
#define MENU_H

#include "game.h"

namespace Menu {

// Draws the main menu and keeps re-offering it until the player leaves
// through PLAY GAME, RESET, or QUIT.
//
// Args:
//   game: the game state shown on the statistics page and wiped by
//         RESET.
//
// Returns: true when RESET was chosen, so the caller can rebuild the
//          game state from the wiped save; false when PLAY GAME was
//          chosen.
//
// Author: Ryan Lin.
bool MainMenu(const Game& game);

// Pause menu overlay with RESUME and BACK. BACK opens the main menu.
//
// Args:
//   game: the game state passed on to the main menu.
//
// Returns: true when the session ended by choosing RESET (reached
//          through the main menu opened by BACK); false when the player
//          resumes playing.
//
// Author: Ryan Lin.
bool PauseMenu(const Game& game, const char* title = "PAUSE MENU");

// Handler for the PLAY GAME box. Currently a stub: the actual gameplay
// is driven by the game loop in main.cpp.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void PlayOption();

// Handler for the RESUME box of the pause menu. Currently a stub:
// resuming simply returns control to the game loop.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void ResumeOption();

// Draws the STATISTICS page listing the tracked game values, with a
// BACK bar to return to the main menu.
//
// Args:
//   game: the game whose statistics are listed.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void StatisticPage(const Game& game);

// Draws the how-to-play manual: two pages navigated with BACK / NEXT /
// PREV boxes. BACK returns to the main menu.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void ManualPage();

// Draws the credits: two pages navigated with BACK / NEXT / PREV boxes.
// BACK returns to the main menu.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void CreditsPage();

// Handler for the RESET box: wipes the save files and the values loaded
// from them, then confirms on screen before a new game starts.
//
// Args:
//   game: the game whose in-memory state is cleared.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void ResetOption(const Game& game);

// Draws the goodbye screen and closes the program.
//
// Args: none.
//
// Returns: nothing; the program exits.
//
// Author: Ryan Lin.
void QuitOption();

bool Win(const Game& game);

}  // namespace Menu

#endif  // MENU_H
