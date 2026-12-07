// menu.cpp -- implementation of the Menu namespace: the main menu, the
// pause menu, and the pages reachable from them (statistics,
// instructions, credits, reset, quit). Every page is drawn through the
// FEH simulator LCD API and driven by touchscreen taps.
//
// Outside sources referenced by this file:
//   - FEH simulator libraries (lib/simulator_libraries, a git submodule
//     of code.osu.edu/fehelectronics/proteus_software): FEHLCD.h
//     provides the LCD drawing and touch API and the color constants;
//     FEHUtility.h provides Sleep().
//   - C++ standard library: <cstdlib> for std::exit, <cstring> for
//     strlen and strncpy, <filesystem> for locating and deleting the
//     save files, <system_error> for std::error_code.
//
// Author: Ryan Lin.

#include "menu.h"

#include <FEHLCD.h>
#include <FEHUtility.h>

#include <cstdlib>  // std::exit
#include <cstring>
#include <filesystem>    // save files next to the executable
#include <system_error>  // std::error_code

#include "game.h"

namespace {
// X coordinate where the numeric column of a statistics row is drawn.
//
// Author: Ryan Lin.
static const int STAT_VALUE_X = 220;

// Number of text rows that fit on a page between the title and the
// bottom button bar.
//
// Author: Ryan Lin.
const int CONTENT_ROWS = 9;

// One page of manual text: a fixed array of screen rows.
//
// Members:
//   lines: CONTENT_ROWS strings, one per screen row; an empty string
//          leaves that row blank.
//
// Author: Ryan Lin.
struct ManualPageText {
  const char* lines[CONTENT_ROWS];
};

// The two pages of the how-to-play manual shown by ManualPage():
// page 1 lists the controls and the checkpoint saving behavior, page 2
// lists the gameplay goals.
//
// Author: Ryan Lin.
const ManualPageText MANUAL_PAGES[] = {
    {
        "CONTROLS",
        "LEFT/RIGHT ARROWS = MOVE",
        "UP ARROW JUMPS",
        "DOWN ARROW DROPS",
        "SPACE DASHES",
        "",
        "GAMEPLAY",
        "SAVE AT THE CHECKPOINTS",
        "PAGE 1 OF 2",
    },
    {
        "COLLECT COINS",
        "COLLECT COLLECTIBLES",
        "SPIKES KILL YOU",
        "BOUNCE PAD BOOSTS",
        "AVOID HOSTILE ANIMALS",
        "REACH THE LEVEL END",
        "",
        "",
        "PAGE 2 OF 2",
    },
};

// Number of entries in MANUAL_PAGES, computed from the array size.
//
// Author: Ryan Lin.
const int MANUAL_PAGE_COUNT =
    (int)(sizeof(MANUAL_PAGES) / sizeof(MANUAL_PAGES[0]));

// One page of credits text: a fixed array of screen rows.
//
// Members:
//   lines: CONTENT_ROWS strings, one per screen row; an empty string
//          leaves that row blank.
//
// Author: Ryan Lin.
struct CreditsPageText {
  const char* lines[CONTENT_ROWS];
};

// The two pages of credits shown by CreditsPage(): page 1 lists the
// developers and the first references, page 2 lists the remaining
// references.
//
// Author: Ryan Lin.
const CreditsPageText CREDITS_PAGES[] = {
    {
        "DEVELOPERS",
        "Ryan Lin, Levi Schoonover",
        "REFERENCES",
        "SDP Simulator",
        "pugixml",
        "Legacy Fantasy Pack",
        "Ducky",
        "Spikes",
        "PAGE 1 OF 2",
    },
    {
        "OpenGameArt",
        "Platformer Pixel Art",
        "Pixabay",
        "C++ standard library",
        "",
        "",
        "",
        "",
        "PAGE 2 OF 2",
    },
};

// Horizontal advance of one character at font scale 1.0, used to size
// and center labels.
//
// Author: Ryan Lin.
const int CHAR_PX = 12;

// Vertical advance of one text row, in pixels.
//
// Author: Ryan Lin.
const int ROW_PX = 17;

// Left margin for page text.
//
// Author: Ryan Lin.
const int TEXT_LEFT_X = 20;

// Widest text row in characters; 20 + 24*12 = 308 px, inside the frame.
//
// Author: Ryan Lin.
const int MAX_LINE_CHARS = 24;

// Left edge of the page frame.
//
// Author: Ryan Lin.
const int FRAME_X = 4;

// Top edge of the page frame.
//
// Author: Ryan Lin.
const int FRAME_Y = 4;

// Width of the page frame: LCD_WIDTH minus both FRAME_X margins
// (312 px).
//
// Author: Ryan Lin.
const int FRAME_W = LCD_WIDTH - 2 * FRAME_X;

// Height of the page frame: LCD_HEIGHT minus both FRAME_Y margins
// (232 px).
//
// Author: Ryan Lin.
const int FRAME_H = LCD_HEIGHT - 2 * FRAME_Y;

// Y coordinate of the centered page title.
//
// Author: Ryan Lin.
const int TITLE_Y = 10;

// Y coordinate defined for a horizontal rule beneath the page title;
// currently unused by any drawing code.
//
// Author: Ryan Lin.
const int RULE_Y = 30;

// Left edge shared by every menu box.
//
// Author: Ryan Lin.
const int BOX_X = 11;

// Width shared by every full-width menu box (298 px).
//
// Author: Ryan Lin.
const int BOX_W = LCD_WIDTH - 2 * BOX_X;

// Height of a main-menu or pause-menu option box.
//
// Author: Ryan Lin.
const int BOX_H = 30;

// Y coordinate of the first main-menu option row.
//
// Author: Ryan Lin.
const int MENU_ROW_0 = 38;

// Vertical distance between consecutive menu option rows: the 30 px box
// plus a 6 px gap.
//
// Author: Ryan Lin.
const int MENU_ROW_STEP = 36;

// Y coordinate of the second main-menu option row (74).
//
// Author: Ryan Lin.
const int MENU_ROW_1 = MENU_ROW_0 + MENU_ROW_STEP;

// Y coordinate of the third main-menu option row (110).
//
// Author: Ryan Lin.
const int MENU_ROW_2 = MENU_ROW_1 + MENU_ROW_STEP;

// Y coordinate of the fourth main-menu option row (146).
//
// Author: Ryan Lin.
const int MENU_ROW_3 = MENU_ROW_2 + MENU_ROW_STEP;

// Y coordinate of the RESET box, 3 px below the CREDITS box (179).
//
// Author: Ryan Lin.
const int RESET_BOX_Y = MENU_ROW_3 + BOX_H + 3;

// Height of the RESET box; it ends 3 px above the QUIT bar.
//
// Author: Ryan Lin.
const int RESET_BOX_H = 24;

// Y coordinate of the bottom button bar (BACK / QUIT).
//
// Author: Ryan Lin.
const int BAR_Y = 206;

// Height of the bottom button bar.
//
// Author: Ryan Lin.
const int BAR_H = 26;

// Width of each half of a two-button bar: (298 - 8 px gap) / 2.
//
// Author: Ryan Lin.
const int HALF_BAR_W = 145;

// X coordinate of the right half of a two-button bar (164).
//
// Author: Ryan Lin.
const int BAR_X_RIGHT = BOX_X + HALF_BAR_W + 8;

// Y coordinate of the first page text row.
//
// Author: Ryan Lin.
const int CONTENT_Y = 40;

// Number of option boxes drawn on the main menu.
//
// Author: Ryan Lin.
const int MAIN_MENU_BOX_COUNT = 6;

// Number of option boxes drawn on the pause menu.
//
// Author: Ryan Lin.
const int PAUSE_MENU_BOX_COUNT = 2;

// A rectangular on-screen button: position, size, and label.
//
// Members:
//   x, y:   top-left corner of the button, in pixels.
//   width:  button width, in pixels.
//   height: button height, in pixels.
//   label:  text drawn centered inside the button.
//
// Author: Ryan Lin.
struct Button {
  int x, y, width, height;
  const char* label;
};

// Placeholder button for the game page; PlayOption() is currently a
// stub, so nothing draws this box yet.
//
// Author: Ryan Lin.
const Button PLAY_PLACEHOLDER = {40, 80, 240, 60, "Play game here"};

// Tests whether a touch point falls inside a button.
//
// Args:
//   box:     the button rectangle to test against.
//   touch_x: horizontal touch coordinate, in pixels.
//   touch_y: vertical touch coordinate, in pixels.
//
// Returns: true when the point lies inside the button, false otherwise.
//
// Author: Ryan Lin.
bool BoxContains(const Button& box, int touch_x, int touch_y) {
  return touch_x >= box.x && touch_x < box.x + box.width && touch_y >= box.y &&
         touch_y < box.y + box.height;
}

// Finds which button, if any, a touch point landed on.
//
// Args:
//   boxes:     array of buttons to test.
//   box_count: number of entries in boxes.
//   touch_x:   horizontal touch coordinate, in pixels.
//   touch_y:   vertical touch coordinate, in pixels.
//
// Returns: index of the first button containing the point, or -1 when
//          the point hits nothing.
//
// Author: Ryan Lin.
int PressedBoxIndex(const Button boxes[], int box_count, int touch_x,
                    int touch_y) {
  for (int i = 0; i < box_count; ++i) {
    if (BoxContains(boxes[i], touch_x, touch_y)) {
      return i;
    }
  }
  return -1;
}

// Computes the X coordinate that centers a label inside a box.
//
// Args:
//   label: text to be drawn.
//   box_x: left edge of the containing box.
//   box_w: width of the containing box.
//
// Returns: the X coordinate for the label; when the label is at least
//          as wide as the box, box_x is returned so the text starts at
//          the left edge instead.
//
// Author: Ryan Lin.
int CenteredLabelX(const char* label, int box_x, int box_w) {
  const int label_w = (int)strlen(label) * CHAR_PX;
  if (label_w >= box_w) {
    return box_x;
  }
  return box_x + (box_w - label_w) / 2;
}

// Draws a button and its centered label.
//
// Args:
//   button:  the button geometry and label to draw.
//   pressed: true draws the selected look (white fill, black text);
//            false draws the resting look (black fill, white outline
//            and white text).
//
// Returns: nothing.
//
// Author: Ryan Lin.
void DrawButton(const Button& button, bool pressed) {
  if (pressed) {
    LCD.SetFontColor(WHITE);
    LCD.FillRectangle(button.x, button.y, button.width, button.height);
    LCD.SetFontColor(BLACK);
  } else {
    LCD.SetFontColor(BLACK);
    LCD.FillRectangle(button.x, button.y, button.width, button.height);
    LCD.SetFontColor(WHITE);
    LCD.DrawRectangle(button.x, button.y, button.width, button.height);
  }
  const int label_y = button.y + (button.height - ROW_PX) / 2;
  LCD.WriteAt(button.label,
              CenteredLabelX(button.label, button.x, button.width), label_y);
}

// Draws a button in its pressed state and holds it on screen briefly, so
// the player sees the selection before the page changes.
//
// Args:
//   button: the button to flash.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void FlashButton(const Button& button) {
  DrawButton(button, true);
  LCD.Update();
  Sleep(200);
}

// Set while the screen is touched, so WaitForPress() can detect the
// start of a new press (edge detection) instead of a held touch.
//
// Author: Ryan Lin.
bool mouse_down = false;

// Waits for the next touch anywhere on the screen.
//
// Args:
//   press_x: out parameter receiving the horizontal coordinate of the
//            press.
//   press_y: out parameter receiving the vertical coordinate of the
//            press.
//
// Returns: true once a new press has been detected and its coordinates
//          stored; the call blocks until then.
//
// Author: Ryan Lin.
bool WaitForPress(int* press_x, int* press_y) {
  int x = 0;
  int y = 0;
  while (true) {
    const bool down = LCD.Touch(&x, &y, true);
    if (down && !mouse_down) {
      mouse_down = true;
      *press_x = x;
      *press_y = y;
      return true;
    }
    if (!down) {
      mouse_down = false;
    }
  }
}

// Resets the LCD to a plain black page with white text: font scale 1.0,
// black background, white font color, screen cleared.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void DrawPageFrame() {
  LCD.SetFontScale(1.0f);
  LCD.SetBackgroundColor(BLACK);
  LCD.SetFontColor(WHITE);
  LCD.Clear();
}

// Draws a page title centered at the top of the page, then leaves the
// font color set to GRAY for the body text.
//
// Args:
//   title: text to draw as the page title.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void DrawPageTitle(const char* title) {
  LCD.SetFontColor(WHITE);
  LCD.WriteAt(title, CenteredLabelX(title, FRAME_X + 1, FRAME_W - 2), TITLE_Y);
  LCD.SetFontColor(GRAY);
}

// Writes one left-aligned row of page text at row * ROW_PX below
// CONTENT_Y. Rows outside 0..CONTENT_ROWS-1, a null pointer, and empty
// text are ignored; text longer than MAX_LINE_CHARS is truncated.
//
// Args:
//   row:   text row index.
//   text:  NUL-terminated string to draw.
//   color: font color for the row (default WHITE).
//
// Returns: nothing.
//
// Author: Ryan Lin.
void WriteTextRow(int row, const char* text, unsigned int color = WHITE) {
  if (text == NULL || text[0] == '\0' || row < 0 || row >= CONTENT_ROWS) {
    return;
  }
  char line[MAX_LINE_CHARS + 1];
  if ((int)strlen(text) > MAX_LINE_CHARS) {
    strncpy(line, text, MAX_LINE_CHARS);
    line[MAX_LINE_CHARS] = '\0';
  } else {
    strncpy(line, text, sizeof(line) - 1);
    line[sizeof(line) - 1] = '\0';
  }
  LCD.SetFontColor(color);
  LCD.WriteAt(line, TEXT_LEFT_X, CONTENT_Y + row * ROW_PX);
}

// Writes one statistics row: a left-aligned label followed by its
// numeric value in the right-hand column. Rows outside 0..CONTENT_ROWS-1
// are ignored.
//
// Args:
//   row:   text row index.
//   str:   label for the row.
//   val:   numeric value drawn at STAT_VALUE_X.
//   color: font color for the label (default WHITE).
//
// Returns: nothing.
//
// Author: Ryan Lin.
inline void WriteStatRow(int row, const char* str, const int val,
                         unsigned int color = WHITE) {
  if (row < 0 || row >= CONTENT_ROWS) {
    return;
  }
  WriteTextRow(row, str, color);  // left column (sets the font color)
  LCD.WriteAt(val, STAT_VALUE_X, CONTENT_Y + row * ROW_PX);
}

// Writes a single line of text centered horizontally at the given Y.
//
// Args:
//   text:  NUL-terminated string to draw.
//   y:     vertical position of the text, in pixels.
//   color: font color for the text (default WHITE).
//
// Returns: nothing.
//
// Author: Ryan Lin.
void WriteCenteredLine(const char* text, int y, unsigned int color = WHITE) {
  LCD.SetFontColor(color);
  LCD.WriteAt(text, CenteredLabelX(text, 0, LCD_WIDTH), y);
}

// Runs an interactive page until one of its boxes is pressed: draws the
// page, waits for a touch anywhere on the screen, and checks it against
// the boxes.
//
// Template parameters:
//   PageRenderer: the page drawing callable.
//
// Args:
//   boxes:       array of clickable buttons for the page.
//   box_count:   number of entries in boxes.
//   render_page: callable that draws the page.
//
// Returns: index of the pressed box. Taps that hit no box are ignored
//          and the page is drawn again.
//
// Author: Ryan Lin.
template <class PageRenderer>
int RunPage(const Button boxes[], int box_count, PageRenderer render_page) {
  while (true) {
    render_page();
    int press_x = 0;
    int press_y = 0;
    WaitForPress(&press_x, &press_y);
    const int index = PressedBoxIndex(boxes, box_count, press_x, press_y);
    if (index >= 0) {
      FlashButton(boxes[index]);
      return index;
    }
    // the tap landed on nothing usable: redraw the same page and wait again
  }
}

// The six buttons of the main menu, in top-to-bottom order: PLAY GAME,
// STATISTICS, INSTRUCTIONS, CREDITS, RESET, and QUIT.
//
// Author: Ryan Lin.
const Button MAIN_MENU_BOXES[] = {
    {BOX_X, MENU_ROW_0, BOX_W, BOX_H, "PLAY GAME"},
    {BOX_X, MENU_ROW_1, BOX_W, BOX_H, "STATISTICS"},
    {BOX_X, MENU_ROW_2, BOX_W, BOX_H, "INSTRUCTIONS"},
    {BOX_X, MENU_ROW_3, BOX_W, BOX_H, "CREDITS"},
    {BOX_X, RESET_BOX_Y, BOX_W, RESET_BOX_H, "RESET"},
    {BOX_X, BAR_Y, BOX_W, BAR_H, "QUIT"},
};

// The two buttons of the pause menu: RESUME and BACK.
//
// Author: Ryan Lin.
const Button PAUSE_MENU_BOXES[] = {
    {BOX_X, MENU_ROW_0, BOX_W, BOX_H, "RESUME"},
    {BOX_X, MENU_ROW_1, BOX_W, BOX_H, "BACK"},
};

// A single full-width BACK bar for content pages that have no other
// controls; used by StatisticPage().
//
// Author: Ryan Lin.
const Button BACK_ONLY = {BOX_X, BAR_Y, BOX_W, BAR_H, "BACK"};

// Deletes the save files that game.cpp creates next to the executable:
// bin/stats.txt and bin/collectibles.txt. Missing files and other
// filesystem errors are ignored.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void EraseSaveFiles() {
  const std::filesystem::path save_dir =
      std::filesystem::current_path() / "bin";
  std::error_code ec;
  std::filesystem::remove(save_dir / "stats.txt", ec);
  std::filesystem::remove(save_dir / "collectibles.txt", ec);
}
}  // namespace

// Draws the pause menu overlay and handles its choices. RESUME closes
// the overlay and returns to the game; BACK opens the main menu, and if
// RESET is chosen there the pause session ends with a reset.
//
// Args:
//   game: the game state shown by the main menu and cleared by RESET.
//
// Returns: true when the session ended by choosing RESET (reached
//          through the main menu opened by BACK); false when the player
//          resumes playing.
//
// Author: Ryan Lin.
bool Menu::PauseMenu(const Game& game, const char* title) {
  while (true) {
    bool playing = false;

    const int choice =
        RunPage(PAUSE_MENU_BOXES, PAUSE_MENU_BOX_COUNT, [&title] {
          DrawPageFrame();
          DrawPageTitle(title);
          for (int i = 0; i < PAUSE_MENU_BOX_COUNT; ++i) {
            DrawButton(PAUSE_MENU_BOXES[i], false);
          }
        });

    switch (choice) {
      case 0:
        Menu::ResumeOption();
        {
          playing = true;
          break;
        }
      default:
        // BACK opens the main menu; a RESET chosen there also ends
        // the pause session, and main has to rebuild the game
        if (Menu::MainMenu(game)) {
          return true;
        }
        playing = true;
    }

    if (playing == true) {
      break;
    }
  }
  return false;
}

// Draws the main menu and keeps offering it until the player leaves:
// PLAY GAME starts the game, STATISTICS / INSTRUCTIONS / CREDITS open
// their pages and return here, RESET wipes the save and starts a new
// game, and QUIT closes the program.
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
bool Menu::MainMenu(const Game& game) {
  bool reset = false;
  while (true) {
    bool playing = false;

    const int choice = RunPage(MAIN_MENU_BOXES, MAIN_MENU_BOX_COUNT, [] {
      DrawPageFrame();
      DrawPageTitle("ULTIMATE SUPER DUCKY");
      for (int i = 0; i < MAIN_MENU_BOX_COUNT; ++i) {
        DrawButton(MAIN_MENU_BOXES[i], false);
      }
    });

    switch (choice) {
      case 0:
        Menu::PlayOption();
        {
          playing = true;
          break;
        }
      case 1:
        Menu::StatisticPage(game);
        {
          break;
        }
      case 2:
        Menu::ManualPage();
        {
          break;
        }
      case 3:
        Menu::CreditsPage();
        {
          break;
        }
      case 4:
        Menu::ResetOption(game);
        {
          Menu::PlayOption();  // a clean reset drops straight into a new game
          reset = true;
          playing = true;
          break;
        }
      default:
        Menu::QuitOption();
    }

    if (playing == true) {
      break;
    }
  }
  return reset;
}

// Handler for the PLAY GAME box. Currently a stub: the actual gameplay
// is driven by the game loop in main.cpp, so this function does nothing
// yet.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void Menu::PlayOption() {}

// Handler for the RESUME box of the pause menu. Currently a stub:
// resuming simply returns control to the game loop, so this function
// does nothing yet.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void Menu::ResumeOption() {}

// Draws the STATISTICS page: one row per tracked value from the game
// (coins, jumps, deaths, blocks walked) plus a full-width BACK bar.
// Waits until BACK is pressed, then returns to the caller.
//
// Args:
//   game: the game whose statistics are listed.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void Menu::StatisticPage(const Game& game) {
  RunPage(&BACK_ONLY, 1, [&] {
    DrawPageFrame();
    DrawPageTitle("STATISTICS");

    WriteStatRow(0, "COINS", game.stats.coins, WHITE);
    WriteStatRow(1, "JUMPS", game.stats.jumps, WHITE);
    WriteStatRow(2, "DEATHS", game.stats.deaths, WHITE);
    WriteStatRow(3, "BLOCKS WALKED", game.stats.blocks_walked, WHITE);

    DrawButton(BACK_ONLY, false);  // the bar that goes back
  });
}

// Draws the INSTRUCTIONS manual: two pages of gameplay text navigated
// with a BACK bar and a NEXT / PREV bar that flips between the pages.
// BACK returns to the main menu.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void Menu::ManualPage() {
  Button boxes[2] = {
      {BOX_X, BAR_Y, HALF_BAR_W, BAR_H, "BACK"},
      {BAR_X_RIGHT, BAR_Y, HALF_BAR_W, BAR_H, "NEXT >"},
  };
  int page = 0;
  while (true) {
    const int choice = RunPage(boxes, 2, [&] {
      DrawPageFrame();
      DrawPageTitle("INSTRUCTIONS");
      const ManualPageText& text = MANUAL_PAGES[page];
      for (int row = 0; row < CONTENT_ROWS; ++row) {
        WriteTextRow(row, text.lines[row], WHITE);
      }
      DrawButton(boxes[0], false);
      DrawButton(boxes[1], false);
    });

    if (choice == 0) {
      return;  // BACK -> main menu
    }
    page = (page == 0) ? 1 : 0;  // NEXT / PREV
    boxes[1].label = (page == 0) ? "NEXT >" : "< PREV";
  }
}

// Draws the CREDITS page: two pages of credit text navigated with the
// same BACK / NEXT / PREV bars as the manual. BACK returns to the main
// menu.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void Menu::CreditsPage() {
  Button boxes[2] = {
      {BOX_X, BAR_Y, HALF_BAR_W, BAR_H, "BACK"},
      {BAR_X_RIGHT, BAR_Y, HALF_BAR_W, BAR_H, "NEXT >"},
  };
  int page = 0;
  while (true) {
    const int choice = RunPage(boxes, 2, [&] {
      DrawPageFrame();
      DrawPageTitle("CREDITS");
      const CreditsPageText& text = CREDITS_PAGES[page];
      for (int row = 0; row < CONTENT_ROWS; ++row) {
        WriteTextRow(row, text.lines[row], WHITE);
      }
      DrawButton(boxes[0], false);
      DrawButton(boxes[1], false);
    });

    if (choice == 0) {
      return;  // BACK -> main menu
    }
    page = (page == 0) ? 1 : 0;  // NEXT / PREV
    boxes[1].label = (page == 0) ? "NEXT >" : "< PREV";
  }
}

// Wipes the save data: deletes the save files on disk, clears the
// statistics and collectibles loaded from them, and shows a short
// confirmation before the new game starts.
//
// Args:
//   game: the game whose in-memory state is cleared; its constness is
//         cast away to reset the values loaded from the save files.
//
// Returns: nothing.
//
// Author: Ryan Lin.
void Menu::ResetOption(const Game& game) {
  EraseSaveFiles();

  Game& mutable_game = const_cast<Game&>(game);
  mutable_game.stats = Statistics{};
  mutable_game.collecibles_layer.clear();

  DrawPageFrame();
  DrawPageTitle("RESET");
  const Button erased = {40, 80, 240, 60, "SAVE DATA ERASED"};
  DrawButton(erased, true);
  WriteCenteredLine("STARTING A NEW GAME", 160, WHITE);
  LCD.Update();
  Sleep(1200);
}

// Draws the goodbye screen, then closes the program with exit code 0.
//
// Args: none.
//
// Returns: nothing; the program exits, so this function never returns.
//
// Author: Ryan Lin.
void Menu::QuitOption() {
  DrawPageFrame();
  DrawPageTitle("QUIT");
  const Button goodbye = {40, 80, 240, 60, "GOODBYE!"};
  DrawButton(goodbye, true);
  WriteCenteredLine("SIMULATOR CLOSED", 160, WHITE);
  LCD.Update();
  Sleep(1200);
  std::exit(0);
}
