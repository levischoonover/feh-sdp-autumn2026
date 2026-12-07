#ifndef GAME_H
#define GAME_H

#include <vector>

#include "tigr.h"

// The persistent statistics the game tracks across sessions: saved to
// stats.txt next to the executable and listed on the statistics page.
//
// Members:
//   coins: number of coins collected so far.
//   jumps: total number of jumps the player has performed.
//   blocks_walked: total horizontal distance the player has walked, in
//          tiles.
//   deaths: total number of times the player has died.
//   player_spawn_x: horizontal world coordinate of the last checkpoint
//           the player touched; 0 while no checkpoint has been reached,
//           so the level's start point is used instead.
//   player_spawn_y: vertical world coordinate of the last checkpoint
//           the player touched; 0 while no checkpoint has been reached.
//
// Author: Levi Schoonover.
struct Statistics {
  int coins = 0;
  int jumps = 0;
  double blocks_walked = 0;
  int deaths = 0;
  double player_spawn_x = 0;
  double player_spawn_y = 0;
};

class Level;

// The game state: the statistics tracked across sessions, the saved
// collectibles layer, and the heads-up display drawn on top of the
// level. Loads and saves the save files that live next to the
// executable.
//
// Members:
//   stats: the statistics tracked and persisted between sessions.
//   collecibles_layer: tile ids of the collectibles layer read from
//          collectibles.txt; empty when no save exists, in which case
//          the level starts with the collectibles the map defines.
//   hud_tigr: the heads-up display image, loaded from
//          bin/assets/HUD/Base-01.png.
//   g_argv0: the executable path passed to main, used to locate the
//          save files next to the executable.
//
// Author: Levi Schoonover.
class Game {
 public:
  // Constructs the game state: loads the HUD image, reads the statistics
  // from stats.txt, and reads the saved collectibles layer from
  // collectibles.txt, both next to the executable. A save file that
  // cannot be opened shows a fatal error and halts the program.
  //
  // Args:
  //   argv0: the executable path passed to main, used to locate the
  //          save files.
  //
  // Returns: nothing; the object is constructed.
  //
  // Author: Levi Schoonover.
  Game(char* argv0);

  // Destroys the game state. The body is empty: the save files are
  // written explicitly by save(), not by the destructor.
  //
  // Args: none.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  ~Game();

  // Draws the heads-up display on top of the level: the coin panel from
  // the HUD image, the coin icon tile, and the coin count.
  //
  // Args:
  //   level: the level providing the tile size used to scale the HUD
  //          panel and the coin icon tile id.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void draw(const Level& level) const;

  // Saves the game: restores the level's pending tile replacements,
  // writes the statistics to stats.txt, and writes the collectibles
  // layer to collectibles.txt, both next to the executable.
  //
  // Args:
  //   level: the level whose pending tile replacements are restored and
  //          whose collectible_layer tiles are written out.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void save(Level& level);

  Statistics stats;
  std::vector<int> collecibles_layer;

 private:
  Tigr* hud_tigr;
  char* g_argv0;
};

#endif  // GAME_H