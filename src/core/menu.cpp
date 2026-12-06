#include "menu.h"
#include "game.h"

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <cstdlib> // std::exit, size_t
#include <cstring>
#include <filesystem>   // save files next to the executable
#include <system_error> // std::error_code

namespace {
    static const int STAT_VALUE_X = 220;
    const int CONTENT_ROWS = 9; // rows that fit between title and bar

    struct ManualPageText {
        const char *lines[CONTENT_ROWS]; // one screen row per entry
    };

    // contents of manul page, later expand and make more accurate
    const ManualPageText MANUAL_PAGES[] = {
        {   // page 1 -- shown first, 8 lines of content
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
        {   // page 2 -- 6 lines of content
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

    const int MANUAL_PAGE_COUNT = (int)(sizeof(MANUAL_PAGES) / sizeof(MANUAL_PAGES[0]));

    struct CreditsPageText {
        const char *lines[CONTENT_ROWS]; // one screen row per entry
    };

    // contents of the credits pages, split so each page fits on screen
    const CreditsPageText CREDITS_PAGES[] = {
        {   // page 1 -- developers and the first references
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
        {   // page 2 -- the rest of the references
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

    // PRECOMPUTED for coherent design
    const int CHAR_PX = 12;                 // horizontal advance of one character
    const int ROW_PX = 17;                  // vertical advance of one text row
    const int TEXT_LEFT_X = 20;             // left margin for page text
    const int MAX_LINE_CHARS = 24;          // 20 + 24*12 = 308, inside the frame

    const int FRAME_X = 4;
    const int FRAME_Y = 4;
    const int FRAME_W = LCD_WIDTH - 2 * FRAME_X;    // 312
    const int FRAME_H = LCD_HEIGHT - 2 * FRAME_Y;   // 232
    const int TITLE_Y = 10;
    const int RULE_Y = 30;

    const int BOX_X = 11;                            // left edge of every page box
    const int BOX_W = LCD_WIDTH - 2 * BOX_X;         // 298
    const int BOX_H = 30;                            // main-menu option box height
    const int MENU_ROW_0 = 38;                       // y of the first option row
    const int MENU_ROW_STEP = 36;                    // 30 px box + 6 px gap
    const int MENU_ROW_1 = MENU_ROW_0 + MENU_ROW_STEP;   // 74
    const int MENU_ROW_2 = MENU_ROW_1 + MENU_ROW_STEP;   // 110
    const int MENU_ROW_3 = MENU_ROW_2 + MENU_ROW_STEP;   // 146
    const int RESET_BOX_Y = MENU_ROW_3 + BOX_H + 3;      // 179: 3 px below CREDITS
    const int RESET_BOX_H = 24;                          // ends 3 px above the QUIT bar

    const int BAR_Y = 206;                            // BACK / QUIT button bar
    const int BAR_H = 26;
    const int HALF_BAR_W = 145;                       // (298 - 8 px gap) / 2
    const int BAR_X_RIGHT = BOX_X + HALF_BAR_W + 8;   // 164

    const int CONTENT_Y = 40;                         // y of the first page text row
    const int MAIN_MENU_BOX_COUNT = 6;                // how many boxes on main menu
    const int PAUSE_MENU_BOX_COUNT = 2;               // how many boxes on the pause menu

    struct Button {
        int x, y, width, height;
        const char *label;
    };

    const Button PLAY_PLACEHOLDER = { 40, 80, 240, 60, "Play game here" };
    
    // pass a box and coords
    bool BoxContains(const Button &box, int touch_x, int touch_y)
    {
        return touch_x >= box.x && touch_x < box.x + box.width && touch_y >= box.y && touch_y < box.y + box.height;
    }

    // returns index of button pressed
    int PressedBoxIndex(const Button boxes[], int box_count, int touch_x, int touch_y)
    {
        for (int i = 0; i < box_count; ++i) {
            if (BoxContains(boxes[i], touch_x, touch_y)) 
            {
                return i;
            }
        }
        return -1;
    }

    // x coordinate that centres a label of strlen(label) characters within a box (button)
    int CenteredLabelX(const char *label, int box_x, int box_w)
    {
        const int label_w = (int)strlen(label) * CHAR_PX;
        if (label_w >= box_w) 
        {
            return box_x;
        }
        return box_x + (box_w - label_w) / 2;
    }

    // reusbale function to draw button
    void DrawButton(const Button &button, bool pressed)
    {
        if (pressed) 
        {
            LCD.SetFontColor(WHITE);
            LCD.FillRectangle(button.x, button.y, button.width, button.height);
            LCD.SetFontColor(BLACK);
        }
        else 
        {
            LCD.SetFontColor(BLACK);
            LCD.FillRectangle(button.x, button.y, button.width, button.height);
            LCD.SetFontColor(WHITE);
            LCD.DrawRectangle(button.x, button.y, button.width, button.height);
        }
        const int label_y = button.y + (button.height - ROW_PX) / 2;
        LCD.WriteAt(button.label, CenteredLabelX(button.label, button.x, button.width), label_y);
    }

    // confirms a selection visually before the page changes
    void FlashButton(const Button &button)
    {
        DrawButton(button, true);
        LCD.Update();
        Sleep(200);
    }

    bool mouse_down = false; // edge detection

    // waits for press at ANY location on the screen
    bool WaitForPress(int *press_x, int *press_y)
    {
        int x = 0;
        int y = 0;
        while (true) {
            const bool down = LCD.Touch(&x, &y, true);
            if (down && !mouse_down) 
            {
                mouse_down = true;
                *press_x = x;
                *press_y = y;
                return true;
            }
            if (!down) 
            {
                mouse_down = false;
            }
        }
    }

    // draw black background with (border removed)
    void DrawPageFrame()
    {
        LCD.SetFontScale(1.0f);
        LCD.SetBackgroundColor(BLACK);
        LCD.SetFontColor(WHITE);
        LCD.Clear();
    }

    // draw title of page
    void DrawPageTitle(const char *title)
    {
        LCD.SetFontColor(WHITE);
        LCD.WriteAt(title, CenteredLabelX(title, FRAME_X + 1, FRAME_W - 2), TITLE_Y);
        LCD.SetFontColor(GRAY);
    }

    // writes left-aligned page text at text row 
    void WriteTextRow(int row, const char *text, unsigned int color = WHITE)
    {
        if (text == NULL || text[0] == '\0' || row < 0 || row >= CONTENT_ROWS)
        {
            return;
        }
        char line[MAX_LINE_CHARS + 1];
        if ((int)strlen(text) > MAX_LINE_CHARS) 
        {
            strncpy(line, text, MAX_LINE_CHARS);
            line[MAX_LINE_CHARS] = '\0';
        } 
        else 
        {
            strncpy(line, text, sizeof(line) - 1);
            line[sizeof(line) - 1] = '\0';
        }
        LCD.SetFontColor(color);
        LCD.WriteAt(line, TEXT_LEFT_X, CONTENT_Y + row * ROW_PX);
    }

    inline void WriteStatRow(int row, const char* str, const int val, unsigned int color = WHITE)
    {
        if (row < 0 || row >= CONTENT_ROWS)
        {
            return;
        }
        WriteTextRow(row, str, color);      // left column (sets the font color)
        LCD.WriteAt(val, STAT_VALUE_X, CONTENT_Y + row * ROW_PX);
    }

    // writes a centred line of text at the given y
    void WriteCenteredLine(const char *text, int y, unsigned int color = WHITE)
    {
        LCD.SetFontColor(color);
        LCD.WriteAt(text, CenteredLabelX(text, 0, LCD_WIDTH), y);
    }

    // render page draws a whole page, RunPage() then waits for a click
    template <class PageRenderer>
    int RunPage(const Button boxes[], int box_count, PageRenderer render_page)
    {
        while (true) 
        {
            render_page();
            int press_x = 0;
            int press_y = 0;
            WaitForPress(&press_x, &press_y);
            const int index = PressedBoxIndex(boxes, box_count, press_x, press_y);
            if (index >= 0) 
            {
                FlashButton(boxes[index]);
                return index;
            }
            // the tap landed on nothing usable: redraw the same page and wait again
        }
    }

    const Button MAIN_MENU_BOXES[] = {
        { BOX_X, MENU_ROW_0, BOX_W, BOX_H, "PLAY GAME" },
        { BOX_X, MENU_ROW_1, BOX_W, BOX_H, "STATISTICS" },
        { BOX_X, MENU_ROW_2, BOX_W, BOX_H, "INSTRUCTIONS" },
        { BOX_X, MENU_ROW_3, BOX_W, BOX_H, "CREDITS" },
        { BOX_X, RESET_BOX_Y, BOX_W, RESET_BOX_H, "RESET" },
        { BOX_X, BAR_Y,      BOX_W, BAR_H, "QUIT" },
    };

    const Button PAUSE_MENU_BOXES[] ={
        { BOX_X, MENU_ROW_0, BOX_W, BOX_H, "RESUME" },
        { BOX_X, MENU_ROW_1, BOX_W, BOX_H, "BACK" },
    };
    
    // a content page with a single full-width BACK bar mainly for mock up
    const Button BACK_ONLY = { BOX_X, BAR_Y, BOX_W, BAR_H, "BACK" };

    // deletes the save files game.cpp creates next to the executable
    void EraseSaveFiles()
    {
        const std::filesystem::path save_dir = std::filesystem::current_path() / "bin";
        std::error_code ec;
        std::filesystem::remove(save_dir / "stats.txt", ec);
        std::filesystem::remove(save_dir / "collectibles.txt", ec);
    }
}

bool Menu::PauseMenu(const Game& game)
{
    while (true) 
    {
        bool playing = false;

        const int choice = RunPage(PAUSE_MENU_BOXES, PAUSE_MENU_BOX_COUNT, [] {
            DrawPageFrame();
            DrawPageTitle("PAUSE MENU");
            for (int i = 0; i < PAUSE_MENU_BOX_COUNT; ++i) \
            {
                DrawButton(PAUSE_MENU_BOXES[i], false);
            }
        });

        switch (choice) {
            case 0: Menu::ResumeOption();
            {
                playing = true;
                break;
            }
            default: 
                // BACK opens the main menu; a RESET chosen there also ends
                // the pause session, and main has to rebuild the game
                if (Menu::MainMenu(game)) 
                {
                    return true;
                }
                playing = true;  
        }

        if (playing == true)
        {
            break;
        }
    }
    return false;
}

// Draws the main menu and keeps offering it until the user chooses QUIT.
// Returns true when RESET was chosen so the caller can rebuild the game
bool Menu::MainMenu(const Game& game)
{
    bool reset = false;
    while (true) 
    {
        bool playing = false;

        const int choice = RunPage(MAIN_MENU_BOXES, MAIN_MENU_BOX_COUNT, [] {
            DrawPageFrame();
            DrawPageTitle("ULTIMATE SUPER DUCKY");
            for (int i = 0; i < MAIN_MENU_BOX_COUNT; ++i) \
            {
                DrawButton(MAIN_MENU_BOXES[i], false);
            }
        });

        switch (choice) {
            case 0: Menu::PlayOption();
            {
                playing = true;
                break;
            }      
            case 1: Menu::StatisticPage(game);
            {
                break;
            } 
            case 2: Menu::ManualPage();
            {
                break;
            }  
            case 3: Menu::CreditsPage();   
            {
                break;
            }  
            case 4: Menu::ResetOption(game);
            {
                Menu::PlayOption();   // a clean reset drops straight into a new game
                reset = true;
                playing = true;
                break;
            }
            default: Menu::QuitOption();     
        }

        if (playing == true)
        {
            break;
        }
    }
    return reset;
}

// placeholder page for the game itself, wire the engine in later,
// replace the box drawn here with the game's own drawing and input code
void Menu::PlayOption()
{

}

// stub
void Menu::ResumeOption()
{

}

// the statistics table
void Menu::StatisticPage(const Game& game)
{
    RunPage(&BACK_ONLY, 1, [&] {
        DrawPageFrame();
        DrawPageTitle("STATISTICS");

        WriteStatRow(0, "COINS", game.stats.coins, WHITE);
        WriteStatRow(1, "JUMPS", game.stats.jumps, WHITE);
        WriteStatRow(2, "DEATHS", game.stats.deaths, WHITE);
        WriteStatRow(3, "BLOCKS WALKED", game.stats.blocks_walked, WHITE);

        DrawButton(BACK_ONLY, false);                 // the bar that goes back
    });
}

// the how-to-play manual, split over two pages, can always add more will likely need to
void Menu::ManualPage()
{
    Button boxes[2] = {
        { BOX_X,       BAR_Y, HALF_BAR_W, BAR_H, "BACK"   },
        { BAR_X_RIGHT, BAR_Y, HALF_BAR_W, BAR_H, "NEXT >" },
    };
    int page = 0;
    while (true) {
        const int choice = RunPage(boxes, 2, [&] {
            DrawPageFrame();
            DrawPageTitle("INSTRUCTIONS");
            const ManualPageText &text = MANUAL_PAGES[page];
            for (int row = 0; row < CONTENT_ROWS; ++row) {
                WriteTextRow(row, text.lines[row], WHITE);
            }
            DrawButton(boxes[0], false);
            DrawButton(boxes[1], false);
        });

        if (choice == 0) 
        {
            return;                                   // BACK -> main menu
        }
        page = (page == 0) ? 1 : 0;                   // NEXT / PREV
        boxes[1].label = (page == 0) ? "NEXT >" : "< PREV";
    }
}

// the credits, split over two pages, navigated with BACK / NEXT / PREV like the manual
void Menu::CreditsPage()
{
    Button boxes[2] = {
        { BOX_X,       BAR_Y, HALF_BAR_W, BAR_H, "BACK"   },
        { BAR_X_RIGHT, BAR_Y, HALF_BAR_W, BAR_H, "NEXT >" },
    };
    int page = 0;
    while (true) {
        const int choice = RunPage(boxes, 2, [&] {
            DrawPageFrame();
            DrawPageTitle("CREDITS");
            const CreditsPageText &text = CREDITS_PAGES[page];
            for (int row = 0; row < CONTENT_ROWS; ++row) {
                WriteTextRow(row, text.lines[row], WHITE);
            }
            DrawButton(boxes[0], false);
            DrawButton(boxes[1], false);
        });

        if (choice == 0)
        {
            return;                                   // BACK -> main menu
        }
        page = (page == 0) ? 1 : 0;                   // NEXT / PREV
        boxes[1].label = (page == 0) ? "NEXT >" : "< PREV";
    }
}

// wipes the save files and the values loaded from them, then confirms on
void Menu::ResetOption(const Game& game)
{
    EraseSaveFiles();

    Game& mutable_game = const_cast<Game&>(game);
    mutable_game.stats = Statistics{};
    mutable_game.collecibles_layer.clear();

    DrawPageFrame();
    DrawPageTitle("RESET");
    const Button erased = { 40, 80, 240, 60, "SAVE DATA ERASED" };
    DrawButton(erased, true);
    WriteCenteredLine("STARTING A NEW GAME", 160, WHITE);
    LCD.Update();
    Sleep(1200);
}

// shows the goodbye page, then closes the program.
void Menu::QuitOption()
{
    DrawPageFrame();
    DrawPageTitle("QUIT");
    const Button goodbye = { 40, 80, 240, 60, "GOODBYE!" };
    DrawButton(goodbye, true);
    WriteCenteredLine("SIMULATOR CLOSED", 160, WHITE);
    LCD.Update();
    Sleep(1200);
    std::exit(0);
}
