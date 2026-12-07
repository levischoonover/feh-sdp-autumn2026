// main.cpp -- entry point of the game: builds the game state, level,
// and player, shows the main menu, and runs the fixed-timestep game
// loop (tick, camera, draw) with the theme music, the pause and win
// menus, and the death/respawn handling.
//
// Outside sources referenced by this file:
//   - FEH simulator libraries (lib/simulator_libraries, a git submodule
//     of code.osu.edu/fehelectronics/proteus_software): FEHLCD.h
//     provides the LCD drawing API; FEHKeyboard.h provides the
//     Keyboard input singleton; FEHSound.h provides FEHSound for the
//     theme and respawn sounds; FEHUtility.h provides ResetTime() and
//     TimeNowMSec().
//
// Author: Levi Schoonover.

#include <FEHKeyboard.h>
#include <FEHLCD.h>
#include <FEHSound.h>
#include <FEHUtility.h>

#include "core/game.h"
#include "core/level.h"
#include "core/menu.h"
#include "core/mob.h"
#include "core/player.h"

// Sound effect played when the player respawns after a death.
//
// Author: Levi Schoonover.
FEHSound respawn("level/sounds/respawn.wav");

// Program entry point: loads the game state (which reads the save
// files), builds the level and the player, and shows the main menu; a
// RESET chosen in the menu rebuilds everything from the wiped save.
// The theme music then loops while a fixed-timestep game loop runs at
// 200 ticks per second: each iteration advances the simulation by as
// many 5 ms ticks as have elapsed (the backlog is capped at 50 ms),
// handles respawns after a death, moves the camera (locked horizontally
// to the player and smoothed vertically with a threshold speed-up and
// an accumulated-error correction), and draws the level, the player,
// and the HUD. Escape (or winning) pauses the music and opens the
// pause menu; leaving the menu restarts the theme and re-bases the
// timers.
//
// Args:
//   argc: the argument count; unnamed in the signature and unused.
//   argv: the command-line arguments; argv[0], the executable path, is
//         used to locate the save files and to rebuild the game state
//         after a reset or a death.
//
// Returns: nothing; the game loop never exits, so this function never
//          returns (QUIT exits the process from the menu).
//
// Author: Levi Schoonover.
int main(int, char* argv[]) {
  constexpr unsigned long ms_per_tick = 5;

  ResetTime();
  auto last_time = TimeNowMSec();
  unsigned long elapsed = 0;

  Game game{argv[0]};
  Level level{game};
  Player player{level, game};
  constexpr double camera_acceleration = 0.005;
  constexpr double camera_threshold = 30;
  constexpr double camera_threshold_speedup = 0.1;
  constexpr double camera_error_response = 0.002;
  constexpr double camera_e_r_under_threshold = 0.3;
  double camera_error_acc = 0;
  Coords camera{player.position.x - (LCD_WIDTH - player.size.x) / 2,
                player.position.y - LCD_HEIGHT / 2.0};

  auto rebuild_after_reset = [&]() {
    game = Game{argv[0]};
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

  while (true) {
    const auto now = TimeNowMSec();
    elapsed += now - last_time;
    elapsed = elapsed > 50 ? 50 : elapsed;
    last_time = now;

    if (now - song_started >= song_duration) {
      theme.restart();
      song_started = now;
    }

    while (elapsed >= ms_per_tick) {
      player.tick(level, game);
      if (player.respawn) {
        game = Game{argv[0]};
        level.reset(game);
        player = Player(level, game);
        game.stats.deaths++;
        respawn.setVolume(0.1);
        respawn.play();
        camera.y = player.position.y - LCD_HEIGHT / 2.0;
      }
      level.tick(player);
      elapsed -= ms_per_tick;

      camera.x = player.position.x - (LCD_WIDTH - player.size.x) / 2;
      const double camera_target_y = player.position.y - LCD_HEIGHT / 2.0;
      camera.y += (camera_target_y - camera.y) * camera_acceleration;
      const double dist_from_thresh =
          camera_target_y - camera.y - camera_threshold;
      if (dist_from_thresh > 0)
        camera.y += dist_from_thresh * camera_threshold_speedup;
      camera_error_acc += dist_from_thresh;
      if (camera_error_acc < 0) camera_error_acc = 0;
      camera.y += camera_error_acc * camera_error_response *
                  (dist_from_thresh < 0 ? camera_e_r_under_threshold : 1);
    }

    LCD.Clear();
    level.draw(camera);
    player.draw(camera);
    game.draw(level);
    LCD.Update();

    if (Keyboard.isPressed(KEY_ESCAPE) || player.win_screen) {
      theme.pause();

      if (Menu::PauseMenu(game, player.win_screen ? "You Win!" : "PAUSE MENU"))
        rebuild_after_reset();
      player.win_screen = false;

      theme.restart();
      song_started = TimeNowMSec();
      last_time = TimeNowMSec();
      elapsed = 0;
    }
  }
}