// mob.cpp -- implementation of the Mob class: the bee, boar, and snail
// enemies. Each mob loads its sprite sheets, runs the simple
// type-specific AI, collides with the terrain, and plays its
// animations.
//
// Outside sources referenced by this file:
//   - FEH simulator libraries (lib/simulator_libraries, a git submodule
//     of code.osu.edu/fehelectronics/proteus_software): FEHLCD.h
//     provides the LCD drawing API and screen access; FEHSound.h
//     provides FEHSound for the bounce effect; FEHUtility.h provides
//     Sleep(); tigr.h provides image loading, bitmap creation, and
//     blitting.
//
// Author: Levi Schoonover.

#include <FEHLCD.h>
#include <FEHSound.h>
#include <FEHUtility.h>

// Bounce sound effect played when a mob is launched by a jump pad.
//
// Author: Levi Schoonover.
FEHSound bounce2("level/sounds/bounce.wav");

#include "level.h"
#include "mob.h"
#include "player.h"

// Small tolerance subtracted from the edges of a collision box so a box
// resting exactly on a tile boundary does not count as touching it.
//
// Author: Levi Schoonover.
constexpr double EPSILON = 0.000001;

// Computes the squared distance between two points, avoiding the square
// root when only relative distances are compared.
//
// Args:
//   a: first point.
//   b: second point.
//
// Returns: the squared Euclidean distance between a and b.
//
// Author: Levi Schoonover.
double dist_squared(Coords a, Coords b) {
  double xdist = (a.x - b.x) > 0 ? (a.x - b.x) : -(a.x - b.x);
  double ydist = (a.y - b.y) > 0 ? (a.y - b.y) : -(a.y - b.y);
  return xdist * xdist + ydist * ydist;
}

// Displays a fatal error on the LCD when a mob sprite file cannot be
// loaded and halts the program by sleeping far longer than the program
// runs.
//
// Args: none.
//
// Returns: nothing; the call never returns in practice.
//
// Author: Levi Schoonover.
void load_fail3() {
  LCD.SetFontScale(0.5);
  LCD.WriteAt("Error loading level", 5, 5);
  LCD.WriteAt("Could not find sprite files", 5, 25);
  LCD.Update();
  Sleep(999999999);
}

// Constructs a mob of the given kind: sets the type-specific collision
// box (raised by its height so the mob stands on the spawn point),
// animation list and lengths, sprite sheet paths, drawing offset, and
// movement parameters, then loads each sprite sheet and precomputes its
// horizontally mirrored copy for drawing in the opposite direction. A
// sprite file that cannot be loaded shows a fatal error and halts the
// program.
//
// Args:
//   sp: the spawn position (the mob's feet), in world pixels.
//   mt: the kind of mob to create.
//
// Returns: nothing; the object is constructed.
//
// Author: Levi Schoonover.
Mob::Mob(Coords sp, MobType mt) : position{sp}, mt{mt} {
  switch (mt) {
    case MobType::Bee:
      size = {10, 10};
      position.y -= size.y;
      animation_index = static_cast<size_t>(AnimationStatusBee::Fly);
      num_animations = static_cast<size_t>(AnimationStatusBee::last);
      sprite_filepaths = {"bin/assets/Mob/Small Bee/Fly/Fly-Sheet.png",
                          "bin/assets/Mob/Small Bee/Attack/Attack-Sheet.png",
                          "bin/assets/Mob/Small Bee/Hit/Hit-Sheet.png"};
      animation_length = {20, 20, 20};
      sprite_size = {64, 64};
      draw_offset = {-27, -27};
      dead_ticks = 100;
      jump_strength = 10;
      move_speed = 0.25;
      break;
    case MobType::Boar:
      size = {20, 20};
      position.y -= size.y;
      animation_index = static_cast<size_t>(AnimationStatusBoar::Walk);
      num_animations = static_cast<size_t>(AnimationStatusBoar::last);
      sprite_filepaths = {"bin/assets/Mob/Boar/Walk/Walk-Base-Sheet.png",
                          "bin/assets/Mob/Boar/Run/Run-Sheet.png",
                          "bin/assets/Mob/Boar/Hit-Vanish/Hit-Sheet.png",
                          "bin/assets/Mob/Boar/Idle/Idle-Sheet.png"};
      animation_length = {30, 15, 20, 20};
      sprite_size = {48, 32};
      draw_offset = {-15, -12};
      dead_ticks = 100;
      jump_strength = 1;
      move_speed = 0.16;
      break;
    case MobType::Snail:
      size = {16, 13};
      position.y -= size.y;
      animation_index = static_cast<size_t>(AnimationStatusSnail::Walk);
      num_animations = static_cast<size_t>(AnimationStatusSnail::last);
      sprite_filepaths = {"bin/assets/Mob/Snail/walk-Sheet.png",
                          "bin/assets/Mob/Snail/Hide-Sheet.png",
                          "bin/assets/Mob/Snail/Unhide-Sheet.png",
                          "bin/assets/Mob/Snail/Dead-Sheet.png"};
      animation_length = {40, 40, 40, 40};
      sprite_size = {48, 32};
      draw_offset = {-15, -19};
      dead_ticks = 100;
      jump_strength = 2;
      move_speed = 0.05;
      break;
  }

  for (size_t i = 0; i < num_animations; i++) {
    Tigr* normal = tigrLoadImage(sprite_filepaths[i]);
    if (!normal) load_fail3();
    sprites.push_back(normal);

    Tigr* reversed = tigrBitmap(normal->w, normal->h);
    for (int x = 0; x < normal->w; x++) {
      tigrBlit(
          reversed, normal,
          (x / sprite_size.x + 1) * sprite_size.x - (x + 1) % sprite_size.x, 0,
          x, 0, 1, sprite_size.y);
    }
    sprites_flipped.push_back(reversed);
  }
}

// Advances the mob by one tick: applies the type-specific AI (the bee
// drifts toward the player when within range and wanders otherwise; the
// boar charges at four times its walking speed while it has detected
// the player; the snail stops while the player is detected), moves the
// mob with gravity and jump-pad launches, resolves collisions against
// blocks, one-way platforms, half-tiles (slabs), and deadly tiles,
// turns the mob around at ledges it would walk off, kills it on deadly
// tiles or when it leaves the map, detects the player's proximity, and
// updates the animation state and frame counter. A dead mob only plays
// its slowed death animation.
//
// Args:
//   level:  the level whose terrain, tile size, map width, and jump pad
//           velocity the mob interacts with.
//   player: the player the mob's AI reacts to.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Mob::tick(const Level& level, const Player& player) {
  auto die = [&]() { dead = true; };

  if (dead) {
    animation_frame++;
    if (animation_frame >= dead_ticks) return;
    if (animation_frame % 5 != 0) return;
  }

  Collision real_last_tile_type = Collision::None;
  position.y += velocity.y;
  bool this_tile_kills_you = false;
  bool this_tile_jump_pad = false;
  const double x1 = position.x + EPSILON;
  const double x2 = position.x + size.x - EPSILON;
  const double y1 = position.y + EPSILON;
  const double y2 = position.y + size.y - EPSILON;

  auto idx_at_coords = [&level](const Coords& coords) {
    const int idx =
        static_cast<int>(coords.x) / level.tile_size +
        static_cast<int>(coords.y) / level.tile_size * level.map_width;
    if (idx < 0 || idx >= level.terrain_type.size() || coords.x < 0 ||
        coords.x > level.map_width * level.tile_size)
      return -1;
    return idx;
  };
  auto tile_at_coords = [&](const Coords& coords) {
    int idx = idx_at_coords(coords);
    if (idx == -1) return Collision::None;
    if (level.death_layer[idx]) this_tile_kills_you = true;
    Collision tt = level.terrain_type[idx];
    if (  // Account for slab tiles
        tt == Collision::SlabTop &&
            static_cast<int>(coords.y) % level.tile_size >=
                level.tile_size / 2 ||
        tt == Collision::SlabBottom &&
            static_cast<int>(coords.y) % level.tile_size <
                level.tile_size / 2 ||
        tt == Collision::SlabLeft &&
            static_cast<int>(coords.x) % level.tile_size >=
                level.tile_size / 2 ||
        tt == Collision::SlabRight &&
            static_cast<int>(coords.x) % level.tile_size < level.tile_size / 2)
      return Collision::None;
    if (tt == Collision::SlabBottom || tt == Collision::SlabTop ||
        tt == Collision::SlabLeft || tt == Collision::SlabRight) {
      if (real_last_tile_type == Collision::None) {
        real_last_tile_type = tt;
      }
      return Collision::Block;
    }
    if (tt == Collision::Jump &&
        static_cast<int>(coords.y) % level.tile_size >= level.tile_size - 1)
      this_tile_jump_pad = true;
    return tt;
  };

  if (idx_at_coords(position) == -1) die();

  const bool input_left = !wants_to_move_right;
  const bool input_right = wants_to_move_right;
  const bool input_up = wants_to_jump;
  if (input_left != input_right) facing_right = input_right;

  this_tile_jump_pad = false;
  double target_vel_x =
      (input_left ? -move_speed : 0) + (input_right ? move_speed : 0);
  if (mt == MobType::Boar && player_detected_ticks > 0) {
    target_vel_x *= 4;
    player_detected_ticks--;
  }
  if (mt == MobType::Snail && player_detected_ticks > 0) {
    target_vel_x = 0;
    player_detected_ticks--;
  }

  if (mt == MobType::Bee) {
    if (dist_squared(position, player.position) < 14000)
      velocity.y += position.y < player.position.y ? 0.002 : -0.002;
    velocity.y += velocity.y * velocity.y * (velocity.y > 0 ? -1 : 1) * 0.005;
    if (dist_squared(position, player.position) < 14000)
      velocity.x += position.x < player.position.x ? 0.002 : -0.002;
    else
      velocity.x +=
          static_cast<int>(bee_patrol / 500) % 2 == 0 ? 0.0015 : -0.0015;
    velocity.x += velocity.x * velocity.x * (velocity.x > 0 ? -1 : 1) * 0.005;
    facing_right = velocity.x > 0;
    bee_patrol++;
  } else {
    velocity.x += (target_vel_x - velocity.x) * move_acceleration;
    if (input_up && on_ground) {
      if (velocity.y > -jump_strength) velocity.y = -jump_strength;
      wants_to_jump = false;
    } else {
      velocity.y += gravity;
      velocity.y +=
          velocity.y * velocity.y * (velocity.y > 0 ? -1 : 1) * air_resistance;
    }
  }

  on_ground = false;
  if (  // Collision Down
      (velocity.y > 0 && (tile_at_coords({x1, y2}) == Collision::Block ||
                          tile_at_coords({x2, y2}) == Collision::Block)) ||
      (  // Special case for platform collision
          velocity.y > 0 &&
          static_cast<int>(y2) / level.tile_size !=
              static_cast<int>(y2 - velocity.y) / level.tile_size &&
          (tile_at_coords({x1, y2}) == Collision::Platform ||
           tile_at_coords({x2, y2}) == Collision::Platform))) {
    position.y =
        static_cast<int>(position.y + size.y) / level.tile_size *
            level.tile_size -
        size.y +
        (real_last_tile_type == Collision::SlabBottom ? level.tile_size / 2
                                                      : 0);
    velocity.y = 0;
    on_ground = true;
    if (this_tile_kills_you && real_last_tile_type != Collision::SlabTop) {
      die();
      velocity.y = -jump_strength;
    }
    if (wants_to_move_right && tile_at_coords({x2, y2}) == Collision::None &&
        tile_at_coords({x1 - level.tile_size, position.y + size.y - EPSILON}) ==
            Collision::None &&
        player_detected_ticks == 0)
      wants_to_move_right = false;
    if (!wants_to_move_right && tile_at_coords({x1, y2}) == Collision::None &&
        tile_at_coords({x2 + level.tile_size, position.y + size.y - EPSILON}) ==
            Collision::None &&
        player_detected_ticks == 0)
      wants_to_move_right = true;
  }
  if (velocity.y < 0 && (tile_at_coords({x1, y1}) == Collision::Block ||
                         tile_at_coords({x2, y1}) == Collision::Block)) {
    position.y =
        static_cast<int>(position.y + size.y) / level.tile_size *
            level.tile_size -
        (real_last_tile_type == Collision::SlabTop ? level.tile_size / 2 : 0);
    velocity.y = 0;
    if (this_tile_kills_you && real_last_tile_type != Collision::SlabBottom) {
      die();
      velocity.y = jump_strength;
    }
  }

  real_last_tile_type = Collision::None;
  this_tile_kills_you = false;
  position.x += velocity.x;
  const double x1b = position.x + EPSILON;
  const double x2b = position.x + size.x - EPSILON;
  const double y1b = position.y + EPSILON;
  const double y2b = position.y + size.y - EPSILON;

  if (velocity.x > 0 && (tile_at_coords({x2b, y1b}) == Collision::Block ||
                         tile_at_coords({x2b, y2b}) == Collision::Block)) {
    if (this_tile_kills_you && real_last_tile_type != Collision::SlabLeft) {
      die();
      velocity.x = -jump_strength;
    } else {
      velocity.x = 0;
      if (player_detected_ticks == 0 || mt != MobType::Boar) {
        wants_to_move_right = false;
      } else {
        wants_to_jump = true;
      }
    }
    position.x =
        static_cast<int>(position.x + size.x) / level.tile_size *
            level.tile_size -
        size.x +
        (real_last_tile_type == Collision::SlabRight ? level.tile_size / 2 : 0);
  }
  if (velocity.x < 0 && (tile_at_coords({x1b, y1b}) == Collision::Block ||
                         tile_at_coords({x1b, y2b}) == Collision::Block)) {
    if (this_tile_kills_you && real_last_tile_type != Collision::SlabRight) {
      die();
      velocity.x = jump_strength;
    } else {
      velocity.x = 0;
      if (player_detected_ticks == 0 || mt != MobType::Boar) {
        wants_to_move_right = true;
      } else {
        wants_to_jump = true;
      }
    }
    position.x =
        (static_cast<int>(position.x) / level.tile_size + 1) * level.tile_size -
        (real_last_tile_type == Collision::SlabLeft ? level.tile_size / 2 : 0);
  }

  if (this_tile_jump_pad) {
    velocity.y = -level.jump_pad_velocity;
    bounce2.setVolume(0.2);
    bounce2.play();
  }
  tile_at_coords({position.x + size.x / 2, position.y + size.y - EPSILON});
  if (velocity.y == 0 && this_tile_jump_pad) {
    velocity.y = -level.jump_pad_velocity;
    bounce2.setVolume(0.2);
    bounce2.play();
  }

  double distance_y_to_player =
      (player.position.y + player.size.y) - (position.y + size.y);
  double distance_x_to_player = player.position.x - position.x;
  if (velocity.y == 0 && distance_y_to_player > -0.1 &&
      distance_y_to_player < 0.1 &&
      distance_x_to_player < level.tile_size * 8 &&
      distance_x_to_player > -level.tile_size * 8 &&
      (player.position.x > position.x == wants_to_move_right)) {
    player_detected_ticks = 400;
  }

  size_t new_as;
  switch (mt) {
    case MobType::Bee:
      if (dead)
        new_as = static_cast<size_t>(AnimationStatusBee::Die);
      else if (velocity.x > 0.01 || velocity.x < -0.01 || velocity.y > 0.01 ||
               velocity.y < -0.01)
        new_as = static_cast<size_t>(AnimationStatusBee::Fly);
      else
        new_as = static_cast<size_t>(AnimationStatusBee::Attack);
      break;
    case MobType::Boar:
      if (dead)
        new_as = static_cast<size_t>(AnimationStatusBoar::Die);
      else if (velocity.x > 0.3 || velocity.x < -0.3)
        new_as = static_cast<size_t>(AnimationStatusBoar::Run);
      else if (velocity.x > 0.01 || velocity.x < -0.01)
        new_as = static_cast<size_t>(AnimationStatusBoar::Walk);
      else
        new_as = static_cast<size_t>(AnimationStatusBoar::Idle);
      break;
    case MobType::Snail:
      if (dead)
        new_as = static_cast<size_t>(AnimationStatusSnail::Die);
      else if (velocity.x > 0.01 || velocity.x < -0.01)
        new_as = static_cast<size_t>(AnimationStatusSnail::Walk);
      else if (player_detected_ticks < animation_length[static_cast<size_t>(
                                           AnimationStatusSnail::Unhide)] *
                                           8)
        new_as = static_cast<size_t>(AnimationStatusSnail::Unhide);
      else
        new_as = static_cast<size_t>(AnimationStatusSnail::Hide);
      break;
  }
  if (new_as != animation_index) {
    animation_index = new_as;
    animation_frame = 0;
  } else {
    animation_frame++;
    if (mt == MobType::Snail &&
        animation_index == static_cast<size_t>(AnimationStatusSnail::Hide) &&
        animation_frame > 7 * animation_length[animation_index])
      animation_frame = 7 * animation_length[animation_index];
  }
}

// Draws the mob: blits the current frame of its current animation from
// the sprite sheet, using the precomputed mirrored copy when the mob
// faces right, offset from the camera by draw_offset. A mob whose death
// animation has finished is not drawn.
//
// Args:
//   camera: top-left world coordinate of the visible screen area, in
//           pixels.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Mob::draw(const Coords& camera) const {
  if (dead && animation_frame >= dead_ticks) return;

  int frame = animation_frame / animation_length[animation_index];

  tigrBlitAlpha(LCD.getScreen(),
                facing_right ? sprites_flipped[animation_index]
                             : sprites[animation_index],
                position.x - camera.x + draw_offset.x,
                position.y - camera.y + draw_offset.y,
                frame * sprite_size.x % sprites[animation_index]->w, 0,
                sprite_size.x, sprite_size.y, 1.0);
}