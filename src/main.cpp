#include <FEHLCD.h>
#include <FEHUtility.h>
#include <FEHKeyboard.h>
#include <filesystem>
#include <fstream>
#include <iostream>

#include "core/menu.h"
#include "core/player.h"
#include "core/level.h"
#include "core/game.h"

struct Statistics
{
    int coins = 0;
    int jumps = 0;
    int blocks_walked = 0;
    int deaths = 0;
};

static Statistics* g_stats = nullptr;
static const char* g_argv0 = nullptr;

std::ifstream read_next_to_exe(const char* argv0, const std::filesystem::path& filename) {
    std::filesystem::path exe_dir = std::filesystem::absolute(argv0).parent_path();
    std::filesystem::path full_path = exe_dir / filename;

    std::ofstream(full_path, std::ios::app);

    return std::ifstream(full_path);
}

std::ofstream write_next_to_exe(const char* argv0, const std::filesystem::path& filename) {
    std::filesystem::path exe_dir = std::filesystem::absolute(argv0).parent_path();
    return std::ofstream(exe_dir / filename);
}

void save_stats_on_exit() {
    if (!g_stats || !g_argv0) return;

    std::ofstream out = write_next_to_exe(g_argv0, "stats.txt");
    if (!out.is_open()) return;

    out << g_stats->coins << ' '
        << g_stats->jumps << ' '
        << g_stats->blocks_walked << ' '
        << g_stats->deaths << '\n';
}

int main(int argc, char* argv[]) {
    constexpr unsigned long ms_per_tick = 5; // 200 tps

    // reset time and grab initial time
    ResetTime();
    auto lastTime = TimeNowMSec();
    unsigned long elapsed = 0;

    Game game{}; // Load game information from file
    Level level{game}; // Load level and tilesets
    Player player{level};
    constexpr double camera_acceleration = 0.005;
    constexpr double camera_threshold = 30;
    constexpr double camera_threshold_speedup = 0.1;
    constexpr double camera_error_response = 0.002;
    constexpr double camera_e_r_under_threshold = 0.3;
    double camera_error_acc = 0;
    Coords camera{player.position.x - (LCD_WIDTH - player.size.x) / 2, player.position.y - LCD_HEIGHT / 2.0};

    Statistics stats;

    std::ifstream in = read_next_to_exe(argv[0], "stats.txt");

    if (!in.is_open()) {
        std::cerr << "Could not open file\n";
        return 1;
    }

    in >> stats.coins >> stats.jumps >> stats.blocks_walked >> stats.deaths;
    in.close(); // release the file before we ever write to it

    // Register the save handler now that stats are safely loaded
    g_stats = &stats;
    g_argv0 = argv[0];
    std::atexit(save_stats_on_exit);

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
            if (player.respawn) {
                player = Player(level);
                stats.deaths++;
            }
            level.tick();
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

        if (Keyboard.isPressed(KEY_ESCAPE)) Menu::PauseMenu();
    }
}
