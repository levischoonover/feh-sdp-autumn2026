#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>

#include "core/menu.h"
#include "core/player.h"
#include "core/level.h"

int main() {
    constexpr unsigned long ms_per_tick = 5; // 200 tps

    // reset time and grab initial time
    ResetTime();
    auto lastTime = TimeNowMSec();
    unsigned long elapsed = 0;

    Level level{}; // Load level
    Player player{level};
    constexpr Coords camera_acceleration{0.02, 0.008};
    constexpr Coords camera_offset{0, -15};
    constexpr Coords camera_diff_factor{0.15, 0.15};
    Coords camera_last_diff{0, 0};
    Coords camera{player.position.x - LCD_WIDTH / 2 + camera_offset.x, player.position.y - LCD_HEIGHT / 2 + camera_offset.y};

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
            player.tick(level); // If you want to pass elapsed here you can but im lazy lol
            elapsed -= ms_per_tick;
        }

        // Draw
        const Coords camera_target{
            player.position.x - LCD_WIDTH / 2 + camera_offset.x,
            player.position.y - LCD_HEIGHT / 2 + camera_offset.y
        };
        camera.x += (camera_target.x - camera.x) * camera_acceleration.x + camera_last_diff.x * camera_diff_factor.x;
        camera.y += (camera_target.y - camera.y) * camera_acceleration.y + camera_last_diff.y * camera_diff_factor.y;
        camera_last_diff = {camera_target.x - camera.x, camera_target.y - camera.y};
        LCD.Clear();
        level.draw(camera);
        player.draw(camera);
        LCD.Update();

        if (Keyboard.isPressed(KEY_ESCAPE)) Menu::PauseMenu();
    }
}
