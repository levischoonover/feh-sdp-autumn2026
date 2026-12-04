#include "menu.h"
#include "game.h"

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <cstdlib> // std::exit, size_t
#include <cstring>

namespace {

    // can be hard coded just some easy ones for now
    const char *DEVELOPER_CREDITS[] = { "Ryan Lin", "Levi Schoonover" };
    const char *THANKS_CREDITS[]    = { "Paul Clingan" };
    const char *REFERENCE_CREDITS[] = { "OSU SDP Project Docs" };

    struct StatRow {
        const char* label;
        int Game::Statistics::*field;   // pointer to a member of Statistics
    };

    // just stubs for now but later read in from config, satisfy persistence
    static const StatRow STATISTIC_ROWS[] = {
        {"COINS COLLECTED",  &Game::Statistics::coins},
        {"JUMPS",            &Game::Statistics::jumps},
        {"BLOCKS WALKED",    &Game::Statistics::blocks_walked},
        {"TOTAL DEATHS",     &Game::Statistics::deaths},
    };

    static const int STATISTIC_ROW_COUNT = sizeof(STATISTIC_ROWS) / sizeof(STATISTIC_ROWS[0]);
    static const int STAT_VALUE_X = 220;
    const char *STATISTIC_NOTE = "(PLACEHOLDER VALUES)";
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
            "HOLD JUMP LONGER GOES UP",
            "",
            "OBJECTIVE",
            "REACH THE FLAG TO WIN",
            "COLLECT COINS FOR POINTS",
            "PAGE 1 OF 2",
        },
        {   // page 2 -- 6 lines of content
            "LIVES AND SCORING",
            "YOU START WITH 3 LIVES",
            "PITS AND SPIKES KILL YOU",
            "ENEMIES DIE IN ONE HIT",
            "",
            "SCORING",
            "FLAG 500 PTS, COIN 100",
            "",
            "PAGE 2 OF 2",
        },
    };

    const int MANUAL_PAGE_COUNT = (int)(sizeof(MANUAL_PAGES) / sizeof(MANUAL_PAGES[0]));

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

    const int BAR_Y = 206;                            // BACK / QUIT button bar
    const int BAR_H = 26;
    const int HALF_BAR_W = 145;                       // (298 - 8 px gap) / 2
    const int BAR_X_RIGHT = BOX_X + HALF_BAR_W + 8;   // 164

    const int CONTENT_Y = 40;                         // y of the first page text row
    const int MAIN_MENU_BOX_COUNT = 5;                // how many boxes on main menu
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

    inline void WriteStatRow(int row, const StatRow &stat, const Game::Statistics *s, unsigned int color = WHITE)
    {
        if (s == NULL || row < 0 || row >= CONTENT_ROWS)
        {
            return;
        }
        WriteTextRow(row, stat.label, color);      // left column (sets the font color)
        LCD.WriteAt(s->*(stat.field), STAT_VALUE_X, CONTENT_Y + row * ROW_PX);
    }

    // writes a centred line of text at the given y
    void WriteCenteredLine(const char *text, int y, unsigned int color = WHITE)
    {
        LCD.SetFontColor(color);
        LCD.WriteAt(text, CenteredLabelX(text, 0, LCD_WIDTH), y);
    }

    // draws one credit slot for credits page
    void DrawCreditSlot(int row, const char *text)
    {
        if (text != NULL && text[0] != '\0') 
        {
            WriteTextRow(row, text);
            return;
        }
        LCD.SetFontColor(GRAY);
        LCD.DrawHorizontalLine(CONTENT_Y + row * ROW_PX + 9,
                            TEXT_LEFT_X,
                            TEXT_LEFT_X + MAX_LINE_CHARS * CHAR_PX - 1);
    }

    // fills the credit slots of one heading
    void DrawCreditSection(int &row, const char *heading, const char **entries, int entry_count)
    {
        WriteTextRow(row++, heading, WHITE);
        for (int i = 0; i < entry_count && row < CONTENT_ROWS - 1; ++i) 
        {
            DrawCreditSlot(row++, entries[i]);
        }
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
        { BOX_X, BAR_Y,      BOX_W, BAR_H, "QUIT" },
    };

    const Button PAUSE_MENU_BOXES[] ={
        { BOX_X, MENU_ROW_0, BOX_W, BOX_H, "RESUME" },
        { BOX_X, MENU_ROW_1, BOX_W, BOX_H, "BACK" },
    };
    
    // a content page with a single full-width BACK bar mainly for mock up
    const Button BACK_ONLY = { BOX_X, BAR_Y, BOX_W, BAR_H, "BACK" };
}

void Menu::PauseMenu()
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
            default: Menu::MainMenu();
            playing = true;  
        }

        if (playing == true)
        {
            break;
        }
    }
}

// Draws the main menu and keeps offering it until the user chooses QUIT.
void Menu::MainMenu()
{
    while (true) 
    {
        bool playing = false;

        const int choice = RunPage(MAIN_MENU_BOXES, MAIN_MENU_BOX_COUNT, [] {
            DrawPageFrame();
            DrawPageTitle("PLATFORMER");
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
            case 1: Menu::StatisticPage();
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
            default: Menu::QuitOption();     
        }

        if (playing == true)
        {
            break;
        }
    }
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
void Menu::StatisticPage()
{
    RunPage(&BACK_ONLY, 1, [] {
        DrawPageFrame();
        DrawPageTitle("STATISTICS");
        const Game::Statistics *s = Game::ReturnStats();
        for (int row = 0; row < STATISTIC_ROW_COUNT; ++row) 
        {
            WriteStatRow(row, STATISTIC_ROWS[row], s, WHITE);
        }
        WriteTextRow(CONTENT_ROWS - 1, STATISTIC_NOTE, GRAY);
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

// the credit slots, drawn from the lists at the top of this file
void Menu::CreditsPage()
{
    RunPage(&BACK_ONLY, 1, [] {
        DrawPageFrame();
        DrawPageTitle("CREDITS");
        int row = 0;
        DrawCreditSection(row, "DEVELOPERS", DEVELOPER_CREDITS,
                          (int)(sizeof(DEVELOPER_CREDITS) / sizeof(DEVELOPER_CREDITS[0])));
        DrawCreditSection(row, "SPECIAL THANKS", THANKS_CREDITS,
                          (int)(sizeof(THANKS_CREDITS) / sizeof(THANKS_CREDITS[0])));
        DrawCreditSection(row, "REFERENCES", REFERENCE_CREDITS,
                          (int)(sizeof(REFERENCE_CREDITS) / sizeof(REFERENCE_CREDITS[0])));
        DrawButton(BACK_ONLY, false);                 // the bar that goes back
    });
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
