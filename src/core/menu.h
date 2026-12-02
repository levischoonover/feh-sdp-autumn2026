#ifndef MENU_H
#define MENU_H

// Start-up menu system for the simulator.
//
// Menu::MainMenu() is the only entry point: it draws the main menu, waits for
// a touch (mouse click), and dispatches to the page the user chose. Every page
// draws itself, handles its own touch input, and returns here when the user
// presses BACK. The loop repeats until the user presses QUIT, which closes the
// program (closing the simulator window does the same thing).
//
// Nothing in this module touches the game engine: the pages are plain boxes
// with text, drawn only with the FEHLCD drawing/touch API.

namespace Menu {

// Draws the main menu and keeps re-offering it until the user quits.
void MainMenu();

// Page reached by pressing the PLAY GAME box: shows the "Play game here"
// placeholder plus a BACK box.
void PlayOption();

// Page reached by pressing STATISTICS: lists the statistics table using
// hard-coded placeholder values plus a BACK box.
void StatisticPage();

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
