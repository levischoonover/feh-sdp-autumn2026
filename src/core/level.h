#ifndef LEVEL_H
#define LEVEL_H

#include <tigr.h>

#include <queue>
#include <unordered_map>
#include <vector>

#include "mob.h"
#include "types.h"

// One tileset of the map: the image it was loaded from and the first
// global tile id its tiles are numbered with.
//
// Members:
//   first_gid: global id of the tileset's first tile; a tile's position
//              within the tileset image is gid - first_gid.
//   tigr:      the tileset's image, loaded from its .tsx source file.
//
// Author: Levi Schoonover.
struct Tileset {
  int first_gid;
  Tigr* tigr;
};

// One tile layer of the map, stored and drawn in row-major order.
//
// Members:
//   tiles:    tile global ids, row-major, map_width entries per row.
//   parallax: how strongly the layer moves with the camera; 1.0 moves
//             one-to-one with the camera, smaller values lag behind.
//   opacity:  alpha the layer is drawn with (1.0 is opaque).
//
// Author: Levi Schoonover.
struct Layer {
  std::vector<int> tiles;
  Coords parallax;
  float opacity;
};

// One full-screen image layer of the map (a Tiled imagelayer), drawn
// behind the tile layers.
//
// Members:
//   parallax:  how strongly the image moves with the camera.
//   offset:    pixel offset applied on top of the parallax-adjusted
//              position.
//   repeat_x:  true tiles the image horizontally until the screen is
//              covered; false draws it once, clamped to the screen.
//   repeat_y:  repeat_x for the vertical direction.
//   opacity:   alpha the image is drawn with (1.0 is opaque).
//   tigr:      the image, loaded from its source file.
//
// Author: Levi Schoonover.
struct ImageLayer {
  Coords parallax;
  Coords offset;
  bool repeat_x;
  bool repeat_y;
  float opacity;
  Tigr* tigr;
};

// A tile animation: the frames to cycle through and when each one
// starts, in milliseconds.
//
// Members:
//   frames:      tile global ids of the animation frames, in order.
//   frame_times: cumulative start time of each frame, in milliseconds.
//   total_time:  duration of one full cycle, in milliseconds; the frame
//                to show is selected from the current time modulo this
//                value.
//
// Author: Levi Schoonover.
struct Animation {
  std::vector<int> frames;
  std::vector<int> frame_times;
  int total_time;
};

// A collectible tile that was picked up and must be restored later.
//
// Members:
//   idx:               index into the collectibles layer to restore.
//   tile_id:           tile id to put back at that index.
//   replacement_time:  TimeNowMSec value at which to restore the tile.
//
// Author: Levi Schoonover.
struct TileReplacement {
  int idx;
  int tile_id;
  unsigned long replacement_time;
};

// How a terrain tile behaves when something collides with it.
//
// Members:
//   Block:      fully solid from every side.
//   Platform:   one-way: solid only when something lands on it from
//               above.
//   SlabTop:    solid only in the top half of the tile.
//   SlabBottom: solid only in the bottom half of the tile.
//   SlabLeft:   solid only in the left half of the tile.
//   SlabRight:  solid only in the right half of the tile.
//   Jump:       a jump pad: touching the top of the tile launches the
//               collider upward.
//   Checkpoint: saves the game and triggers the confetti when touched.
//   Win:        the level goal; touching it wins the game.
//   None:       no collision (empty space).
//
// Author: Levi Schoonover.
enum class Collision {
  Block,
  Platform,
  SlabTop,
  SlabBottom,
  SlabLeft,
  SlabRight,
  Jump,
  Checkpoint,
  Win,
  None
};

// What a collectible tile grants when it is picked up.
//
// Members:
//   Coin:       increments the coin statistic.
//   DoubleJump: grants one extra air jump; the tile reappears after a
//               short delay.
//   None:       not a collectible; no tile is currently mapped to this
//               value.
//
// Author: Levi Schoonover.
enum class Collectible { Coin, DoubleJump, None };

// A mob spawn point from the map: where to put the mob and which kind.
//
// Members:
//   coords: spawn position in world pixels.
//   mt:     the kind of mob to spawn.
//
// Author: Levi Schoonover.
struct MobSpawn {
  Coords coords;
  MobType mt;
};

class Game;
class Player;

// The game level: everything loaded from the Tiled map file
// (bin/maps/test.tmx) -- tilesets, layers, animations, spawn points --
// plus the live state ticked and drawn each frame: the mobs, the
// collectibles, and the confetti celebration.
//
// Members:
//   map_width:  width of the map, in tiles.
//   terrain_type: collision behavior of each terrain tile, indexed
//               row-major (y * map_width + x).
//   collectible_tiles: maps a collectible tile's global id to what it
//               grants.
//   coin_tile_gid: global id of the coin icon tile drawn in the HUD.
//   collectible_layer: the live collectibles layer; picked-up tiles are
//               zeroed here as the player collects them.
//   collectible_layer_original: the collectibles layer as the map
//               defines it, used by reset().
//   player_spawn: world position of the map's "Start" object.
//   tile_size:  size of one tile, in pixels.
//   tile_replacement_queue: collectibles picked up that must be put
//               back, with the time each should reappear.
//   death_tiles: maps a tile global id to true when the tile kills on
//               contact.
//   death_layer: per-terrain-tile deadly flag, indexed like
//               terrain_type.
//   confetti_start: TimeNowMSec value when the confetti was last
//               triggered; the burst is drawn for one second after it.
//   confetti_time: constexpr duration of the confetti animation;
//               currently unused by any code.
//   confetti_location: world position (top-left of the 128 px burst)
//               where the confetti is drawn.
//   mobs: the live mobs, ticked and drawn each frame.
//   jump_pad_velocity: upward velocity a jump pad imparts, in pixels
//               per tick.
//   layers: the map's tile layers in draw order.
//   tilesets: the loaded tilesets, in the order the map declares them.
//   image_layers: the map's full-screen image layers, drawn first.
//   animated_tiles: maps an animated tile's global id to its animation.
//   original_mobs: the mob spawn points as the map defines them, used
//               to respawn the mobs after a reset or a death.
//
// Author: Levi Schoonover.
class Level {
 public:
  // Constructs the level from the Tiled map file bin/maps/test.tmx:
  // reads the tile size, loads every tileset (each .tsx file is parsed
  // for the tiles' collision behavior, collectibles, animations, and
  // deadly flags) plus the confetti tileset, reads the imagelayers,
  // parses the tile layers (the Terrain layer also fills terrain_type
  // and death_layer, and the Collectibles layer is restored from the
  // game's save when present), and reads the objectgroups for the
  // player start point and the mob spawn points, which are then
  // spawned. A file that cannot be loaded shows a fatal error and halts
  // the program.
  //
  // Args:
  //   game: the game whose saved collectibles layer (collecibles_layer)
  //         seeds the level's collectibles when it is not empty.
  //
  // Returns: nothing; the object is constructed.
  //
  // Author: Levi Schoonover.
  Level(Game& game);

  // Advances the level by one tick: restores one collectible whose
  // replacement time has arrived, then ticks every mob.
  //
  // Args:
  //   player: the player the mobs react to.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void tick(const Player& player);

  // Draws the level for one frame: the image layers, the tile layers
  // and the collectibles layer (only the tiles visible on screen), the
  // confetti burst, and the mobs, all adjusted for the camera position
  // and their parallax factors.
  //
  // Args:
  //   camera: top-left world coordinate of the visible screen area, in
  //           pixels.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void draw(Coords camera) const;

  int map_width;
  std::vector<Collision> terrain_type;
  std::unordered_map<int, Collectible> collectible_tiles;
  int coin_tile_gid;
  Layer collectible_layer;
  Layer collectible_layer_original;
  Coords player_spawn{};
  int tile_size;

  // Draws one tile by global id at a screen position. gid 0 (empty)
  // draws nothing. Animated tiles resolve to their current frame
  // first; the confetti frame (tile_size2 128) times its animation from
  // confetti_start so the burst replays from the beginning. The
  // tileset owning the gid is found by scanning first_gid, and the tile
  // is blitted from that tileset image with the given opacity.
  //
  // Args:
  //   gid:        global tile id to draw.
  //   x, y:       screen position of the tile's top-left corner, in
  //               pixels.
  //   opacity:    alpha the tile is drawn with (default 1.0, opaque).
  //   tile_size2: drawn tile size in pixels; 0 (default) uses the
  //               level's tile_size.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void draw_tile(int gid, int x, int y, float opacity = 1.0,
                 int tile_size2 = 0) const;

  std::queue<TileReplacement> tile_replacement_queue;
  std::unordered_map<int, bool> death_tiles;
  std::vector<bool> death_layer;
  int confetti_start;
  static constexpr int confetti_time = 16 * 64 / 5;
  Coords confetti_location;

  // Restores the level to its starting state: the collectibles layer
  // is reset to the map's original layout, or to the game's saved
  // collectibles when they exist, and every mob is respawned from the
  // map's spawn points.
  //
  // Args:
  //   game: the game whose saved collectibles layer is used when it is
  //         not empty.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void reset(Game& game);

  // Puts every pending tile replacement back immediately, so the saved
  // collectibles state matches what is on screen when the game is
  // saved. Called by Game::save().
  //
  // Args: none.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void save();

  std::vector<Mob> mobs;
  static constexpr double jump_pad_velocity = 2.7;

 private:
  std::vector<Layer> layers;
  std::vector<Tileset> tilesets;
  std::vector<ImageLayer> image_layers;
  std::unordered_map<int, Animation> animated_tiles;
  std::vector<MobSpawn> original_mobs;
};

#endif  // LEVEL_H