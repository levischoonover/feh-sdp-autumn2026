#ifndef MENU_H
#define MENU_H

#include "game.h"

namespace Menu {

    // Draws the main menu and keeps re-offering it until the user quits.
    void MainMenu(const Game& game);

    void PauseMenu(const Game& game);

    // Page reached by pressing the PLAY GAME box: shows the "Play game here"
    // placeholder plus a BACK box.
    void PlayOption();

    void ResumeOption();

    // Page reached by pressing STATISTICS: lists the statistics table using
    // hard-coded placeholder values plus a BACK box.
    void StatisticPage(const Game& game);

    // Page reached by pressing INSTRUCTIONS: shows the how-to-play manual
    // (two pages, navigable with BACK / NEXT / PREV boxes).
    void ManualPage();

    // Page reached by pressing CREDITS: shows the credit slots. The slots are
    // blank by design: fill in the CREDIT_* string arrays at the top of menu.cpp.
    void CreditsPage();

    // Draws the goodbye screen and closes the program.
    void QuitOption();

} // namespace Menu

#endif // MENU_H
