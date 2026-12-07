// game.cpp -- implementation of the Game class: loads and saves the
// persistent save files (stats.txt and collectibles.txt) that live next
// to the executable, and draws the heads-up display.
//
// Outside sources referenced by this file:
//   - FEH simulator libraries (lib/simulator_libraries, a git submodule
//     of code.osu.edu/fehelectronics/proteus_software): FEHLCD.h
//     provides the LCD drawing API and screen access; FEHUtility.h
//     provides Sleep(); tigr.h provides tigrLoadImage and tigrBlitAlpha
//     for loading and blitting the HUD image.
//   - C++ standard library: <filesystem> for locating the files next to
//     the executable, <fstream> for std::ifstream and std::ofstream.
//
// Author: Levi Schoonover.

#include "game.h"

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <tigr.h>

#include <filesystem>
#include <fstream>
#include <iostream>

#include "level.h"

// Displays a fatal error on the LCD when a save file cannot be opened
// and halts the program by sleeping far longer than the program runs.
//
// Args: none.
//
// Returns: nothing; the call never returns in practice.
//
// Author: Levi Schoonover.
void load_fail2() {
  LCD.SetFontScale(0.5);
  LCD.WriteAt("Error loading level", 5, 5);
  LCD.WriteAt("Error in game.cpp", 5, 25);
  LCD.Update();
  Sleep(999999999);
}

// Opens a save file for reading next to the executable. The file is
// created first if it does not exist yet, so the first run starts with
// empty (default) values instead of failing.
//
// Args:
//   argv0:    the executable path passed to main, used to locate the
//             directory the executable was started from.
//   filename: name of the save file, relative to that directory.
//
// Returns: an std::ifstream for the file; the stream is not open when
//          the file could not be created or opened.
//
// Author: Levi Schoonover.
std::ifstream read_next_to_exe(const char* argv0,
                               const std::filesystem::path& filename) {
  std::filesystem::path exe_dir =
      std::filesystem::absolute(argv0).parent_path();
  std::filesystem::path full_path = exe_dir / filename;

  std::ofstream(full_path, std::ios::app);

  return std::ifstream(full_path);
}

// Opens a save file for writing next to the executable, replacing any
// existing contents.
//
// Args:
//   argv0:    the executable path passed to main, used to locate the
//             directory the executable was started from.
//   filename: name of the save file, relative to that directory.
//
// Returns: an std::ofstream for the file; the stream is not open when
//          the file could not be opened.
//
// Author: Levi Schoonover.
std::ofstream write_next_to_exe(const char* argv0,
                                const std::filesystem::path& filename) {
  std::filesystem::path exe_dir =
      std::filesystem::absolute(argv0).parent_path();
  return std::ofstream(exe_dir / filename);
}

// Constructs the game state: stores the executable path, loads the HUD
// image, reads the statistics from stats.txt, and reads the saved
// collectibles layer from collectibles.txt. Both save files live next
// to the executable; if either cannot be opened, a fatal error is shown
// and the program halts.
//
// Args:
//   argv0: the executable path passed to main, used to locate the save
//          files.
//
// Returns: nothing; the object is constructed.
//
// Author: Levi Schoonover.
Game::Game(char* argv0) {
  g_argv0 = argv0;
  hud_tigr = tigrLoadImage("bin/assets/HUD/Base-01.png");

  std::ifstream in = read_next_to_exe(g_argv0, "stats.txt");
  if (!in.is_open()) {
    load_fail2();
  }
  in >> stats.coins >> stats.jumps >> stats.blocks_walked >> stats.deaths >>
      stats.player_spawn_x >> stats.player_spawn_y;
  in.close();  // release the file before we ever write to it

  std::ifstream in_collectibles = read_next_to_exe(g_argv0, "collectibles.txt");
  if (!in_collectibles.is_open()) {
    load_fail2();
  }
  int v;
  while (in_collectibles >> v) collecibles_layer.push_back(v);
}

// Destroys the game state. The body is empty: the save files are
// written explicitly by save(), not by the destructor.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
Game::~Game() {}

// Saves the game: asks the level to put its pending tile replacements
// back, writes the statistics to stats.txt, and writes the collectibles
// layer to collectibles.txt, both next to the executable. A file that
// cannot be opened is skipped, leaving it unchanged.
//
// Args:
//   level: the level whose pending tile replacements are restored first
//          and whose collectible_layer tiles are written out.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Game::save(Level& level) {
  level.save();

  std::ofstream out = write_next_to_exe(g_argv0, "stats.txt");
  if (!out.is_open()) return;

  out << stats.coins << ' ' << stats.jumps << ' ' << stats.blocks_walked << ' '
      << stats.deaths << ' ' << stats.player_spawn_x << ' '
      << stats.player_spawn_y << '\n';

  std::ofstream out_collectibles =
      write_next_to_exe(g_argv0, "collectibles.txt");
  if (!out_collectibles.is_open()) return;

  for (auto c : level.collectible_layer.tiles) {
    out_collectibles << c << ' ';
  }
}

// Draws the heads-up display on top of the level: blits the coin panel
// from the HUD image at 70% opacity (sized from the level's tile size),
// draws the coin icon tile at the top-left corner of the screen, and
// writes the coin count next to it.
//
// Args:
//   level: the level providing the tile size used to scale the HUD
//          panel and the coin icon tile id.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Game::draw(const Level& level) const {
  tigrBlitAlpha(LCD.getScreen(), hud_tigr, 0, 0, level.tile_size * 1.5,
                level.tile_size * 3, level.tile_size * 2.5, level.tile_size * 1,
                0.7);
  level.draw_tile(level.coin_tile_gid, 0, 0);
  LCD.SetFontScale(0.5);
  LCD.SetFontColor(0x000000);
  LCD.WriteAt(stats.coins, 15, 1);
}