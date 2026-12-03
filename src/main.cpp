#include <iostream>

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>

#include "core/menu.h"
#include "core/player.h"
#include "core/level.h"

template <typename T>
void sometimes_log(const T& msg) {
    static int count = 0;
    if (count % 100 == 0) std::cout << msg << std::endl;
    count++;
}

int main() {
    constexpr unsigned long ms_per_tick = 5; // 200 tps

    // reset time and grab initial time
    ResetTime();
    auto lastTime = TimeNowMSec();
    unsigned long elapsed = 0;

    Level level{}; // Load level
    Player player{level};
    constexpr double camera_acceleration_y = 0.008;
    constexpr double camera_offset_y = -15;
    constexpr double camera_diff_factor_y = 0.15;
    double camera_last_diff_y = 0;
    Coords camera{player.position.x - LCD_WIDTH / 2, player.position.y - LCD_HEIGHT / 2 + camera_offset_y};

    Menu::MainMenu();

    // Game loop
    while (true)
    {
        // Update time
        const auto now = TimeNowMSec();
        elapsed += now - lastTime;
        elapsed = elapsed > 50 ? 50 : elapsed;
        sometimes_log(now - lastTime);
        lastTime = now;

        // Tick
        while (elapsed >= ms_per_tick) {
            player.tick(level); // If you want to pass elapsed here you can but im lazy lol
            elapsed -= ms_per_tick;
        }

        // Draw
        camera.x = player.position.x - LCD_WIDTH / 2;
        const double camera_target_y = player.position.y - LCD_HEIGHT / 2 + camera_offset_y;
        camera.y += (camera_target_y - camera.y) * camera_acceleration_y + camera_last_diff_y * camera_diff_factor_y;
        camera_last_diff_y = camera_target_y - camera.y;
        LCD.Clear();
        level.draw(camera);
        player.draw(camera);
        LCD.Update();

        if (Keyboard.isPressed(KEY_ESCAPE)) Menu::PauseMenu();
    }
}
