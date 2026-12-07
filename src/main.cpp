#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>
#include <FEHSound.h>

#include <vector>

#include "core/menu.h"
#include "core/player.h"
#include "core/level.h"
#include "core/game.h"
#include "core/mob.h"

static const char* g_argv0 = nullptr;

FEHSound respawn("level/sounds/respawn.wav");

int main(int, char* argv[]) {
    constexpr unsigned long ms_per_tick = 5; // 200 tps

    // reset time and grab initial time
    ResetTime();
    auto last_time = TimeNowMSec();
    unsigned long elapsed = 0;

    Game game{argv[0]}; // Load game information from file
    Level level{game}; // Load level and tilesets
    Player player{level, game};
    constexpr double camera_acceleration = 0.005;
    constexpr double camera_threshold = 30;
    constexpr double camera_threshold_speedup = 0.1;
    constexpr double camera_error_response = 0.002;
    constexpr double camera_e_r_under_threshold = 0.3;
    double camera_error_acc = 0;
    Coords camera{player.position.x - (LCD_WIDTH - player.size.x) / 2, player.position.y - LCD_HEIGHT / 2.0};

    g_argv0 = argv[0];

    // RESET wipes the save files inside the menu rebuild the game state
    auto rebuild_after_reset = [&]() {
        game = Game{argv[0]}; // Load game information from file
        level.reset(game);
        player = Player(level, game);
        camera.x = player.position.x - (LCD_WIDTH - player.size.x) / 2;
        camera.y = player.position.y - LCD_HEIGHT / 2.0;
    };

    if (Menu::MainMenu(game)) rebuild_after_reset();

    FEHSound theme("level/sounds/theme.wav");
    theme.setVolume(0.22);
    constexpr unsigned long song_duration = 132.26667 * 1000;

    theme.play();
    auto song_started = TimeNowMSec();

    // Game loop
    while (true)
    {
        // Update time
        const auto now = TimeNowMSec();
        elapsed += now - last_time;
        elapsed = elapsed > 50 ? 50 : elapsed;
        last_time = now;

        // Music
        if (now - song_started >= song_duration) {
            theme.restart();
            song_started = now;
        }

        // Tick
        while (elapsed >= ms_per_tick) {
            player.tick(level, game);
            if (player.respawn) {
                game = Game{argv[0]}; // Load game information from file
                level.reset(game);
                player = Player(level, game);
                game.stats.deaths++;
                respawn.setVolume(0.1);
                respawn.play();
                camera.y = player.position.y - LCD_HEIGHT / 2.0;
            }
            level.tick(player);
            elapsed -= ms_per_tick;

            // Move camera
            camera.x = player.position.x - (LCD_WIDTH - player.size.x) / 2;
            const double camera_target_y = player.position.y - LCD_HEIGHT / 2.0;
            camera.y += (camera_target_y - camera.y) * camera_acceleration;
            const double dist_from_thresh = camera_target_y - camera.y - camera_threshold;
            if (dist_from_thresh > 0) camera.y += dist_from_thresh * camera_threshold_speedup;
            // Error accumulation
            camera_error_acc += dist_from_thresh;
            if (camera_error_acc < 0) camera_error_acc = 0;
            camera.y += camera_error_acc * camera_error_response * (dist_from_thresh < 0 ? camera_e_r_under_threshold : 1);
        }

        // Draw
        LCD.Clear();
        level.draw(camera);
        player.draw(camera);
        game.draw(level);
        LCD.Update();

        
        if (Keyboard.isPressed(KEY_ESCAPE) || player.win_screen) {
            theme.pause();
            
            if (Menu::PauseMenu(game, player.win_screen ? "You Win!" : "PAUSE MENU")) rebuild_after_reset();
            player.win_screen = false;

            theme.restart(); // Start from beginning
            song_started = TimeNowMSec();
            last_time = TimeNowMSec();
            elapsed = 0;
        }
    }
}
