#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>

#include "core/menu.h"
#include "core/player.h"
#include "core/level.h"
#include "core/game.h"


int main() {
    constexpr unsigned long ms_per_tick = 5; // 200 tps

    // reset time and grab initial time
    ResetTime();
    auto lastTime = TimeNowMSec();
    unsigned long elapsed = 0;

    Game game{}; // Load game information from file
    Level level{game}; // Load level and tilesets
    Player player{level};
    constexpr double camera_acceleration = 0.01;
    constexpr double camera_threshold = 30;
    constexpr double camera_threshold_speedup = 0.2;
    Coords camera{player.position.x - (LCD_WIDTH - player.size.x) / 2, player.position.y - LCD_HEIGHT / 2};

    Menu::MainMenu();

    // Game loop
    while (true)
    {
        // Update time
        const auto now = TimeNowMSec();
        elapsed += now - lastTime;
        elapsed = elapsed > 50 ? 50 : elapsed;
        lastTime = now;

        // Tick
        while (elapsed >= ms_per_tick) {
            player.tick(level, game);
            level.tick();
            elapsed -= ms_per_tick;
        }

        // Move camera
        camera.x = player.position.x - (LCD_WIDTH - player.size.x) / 2;
        const double camera_target_y = player.position.y - LCD_HEIGHT / 2;
        camera.y += (camera_target_y - camera.y) * camera_acceleration;
        if (camera_target_y - camera.y - camera_threshold > 0) camera.y += (camera_target_y - camera.y - camera_threshold) * camera_threshold_speedup;

        // Draw
        LCD.Clear();
        level.draw(camera);
        player.draw(camera);
        game.draw(level);
        LCD.Update();

        if (Keyboard.isPressed(KEY_ESCAPE)) Menu::PauseMenu();
    }
}
