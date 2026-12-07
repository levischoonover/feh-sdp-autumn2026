// player.cpp -- implementation of the Player class: the player
// character (Ducky). Handles the keyboard input, the movement physics
// (run, jump, double jump, wall jump, ledge grab, and dash),
// collisions with the terrain, collectibles, checkpoints, and mobs,
// the statistics, the death/respawn and win cycles, and the sprite
// animations and sounds.
//
// Outside sources referenced by this file:
//   - FEH simulator libraries (lib/simulator_libraries, a git submodule
//     of code.osu.edu/fehelectronics/proteus_software): FEHLCD.h
//     provides the LCD drawing API and screen access; FEHKeyboard.h
//     provides the Keyboard input singleton; FEHSound.h provides
//     FEHSound for the sound effects; FEHUtility.h provides
//     TimeNowMSec(); tigr.h provides image loading, bitmap creation,
//     filling, and blitting.
//
// Author: Levi Schoonover.

#include "player.h"

#include <FEHKeyboard.h>
#include <FEHLCD.h>
#include <FEHSound.h>
#include <FEHUtility.h>

// Small tolerance subtracted from the edges of the collision box so a
// box resting exactly on a tile boundary does not count as touching it.
//
// Author: Levi Schoonover.
constexpr double EPSILON = 0.000001;

// Sound effect played when the player jumps.
//
// Author: Levi Schoonover.
FEHSound jump("level/sounds/jump.wav");

// Sound effect played when the player collects a coin.
//
// Author: Levi Schoonover.
FEHSound coin("level/sounds/coin.wav");

// Sound effect played when the player dashes.
//
// Author: Levi Schoonover.
FEHSound dash("level/sounds/dash.wav");

// Sound effect played when the player is launched by a jump pad.
//
// Author: Levi Schoonover.
FEHSound bounce("level/sounds/bounce.wav");

// Sound effect played when the player reaches a checkpoint and the game
// is saved.
//
// Author: Levi Schoonover.
FEHSound checkpoint2("level/sounds/checkpoint2.wav");

// Sound effect played when the player takes fall damage from a hard
// landing.
//
// Author: Levi Schoonover.
FEHSound drop("level/sounds/drop.wav");

// Sound effect played when the player dies.
//
// Author: Levi Schoonover.
FEHSound death("level/sounds/death.wav");

// Second damage sound layered with the death sound.
//
// Author: Levi Schoonover.
FEHSound death2("level/sounds/minecraft damage.wav");

// Sound effect played when the player collects a double-jump pickup.
//
// Author: Levi Schoonover.
FEHSound doublejump("level/sounds/doublejump.wav");

// Constructs the player: the starting position is the saved checkpoint
// position (stats.player_spawn_x/y) when one exists -- the saved values
// are nonzero -- otherwise the level's start point, raised by the
// collision box height; every animation's sprite sheet is loaded and
// its mirrored copy precomputed; and the full-screen death overlay
// bitmap is created and filled with translucent red.
//
// Args:
//   level: the level providing the start position.
//   game:  the game whose saved spawn position overrides the level's
//          start point when nonzero.
//
// Returns: nothing; the object is constructed.
//
// Author: Levi Schoonover.
Player::Player(const Level& level, const Game& game)
    : position{game.stats.player_spawn_x != 0 ? game.stats.player_spawn_x
                                              : level.player_spawn.x,
               game.stats.player_spawn_y != 0 ? game.stats.player_spawn_y
                                              : level.player_spawn.y - size.y} {
  for (size_t i = 0; i < num_animations; i++) {
    sprites[i] = tigrLoadImage(sprite_filepaths[i]);

    sprites_flipped[i] = tigrBitmap(sprites[i]->w, sprites[i]->h);
    for (int x = 0; x < sprites[i]->w; x++) {
      tigrBlit(sprites_flipped[i], sprites[i],
               (x / sprite_size + 1) * sprite_size - (x + 1) % sprite_size, 0,
               x, 0, 1, sprite_size);
    }
  }

  death_overlay = tigrBitmap(LCD_WIDTH, LCD_HEIGHT);
  tigrFill(death_overlay, 0, 0, LCD_WIDTH, LCD_HEIGHT, {170, 0, 0, 255});
}

// Advances the player by one tick: reads the keyboard input (arrows or
// WASD to move, up to jump, down to drop through platforms, space to
// dash), runs the movement physics (run acceleration, jumping from the
// ground, a wall, or a collected double jump, with ledge-climb and
// wall-jump variants, variable jump height, a dash with cooldown,
// gravity, and air resistance), resolves collisions against the
// terrain (including half-tiles, one-way platforms, deadly tiles, and
// jump pads), handles collectible, checkpoint, and mob contact (which
// kills the player), updates the statistics (jumps, coins, blocks
// walked), runs the death/respawn and win cycles, and updates the
// animation state.
//
// Args:
//   level: the level providing the terrain, collectibles, mobs, and
//          checkpoints, and receiving the confetti and save requests.
//   game:  the game whose statistics are updated and whose save is
//          written at a checkpoint.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Player::tick(Level& level, Game& game) {
  if (win) win_ticks++;
  if (win_ticks > 300) {
    win_screen = true;
    win = false;
    win_ticks = 0;
  }

  auto die = [&]() {
    dead = true;
    death.setVolume(0.3);
    death.play();
    death2.setVolume(0.3);
    death2.play();
  };

  double starting_stats_x = position.x;

  double slowdown = 1;
  if (dead) {
    animation_frame++;
    if (animation_frame >= dead_ticks) respawn = true;
    slowdown = 0.1;
  }

  if (fall_hurt > 0) {
    fall_hurt--;
    animation_frame++;
    return;
  }

  const bool input_left =
      (Keyboard.isPressed(KEY_LEFT) || Keyboard.isPressed(KEY_A)) && !dead;
  const bool input_right =
      (Keyboard.isPressed(KEY_RIGHT) || Keyboard.isPressed(KEY_D)) && !dead;
  const bool input_up =
      (Keyboard.isPressed(KEY_UP) || Keyboard.isPressed(KEY_W)) && !dead;
  const bool input_down =
      (Keyboard.isPressed(KEY_DOWN) || Keyboard.isPressed(KEY_S)) && !dead;
  const bool input_dash = Keyboard.isPressed(KEY_SPACE) && !dead;
  if (input_left != input_right && !on_wall) facing_right = input_right;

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
    if (tt == Collision::Win) {
      win = true;
      return Collision::Checkpoint;
    }
    if (tt == Collision::Jump &&
        static_cast<int>(coords.y) % level.tile_size >= level.tile_size - 1)
      this_tile_jump_pad = true;
    return tt;
  };

  if (!dead && idx_at_coords(position) == -1) die();

  if (input_dash && dash_remaining == 0) {
    dash_remaining = dash_ticks;
    animation_frame = 0;
    velocity.x = (facing_right ? 1 : -1) * dash_vel;
    velocity.y = 0;
    dash.setVolume(1);
    dash.play();
  }

  if (dash_remaining > 0) {
    dash_remaining--;
    if (dash_remaining == 0) dash_remaining = -dash_cooldown_ticks;
    animation_frame++;
    position.x += velocity.x;
    const double x1b = position.x + EPSILON;
    const double x2b = position.x + size.x - EPSILON;
    const double y1b = position.y + EPSILON;
    const double y2b = position.y + size.y - EPSILON;
    if (velocity.x > 0 && (tile_at_coords({x2b, y1b}) == Collision::Block ||
                           tile_at_coords({x2b, y2b}) == Collision::Block)) {
      position.x = static_cast<int>(position.x + size.x) / level.tile_size *
                       level.tile_size -
                   size.x;
      velocity.x = 0;
    }
    if (velocity.x < 0 && (tile_at_coords({x1b, y1b}) == Collision::Block ||
                           tile_at_coords({x1b, y2b}) == Collision::Block)) {
      position.x = (static_cast<int>(position.x) / level.tile_size + 1) *
                   level.tile_size;
      velocity.x = 0;
    }
    animation_status = AnimationStatus::Dash;
    return;
  }

  if (dash_remaining < -1) dash_remaining++;
  if (dash_remaining == -1 && on_ground) dash_remaining = 0;

  this_tile_jump_pad = false;
  if (input_down) on_wall = false;
  const double target_vel_x =
      (input_left ? -move_speed : 0) + (input_right ? move_speed : 0);
  const bool decelerating = target_vel_x < velocity.x ^ velocity.x < 0;
  if (!on_wall)
    velocity.x += (target_vel_x - velocity.x) * move_acceleration *
                  (on_ground ? 1 : acc_mult_in_air) *
                  (decelerating ? acc_mult_decelerating : 1) *
                  (post_wall_jump ? acc_mult_after_wall_jump : 1) * slowdown;
  if (input_up &&
      (on_ground || (double_jump && !up_input_buffered) ||
       (on_wall && !up_input_buffered)) &&
      !up_input_consumed) {
    if (velocity.y > -jump_strength) velocity.y = -jump_strength;
    up_input_consumed = true;
    double_jump = false;
    if (on_wall) {
      if (on_ledge &&
          ((on_right_wall && input_right) || (!on_right_wall && input_left))) {
        velocity.y *= ledge_jump_penalty;
      } else {
        velocity.x = move_speed * (on_right_wall ? -1 : 1);
        post_wall_jump = true;
      }
      on_wall = false;
    }
    game.stats.jumps++;
    jump.setVolume(0.2);
    jump.play();
  } else {
    if (!(on_wall && on_ledge))
      velocity.y += gravity *
                    ((velocity.y < 0 && !post_jump_pad)
                         ? (input_up ? gravity_mult_input_held
                                     : gravity_mult_input_released)
                         : 1) *
                    slowdown;
    velocity.y += velocity.y * velocity.y *
                  (on_wall ? wall_air_resistance : air_resistance) *
                  (velocity.y > 0 ? -1 : 1);
    if (velocity.y >= 0) {
      post_wall_jump = false;
      post_jump_pad = false;
    }
  }
  if (!input_up) up_input_consumed = false;
  up_input_buffered = input_up;

  on_ground = false;
  real_last_tile_type = Collision::None;
  position.y += velocity.y * slowdown;
  this_tile_kills_you = false;
  const double x1 = position.x + EPSILON;
  const double x2 = position.x + size.x - EPSILON;
  const double y1 = position.y + EPSILON;
  const double y2 = position.y + size.y - EPSILON;
  if (  // Collision Down
      (velocity.y > 0 && (tile_at_coords({x1, y2}) == Collision::Block ||
                          tile_at_coords({x2, y2}) == Collision::Block)) ||
      (  // Special case for platform collision
          velocity.y > 0 && (!input_down || down_input_buffered) &&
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
    if (velocity.y > fall_hurt_threshold) {
      fall_hurt = fall_hurt_ticks;
      drop.setVolume(1);
      drop.play();
    }
    velocity.y = 0;
    on_ground = true;
    on_wall = false;
    if (this_tile_kills_you && real_last_tile_type != Collision::SlabTop) {
      die();
      velocity.y = -jump_strength;
    }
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
  down_input_buffered = input_down;

  if (on_wall) {
    on_wall = tile_at_coords(
                  {position.x + (on_right_wall ? size.x + EPSILON : -EPSILON),
                   position.y + size.y / 2}) == Collision::Block;
  } else {
    real_last_tile_type = Collision::None;
    this_tile_kills_you = false;
    position.x += velocity.x * slowdown;
    const double x1b = position.x + EPSILON;
    const double x2b = position.x + size.x - EPSILON;
    const double y1b = position.y + EPSILON;
    const double y2b = position.y + size.y - EPSILON;
    auto latch_onto_wall = [&](const Coords& top_corner) {
      // If you found this comment, congratulations! visit levischoonover.dev
      // for a free cookie
      if (tile_at_coords(top_corner) != Collision::Block ||
          tile_at_coords({top_corner.x, position.y + size.y / 2}) !=
              Collision::Block ||
          velocity.y <= 0 || input_down ||
          tile_at_coords(
              {x1b + size.x / 2, y1b + size.y / 2 + level.tile_size}) ==
              Collision::Block)
        return;
      on_wall = true;
      on_right_wall = velocity.x > 0;
      on_ledge = tile_at_coords({top_corner.x, top_corner.y - velocity.y}) ==
                 Collision::None;
      if (on_ledge)
        position.y =
            static_cast<int>(position.y / level.tile_size) * level.tile_size;
      velocity.y = 0;
    };

    if (velocity.x > 0 && (tile_at_coords({x2b, y1b}) == Collision::Block ||
                           tile_at_coords({x2b, y2b}) == Collision::Block)) {
      if (this_tile_kills_you && real_last_tile_type != Collision::SlabLeft) {
        die();
        velocity.x = -jump_strength;
      } else {
        latch_onto_wall({x2b, y1b});
        velocity.x = 0;
      }
      position.x =
          static_cast<int>(position.x + size.x) / level.tile_size *
              level.tile_size -
          size.x +
          (real_last_tile_type == Collision::SlabRight ? level.tile_size / 2
                                                       : 0);
    }
    if (velocity.x < 0 && (tile_at_coords({x1b, y1b}) == Collision::Block ||
                           tile_at_coords({x1b, y2b}) == Collision::Block)) {
      if (this_tile_kills_you && real_last_tile_type != Collision::SlabRight) {
        die();
        velocity.x = jump_strength;
      } else {
        latch_onto_wall({x1b, y1b});
        velocity.x = 0;
      }
      position.x =
          (static_cast<int>(position.x) / level.tile_size + 1) *
              level.tile_size -
          (real_last_tile_type == Collision::SlabLeft ? level.tile_size / 2
                                                      : 0);
    }
  }

  if (this_tile_jump_pad) {
    velocity.y = -level.jump_pad_velocity;
    post_jump_pad = true;
    bounce.setVolume(0.4);
    bounce.play();
  }
  tile_at_coords({position.x + size.x / 2, position.y + size.y - EPSILON});
  if (velocity.y == 0 && this_tile_jump_pad) {
    velocity.y = -level.jump_pad_velocity;
    post_jump_pad = true;
    bounce.setVolume(0.4);
    bounce.play();
  }

  const int idx =
      idx_at_coords({position.x + size.x / 2, position.y + size.y / 2});
  if (idx != -1 &&
      level.collectible_tiles.contains(level.collectible_layer.tiles[idx])) {
    int tile_id = level.collectible_layer.tiles[idx];
    Collectible c_type = level.collectible_tiles[tile_id];
    if (c_type == Collectible::Coin) {
      game.stats.coins++;
      coin.setVolume(0.25);
      coin.play();
    }
    if (c_type == Collectible::DoubleJump) {
      double_jump = true;
      level.tile_replacement_queue.push(
          {idx, tile_id,
           TimeNowMSec() + 2000});  // the level restores it after 2 s
      doublejump.setVolume(0.1);
      doublejump.play();
    }

    level.collectible_layer.tiles[idx] = 0;
  }

  if (tile_at_coords({position.x + size.x / 2, position.y + size.x / 2}) ==
      Collision::Checkpoint) {
    if (!touching_checkpoint) {
      checkpoint2.setVolume(0.2);
      checkpoint2.play();
      game.stats.player_spawn_x = position.x;
      game.stats.player_spawn_y = position.y;
      game.save(level);
      level.confetti_start = TimeNowMSec();
      level.confetti_location = {position.x + size.x / 2 - 64,
                                 position.y + size.y / 2 - 64};
    }
    touching_checkpoint = true;
  } else {
    touching_checkpoint = false;
  }

  for (Mob mob : level.mobs) {
    if (!dead && mob.position.x < position.x + size.x &&
        mob.position.x + mob.size.x > position.x &&
        mob.position.y < position.y + size.y &&
        mob.position.y + mob.size.y > position.y) {
      velocity.y = -jump_strength;
      die();
    }
  }

  AnimationStatus new_as;
  if (dead)
    new_as = AnimationStatus::Dead;
  else if (dash_remaining > 0)
    new_as = AnimationStatus::Dash;
  else if (fall_hurt > 0)
    new_as = AnimationStatus::Land;
  else if (on_wall)
    new_as = on_ledge ? AnimationStatus::Ledge : AnimationStatus::Wall;
  else if (velocity.y < 0)
    new_as = AnimationStatus::Jump;
  else if (velocity.y > 0)
    new_as = AnimationStatus::Fall;
  else if (velocity.x > 0.1 || velocity.x < -0.1)
    new_as = AnimationStatus::Walk;
  else
    new_as = AnimationStatus::Idle;
  if (new_as != animation_status) {
    animation_status = new_as;
    animation_frame = 0;
  } else {
    animation_frame++;
  }

  double x = starting_stats_x - position.x;
  game.stats.blocks_walked += (x < 0 ? -x : x) / level.tile_size;
}

// Draws the player: blits the current animation frame from the sprite
// sheet -- the mirrored copy when the player faces left, because the
// sheets are stored facing right -- offset from the camera by
// draw_offset. The landing animation holds on its second frame, and
// the red death overlay fades in over the screen while dead.
//
// Args:
//   camera: top-left world coordinate of the visible screen area, in
//           pixels.
//
// Returns: nothing.
//
// Author: Levi Schoonover.
void Player::draw(const Coords& camera) const {
  size_t sprite_idx = static_cast<size_t>(animation_status);

  int frame = animation_frame / animation_length[sprite_idx];
  if (animation_status == AnimationStatus::Land && frame > 1) frame = 1;

  tigrBlitAlpha(
      LCD.getScreen(),
      facing_right ? sprites[sprite_idx] : sprites_flipped[sprite_idx],
      position.x - camera.x + draw_offset.x,
      position.y - camera.y + draw_offset.y,
      frame * sprite_size % sprites[sprite_idx]->w, 0, sprite_size, sprite_size,
      1.0);

  if (dead) {
    float x = animation_frame * 0.0005;
    if (x > 1.0) x = 1.0;
    tigrBlitAlpha(LCD.getScreen(), death_overlay, 0, 0, 0, 0, LCD_WIDTH,
                  LCD_HEIGHT, x);
  }
}