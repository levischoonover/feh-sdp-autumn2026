#include "game.h"

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <tigr.h>

#include <filesystem>
#include <fstream>
#include <iostream>

#include "level.h"

void load_fail2() {
  LCD.SetFontScale(0.5);
  LCD.WriteAt("Error loading level", 5, 5);
  LCD.WriteAt("Error in game.cpp", 5, 25);
  LCD.Update();
  Sleep(999999999);
}

std::ifstream read_next_to_exe(const char* argv0,
                               const std::filesystem::path& filename) {
  std::filesystem::path exe_dir =
      std::filesystem::absolute(argv0).parent_path();
  std::filesystem::path full_path = exe_dir / filename;

  std::ofstream(full_path, std::ios::app);

  return std::ifstream(full_path);
}

std::ofstream write_next_to_exe(const char* argv0,
                                const std::filesystem::path& filename) {
  std::filesystem::path exe_dir =
      std::filesystem::absolute(argv0).parent_path();
  return std::ofstream(exe_dir / filename);
}

Game::Game(char* argv0) {
  g_argv0 = argv0;
  // Load HUD image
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

Game::~Game() {}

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

void Game::draw(const Level& level) const {
  // Draw HUD on screen
  tigrBlitAlpha(LCD.getScreen(),        // Destination
                hud_tigr,               // Source
                0,                      // Destination X
                0,                      // Destination Y
                level.tile_size * 1.5,  // Source X
                level.tile_size * 3,    // Source Y
                level.tile_size * 2.5,  // Width
                level.tile_size * 1,    // Height
                0.7                     // Alpha
  );
  level.draw_tile(level.coin_tile_gid, 0, 0);
  LCD.SetFontScale(0.5);
  LCD.SetFontColor(0x000000);
  LCD.WriteAt(stats.coins, 15, 1);
}
