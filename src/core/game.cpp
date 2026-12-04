#include <FEHLCD.h>
#include <tigr.h>

#include "game.h"
#include "level.h"

static Game::Statistics* g_stats = nullptr;

Game::Game()
{
    g_stats = &stats;
    // TODO Load statistics, coins, and Collectibles layer from file
    coins = 0;

    // Load HUD image
    hud_tigr = tigrLoadImage("bin/assets/HUD/Base-01.png");
}

Game::~Game()
{
    g_stats = nullptr;  // avoid a dangling pointer after Game is destroyed
}

Game::Statistics* Game::ReturnStats()
{
    return g_stats;
}

void Game::draw(const Level& level) const {
    // Draw HUD on screen
    tigrBlitAlpha(
        LCD.getScreen(), // Destination
        hud_tigr, // Source
        0, // Destination X
        0, // Destination Y
        level.tile_size * 1.5, // Source X
        level.tile_size * 3, // Source Y
        level.tile_size * 2.5, // Width
        level.tile_size * 1, // Height
        0.7 // Alpha
    );
    level.draw_tile(level.coin_tile_gid, 0, 0);
    LCD.SetFontScale(0.5);
    LCD.SetFontColor(0x000000);
    LCD.WriteAt(coins, 15, 1);
}
