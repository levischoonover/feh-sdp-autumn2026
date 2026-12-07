// level.cpp -- implementation of the Level class: loads the Tiled map
// (bin/maps/test.tmx) and its tilesets with pugixml, builds the tile,
// image, and animation data, spawns the mobs, draws everything with
// parallax, and ticks the mobs and the collectible respawns.
//
// Outside sources referenced by this file:
//   - pugixml (lib/pugixml, a git submodule of github.com/zeux/pugixml):
//     parses the .tmx map and .tsx tileset XML files.
//   - FEH simulator libraries (lib/simulator_libraries, a git submodule
//     of code.osu.edu/fehelectronics/proteus_software): FEHLCD.h
//     provides the LCD drawing API, screen dimensions, and screen
//     access; FEHUtility.h provides Sleep() and TimeNowMSec(); tigr.h
//     provides image loading and blitting.
//   - C++ standard library: <cmath> for std::floor.
//
// Author: Levi Schoonover.

#include "level.h"

#include <FEHLCD.h>
#include <FEHUtility.h>
#include <tigr.h>

#include <cmath>
#include <pugixml.hpp>

#include "game.h"
#include "mob.h"

class Player;

// Loads the image referenced by a Tiled image node and returns it as a
// Tigr bitmap. The path from the Tiled file is rewritten so the image
// is looked for under bin/, where the build copies the assets.
//
// Args:
//   inode: the <image> node of a tileset or an imagelayer.
//
// Returns: the loaded Tigr image, or null when it could not be loaded.
//
// Author: Levi Schoonover.
Tigr* tigr_from_image_node(pugi::xml_node inode) {
  const std::string img_full_path = inode.attribute("source").value();
  const std::string img_path =
      "bin" + img_full_path.substr(img_full_path.find("/assets/"));
  return tigrLoadImage(img_path.c_str());
}

// Computes the camera position a parallax layer should be drawn at.
//
// Args:
//   camera:   the real camera position, in world pixels.
//   parallax: the layer's parallax factor; 1.0 tracks the camera one-to-
//             one, smaller values lag behind.
//
// Returns: the parallax-adjusted camera position, in pixels.
//
// Author: Levi Schoonover.
Coords parallax_effect(const Coords& camera, const Coords& parallax) {
  return {(camera.x + LCD_WIDTH / 2.0) * parallax.x - LCD_WIDTH / 2.0,
          (camera.y + LCD_HEIGHT / 2.0) * parallax.y - LCD_HEIGHT / 2.0};
}

// Displays a fatal error on the LCD when the map or a tileset file
// cannot be loaded and halts the program by sleeping far longer than
// the program runs.
//
// Args: none.
//
// Returns: nothing; the call never returns in practice.
//
// Author: Levi Schoonover.
void load_fail() {
  LCD.SetFontScale(0.5);
  LCD.WriteAt("Error loading level", 5, 5);
  LCD.WriteAt("Try running the executable from project root?", 5, 25);
  LCD.Update();
  Sleep(999999999);
}

// Draws one tile by global id at a screen position. gid 0 (empty) draws
// nothing. Animated tiles resolve to their current frame first; the
// confetti frame (tile_size2 128) times its animation from
// confetti_start so the burst replays from the beginning. The tileset
// owning the gid is found by scanning first_gid, and the tile is blitted
// from that tileset image with the given opacity.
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
void Level::draw_tile(int gid, int x, int y, float opacity,
                      int tile_size2) const {
  if (tile_size2 == 0) tile_size2 = tile_size;
  if (gid == 0) return;

  if (animated_tiles.contains(gid)) {
    Animation anim = animated_tiles.at(gid);
    int time =
        (tile_size2 == 128 ? TimeNowMSec() - confetti_start : TimeNowMSec()) %
        anim.total_time;
    int i = 0;
    while (i + 1 < anim.frame_times.size() && anim.frame_times[i + 1] <= time)
      i++;
    gid = anim.frames[i];
  }

  int i;
  for (i = 0; i < tilesets.size(); i++) {
    if (tilesets[i].first_gid > gid) break;
  }
  const Tileset& tileset = tilesets[i - 1];

  tigrBlitAlpha(
      LCD.getScreen(), tileset.tigr, x, y,
      (gid - tileset.first_gid) * tile_size2 % tileset.tigr->w,
      (gid - tileset.first_gid) * tile_size2 / tileset.tigr->w * tile_size2,
      tile_size2, tile_size2, opacity);
}

// Clamps a value to a range.
//
// Template parameters:
//   T: the numeric type of the bounds and of the value.
//
// Args:
//   min: lower bound.
//   val: value to clamp.
//   max: upper bound.
//
// Returns: min when val is below min, max when val is above max,
//          otherwise val.
//
// Author: Levi Schoonover.
template <typename T>
T clamp(T min, T val, T max) {
  if (val < min) return min;
  if (val > max) return max;
  return val;
}

// Constructs the level from the Tiled map file bin/maps/test.tmx: reads
// the tile size, loads every tileset (each .tsx file is parsed for the
// tiles' collision behavior, collectibles, animations, and deadly
// flags) plus the confetti tileset, reads the imagelayers, parses the
// tile layers (the Terrain layer also fills terrain_type and
// death_layer, and the Collectibles layer is restored from the game's
// save when present), and reads the objectgroups for the player start
// point and the mob spawn points, which are then spawned. A file that
// cannot be loaded shows a fatal error and halts the program.
//
// Args:
//   game: the game whose saved collectibles layer (collecibles_layer)
//         seeds the level's collectibles when it is not empty.
//
// Returns: nothing; the object is constructed.
//
// Author: Levi Schoonover.
Level::Level(Game& game) {
  pugi::xml_document doc;
  pugi::xml_parse_result result = doc.load_file("bin/maps/test.tmx");
  if (!result) load_fail();
  pugi::xml_node map_node = doc.child("map");
  tile_size = map_node.attribute("tilewidth").as_int();

  std::unordered_map<int, Collision> tile_types;

  auto process_tileset = [&](const std::string& real_source_path,
                             const int first_gid) {
    pugi::xml_document ts_doc;
    pugi::xml_parse_result ts_result =
        ts_doc.load_file(real_source_path.c_str());
    if (!ts_result) load_fail();
    pugi::xml_node ts_node = ts_doc.child("tileset");

    Tigr* const tigr = tigr_from_image_node(ts_node.child("image"));
    tilesets.push_back({first_gid, tigr});

    for (pugi::xml_node tile_node = ts_node.child("tile"); tile_node;
         tile_node = tile_node.next_sibling("tile")) {
      const int gid = tile_node.attribute("id").as_int() + first_gid;

      const std::string collision =
          tile_node.child("properties")
              .find_child_by_attribute("property", "name", "collision")
              .attribute("value")
              .value();
      if (collision == "platform")
        tile_types[gid] = Collision::Platform;
      else if (collision == "slabtop")
        tile_types[gid] = Collision::SlabTop;
      else if (collision == "slabbottom")
        tile_types[gid] = Collision::SlabBottom;
      else if (collision == "slableft")
        tile_types[gid] = Collision::SlabLeft;
      else if (collision == "slabright")
        tile_types[gid] = Collision::SlabRight;
      else if (collision == "jump")
        tile_types[gid] = Collision::Jump;
      else if (collision == "checkpoint")
        tile_types[gid] = Collision::Checkpoint;
      else if (collision == "win")
        tile_types[gid] = Collision::Win;
      else
        tile_types[gid] = Collision::Block;

      const std::string c_type =
          tile_node.child("properties")
              .find_child_by_attribute("property", "name", "collectible")
              .attribute("value")
              .value();
      if (c_type == "coin") {
        collectible_tiles[gid] = Collectible::Coin;
      }
      if (c_type == "coinhud") {
        coin_tile_gid = gid;
      }
      if (c_type == "doublejump")
        collectible_tiles[gid] = Collectible::DoubleJump;

      pugi::xml_node animation_node = tile_node.child("animation");
      if (animation_node) {
        Animation a;
        int time = 0;
        for (pugi::xml_node frame_node = animation_node.child("frame");
             frame_node; frame_node = frame_node.next_sibling("frame")) {
          a.frames.push_back(frame_node.attribute("tileid").as_int() +
                             first_gid);
          a.frame_times.push_back(time);
          time += frame_node.attribute("duration").as_int();
        }
        a.total_time = time;
        animated_tiles[gid] = std::move(a);
      }

      if (tile_node.child("properties")
              .find_child_by_attribute("property", "name", "deadly")
              .attribute("value")
              .as_bool())
        death_tiles[gid] = true;
    }
  };

  for (pugi::xml_node tileset_node = map_node.child("tileset"); tileset_node;
       tileset_node = tileset_node.next_sibling("tileset")) {
    const std::string source_path = tileset_node.attribute("source").value();
    const std::string real_source_path =
        "bin/tilesets" + source_path.substr(source_path.find_last_of('/'));
    process_tileset(real_source_path,
                    tileset_node.attribute("firstgid").as_int());
  }

  process_tileset("bin/tilesets/Confetti.tsx", 1000000);

  for (pugi::xml_node imglayer_node = map_node.child("imagelayer");
       imglayer_node;
       imglayer_node = imglayer_node.next_sibling("imagelayer")) {
    image_layers.push_back(
        {{imglayer_node.attribute("parallaxx").as_double(1.0),
          imglayer_node.attribute("parallaxy").as_double(1.0)},
         {imglayer_node.attribute("offsetx").as_double(0),
          imglayer_node.attribute("offsety").as_double(0)},
         imglayer_node.attribute("repeatx").as_bool(false),
         imglayer_node.attribute("repeaty").as_bool(false),
         imglayer_node.attribute("opacity").as_float(1.0),
         tigr_from_image_node(imglayer_node.child("image"))});
  }

  for (pugi::xml_node layer_node = map_node.child("layer"); layer_node;
       layer_node = layer_node.next_sibling("layer")) {
    map_width = layer_node.attribute("width").as_int();

    const std::string layer_text = layer_node.child("data").text().get();
    std::vector<int> layer_tiles;
    size_t idx_start = 0;
    size_t idx_end = layer_text.find(',');
    while (idx_end != std::string::npos) {
      const int tile_id =
          std::stoi(layer_text.substr(idx_start, idx_end - idx_start));
      layer_tiles.push_back(tile_id);
      idx_start = idx_end + 1;
      idx_end = layer_text.find(',', idx_start);

      if (std::string(layer_node.attribute("name").value()) == "Terrain") {
        terrain_type.push_back(tile_types.contains(tile_id)
                                   ? tile_types[tile_id]
                               : tile_id == 0 ? Collision::None
                                              : Collision::Block);
        death_layer.push_back(death_tiles.contains(tile_id));
      }
    }
    layer_tiles.push_back(std::stoi(layer_text.substr(idx_start)));

    if (std::string(layer_node.attribute("name").value()) == "Collectibles") {
      if (game.collecibles_layer.empty()) {
        collectible_layer_original = {layer_tiles, {1.0, 1.0}, 1.0};
        collectible_layer = {std::move(layer_tiles), {1.0, 1.0}, 1.0};
      } else {
        collectible_layer = {
            std::move(game.collecibles_layer), {1.0, 1.0}, 1.0};
      }
    } else {
      layers.push_back({std::move(layer_tiles),
                        {layer_node.attribute("parallaxx").as_double(1.0),
                         layer_node.attribute("parallaxy").as_double(1.0)},
                        layer_node.attribute("opacity").as_float(1.0)});
    }
  }

  for (pugi::xml_node objectgroup_node = map_node.child("objectgroup");
       objectgroup_node;
       objectgroup_node = objectgroup_node.next_sibling("objectgroup")) {
    pugi::xml_node start_obj =
        objectgroup_node.find_child_by_attribute("object", "name", "Start");
    if (start_obj) {
      player_spawn.x = start_obj.attribute("x").as_double();
      player_spawn.y = start_obj.attribute("y").as_double();
    }

    for (pugi::xml_node obj_node = objectgroup_node.child("object"); obj_node;
         obj_node = obj_node.next_sibling("object")) {
      std::string name = obj_node.attribute("name").value();
      Coords sp{obj_node.attribute("x").as_double(),
                obj_node.attribute("y").as_double()};
      if (name == "Spawn Bee")
        original_mobs.emplace_back(sp, MobType::Bee);
      else if (name == "Spawn Boar")
        original_mobs.emplace_back(sp, MobType::Boar);
      else if (name == "Spawn Snail")
        original_mobs.emplace_back(sp, MobType::Snail);
    }

    for (auto m : original_mobs) {
      mobs.emplace_back(m.coords, m.mt);
    }
  }
}

// Advances the level by one tick: restores one collectible whose
// replacement time has arrived (a double-jump pickup reappears a few
// seconds after being taken), then ticks every mob against the player.
//
// Args:
//   player: the player the mobs react to.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Level::tick(const Player& player) {
  if (!tile_replacement_queue.empty()) {
    TileReplacement trq_item = tile_replacement_queue.front();
    if (trq_item.replacement_time <= TimeNowMSec()) {
      tile_replacement_queue.pop();
      collectible_layer.tiles[trq_item.idx] = trq_item.tile_id;
    }
  }

  for (auto& mob : mobs) {
    mob.tick(*this, player);
  }
}

// Draws the whole level for one frame: first the image layers (with
// parallax, offset, and optional tiling in each direction), then each
// tile layer and the collectibles layer (only the tiles visible on
// screen are drawn, with parallax), then the confetti burst for one
// second after confetti_start, and finally every mob.
//
// Args:
//   camera: top-left world coordinate of the visible screen area, in
//           pixels.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Level::draw(Coords camera) const {
  for (const auto& img_layer : image_layers) {
    Coords pcamera = parallax_effect(camera, img_layer.parallax);
    pcamera.x -= img_layer.offset.x;
    pcamera.y -= img_layer.offset.y;

    auto draw_img = [&](const Coords& dest_pos) {
      tigrBlitAlpha(LCD.getScreen(), img_layer.tigr, dest_pos.x, dest_pos.y, 0,
                    0, img_layer.tigr->w, img_layer.tigr->h, img_layer.opacity);
    };
    auto negative_mod = [](double a, double b) {
      return a - b * (std::floor(a / b) + 1);
    };
    auto do_y_axis = [&](double x) {
      if (img_layer.repeat_y) {
        for (double y = negative_mod(pcamera.y, img_layer.tigr->h);
             y < LCD_HEIGHT; y += img_layer.tigr->h) {
          draw_img({x, y});
        }
      } else {
        // clamp so a non-repeating image does not extend past the screen
        draw_img({x, clamp(static_cast<double>(LCD_HEIGHT - img_layer.tigr->h),
                           -pcamera.y, 0.0)});
      }
    };
    if (img_layer.repeat_x) {
      for (double x = negative_mod(pcamera.x, img_layer.tigr->w); x < LCD_WIDTH;
           x += img_layer.tigr->w) {
        do_y_axis(x);
      }
    } else {
      do_y_axis(clamp(static_cast<double>(LCD_WIDTH - img_layer.tigr->w),
                      -pcamera.x, 0.0));
    }
  }

  auto draw_layer = [&](const Layer& layer) {
    const Coords pcamera = parallax_effect(camera, layer.parallax);

    for (int x = pcamera.x / tile_size;
         x <= (pcamera.x + LCD_WIDTH) / tile_size; x++) {
      for (int y = pcamera.y / tile_size;
           y <= (pcamera.y + LCD_HEIGHT) / tile_size; y++) {
        const int layer_idx = y * map_width + x;
        if (layer_idx < 0 || layer_idx >= layer.tiles.size() || x < 0 ||
            x >= map_width)
          continue;
        int tile_id = layer.tiles[layer_idx];

        draw_tile(tile_id, x * tile_size - pcamera.x, y * tile_size - pcamera.y,
                  layer.opacity);
      }
    }
  };

  for (const auto& layer : layers) {
    draw_layer(layer);
  }
  draw_layer(collectible_layer);
  if (TimeNowMSec() - confetti_start < 1000)
    draw_tile(1000000, confetti_location.x - camera.x,
              confetti_location.y - camera.y, 1.0, 128);

  for (const auto& mob : mobs) {
    mob.draw(camera);
  }
}

// Puts every pending tile replacement back immediately, so the saved
// collectibles state matches what is on screen when the game is saved.
//
// Args: none.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Level::save() {
  while (!tile_replacement_queue.empty()) {
    TileReplacement trq_item = tile_replacement_queue.front();
    tile_replacement_queue.pop();
    collectible_layer.tiles[trq_item.idx] = trq_item.tile_id;
  }
}

// Restores the level to its starting state: the collectibles layer is
// reset to the map's original layout, or to the game's saved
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
void Level::reset(Game& game) {
  if (game.collecibles_layer.empty()) {
    collectible_layer = collectible_layer_original;
  } else {
    collectible_layer = {std::move(game.collecibles_layer), {1.0, 1.0}, 1.0};
  }

  mobs.clear();
  for (auto m : original_mobs) {
    mobs.emplace_back(m.coords, m.mt);
  }
}