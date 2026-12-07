#ifndef PLAYER_H
#define PLAYER_H

#include <tigr.h>

#include <array>
#include <cstddef>

#include "game.h"
#include "level.h"
#include "types.h"

// The animations the player (Ducky) can play. The last enumerator is
// one past the final animation and is used as the animation count.
//
// Members:
//   Idle: standing still.
//   Walk: moving horizontally.
//   Jump: rising, after a jump or a bounce.
//   Fall: moving downward.
//   Wall: sliding on a wall.
//   Ledge: hanging on a ledge at the top of a wall.
//   Land: the landing pose, also shown during the brief hurt state
//         after a hard landing.
//   Dash: dashing horizontally.
//   Dead: the death animation.
//   last: sentinel: the number of player animations.
//
// Author: Levi Schoonover.
enum class AnimationStatus {
  Idle,
  Walk,
  Jump,
  Fall,
  Wall,
  Ledge,
  Land,
  Dash,
  Dead,
  last
};

// The player character (Ducky): position, velocity, and the movement
// physics (run, jump, double jump, wall jump, ledge grab, and dash),
// collisions with the terrain, collectibles, checkpoints, and mobs, the
// statistics, the death/respawn and win cycles, and the sprite
// animations.
//
// Members:
//   position: top-left corner of the player's collision box, in world
//             pixels.
//   size:     width and height of the collision box, in pixels.
//   respawn:  set when the death animation finishes; the game loop
//             rebuilds the player when it is true.
//   win_screen: set after the win celebration finishes; the game loop
//             shows the win menu when it is true.
//   velocity: current velocity, in pixels per tick.
//   fall_hurt: ticks of the hurt state remaining after landing faster
//             than fall_hurt_threshold; while positive, ticks only
//             count it down (0 when not hurt).
//   dash_remaining: ticks of the current dash remaining when positive;
//             negative values count the dash cooldown down toward
//             ready, and 0 means the dash is ready.
//   win:      true while the win celebration is running.
//   win_ticks: ticks elapsed in the win celebration; win_screen is
//             raised at 300.
//   touching_checkpoint: true while the player stands on a checkpoint
//             tile, so a checkpoint saves only once per visit.
//   up_input_consumed: true once the current up-press has been used for
//             a jump; cleared when the up key is released, so one
//             press cannot jump twice.
//   up_input_buffered: true while the up key was held on the previous
//             tick; a double jump or wall jump requires a fresh press.
//   down_input_buffered: true while the down key was held on the
//             previous tick; used so a fresh down-press drops the
//             player through a one-way platform.
//   on_ground: true while the player rests on a surface.
//   on_wall:  true while the player is latched onto a wall.
//   on_ledge: true while the player is on top of the wall it is latched
//             to; only valid when on_wall is true.
//   on_right_wall: true when the latched wall is on the player's right;
//             only valid when on_wall is true.
//   double_jump: true when a collected double-jump pickup is available;
//             any jump consumes it.
//   post_wall_jump: true while rising after a wall jump; horizontal
//             acceleration is reduced so the push-off carries.
//   real_last_tile_type: the slab side of the tile last collided with
//             in the current movement pass (None when there was no
//             slab collision); used to seat the player against
//             half-tiles.
//   this_tile_kills_you: set when a collision probe touched a deadly
//             tile; checked after the move to decide death.
//   this_tile_jump_pad: set when a collision probe touched a jump pad;
//             launches the player upward.
//   post_jump_pad: true while rising from a jump pad, so the
//             variable-jump-height gravity does not cut the bounce
//             short.
//   dead:     true once the player has been killed.
//   move_speed: target horizontal running speed, in pixels per tick.
//   move_acceleration: fraction of the speed difference applied per
//             tick.
//   acc_mult_in_air: acceleration multiplier while airborne.
//   acc_mult_after_wall_jump: acceleration multiplier while rising
//             after a wall jump.
//   acc_mult_decelerating: extra acceleration multiplier when slowing
//             down or reversing.
//   gravity:  constant downward acceleration, in pixels per tick
//             squared.
//   gravity_mult_input_held: gravity multiplier while rising with the
//             jump key held, for a higher jump.
//   gravity_mult_input_released: gravity multiplier while rising with
//             the jump key released, for a shorter hop.
//   jump_strength: upward speed a jump imparts, in pixels per tick.
//   air_resistance: quadratic drag coefficient applied to the vertical
//             velocity in air.
//   wall_air_resistance: larger drag coefficient applied to the
//             vertical velocity while on a wall.
//   ledge_jump_penalty: multiplier on the upward velocity when climbing
//             off a ledge.
//   fall_hurt_threshold: landing speed above which the hard-landing
//             hurt state triggers.
//   fall_hurt_ticks: duration of the hard-landing hurt state, in ticks.
//   dash_ticks: duration of a dash, in ticks.
//   dash_cooldown_ticks: dash cooldown after a dash ends, in ticks; the
//             dash is ready again only after the cooldown and once
//             back on the ground.
//   dash_vel: horizontal speed of a dash, in pixels per tick.
//   dead_ticks: ticks the death animation plays before the respawn flag
//             is raised.
//   animation_status: the animation currently playing.
//   animation_frame: ticks elapsed in the current animation.
//   facing_right: true when the player faces the right direction.
//   num_animations: number of player animations.
//   sprites:  one sprite sheet per animation, as loaded.
//   sprites_flipped: horizontally mirrored copies of each sprite sheet,
//             precomputed for drawing in the other direction.
//   sprite_filepaths: paths of the player sprite PNGs, one per
//             animation.
//   animation_length: number of ticks each sprite sheet frame is shown.
//   sprite_size: width and height of one frame in a sprite sheet.
//   draw_offset: pixel offset from the collision box to the sprite's
//             top-left corner when drawing.
//   death_overlay: full-screen bitmap blitted with growing alpha over
//             the screen during the death animation.
//
// Author: Levi Schoonover.
class Player {
 public:
  // Constructs the player: the starting position is the saved
  // checkpoint position (stats.player_spawn_x/y) when one exists -- the
  // saved values are nonzero -- otherwise the level's start point,
  // raised by the collision box height; every animation's sprite sheet
  // is loaded and its mirrored copy precomputed; and the full-screen
  // death overlay bitmap is created and filled with translucent red.
  //
  // Args:
  //   level: the level providing the start position.
  //   game:  the game whose saved spawn position overrides the level's
  //          start point when nonzero.
  //
  // Returns: nothing; the object is constructed.
  //
  // Author: Levi Schoonover.
  Player(const Level& level, const Game& game);

  // Advances the player by one tick: reads the keyboard input (arrows
  // or WASD to move, up to jump, down to drop through platforms, space
  // to dash), runs the movement physics (run acceleration, jumping from
  // the ground, a wall, or a collected double jump, with ledge-climb
  // and wall-jump variants, variable jump height, a dash with
  // cooldown, gravity, and air resistance), resolves collisions against
  // the terrain (including half-tiles, one-way platforms, deadly tiles,
  // and jump pads), handles collectible, checkpoint, and mob contact
  // (which kills the player), updates the statistics (jumps, coins,
  // blocks walked), runs the death/respawn and win cycles, and updates
  // the animation state.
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
  void tick(Level& level, Game& game);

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
  void draw(const Coords& camera) const;
  Coords position;
  static constexpr Coords size{12, 12};
  bool respawn{};
  bool win_screen{};

 private:
  Coords velocity{0, 0};
  int fall_hurt = 0;
  int dash_remaining = 0;
  bool win{};
  int win_ticks = 0;
  bool touching_checkpoint = true;
  bool up_input_consumed{};
  bool up_input_buffered{};
  bool down_input_buffered{};
  bool on_ground{};
  bool on_wall{};
  bool on_ledge{};
  bool on_right_wall{};
  bool double_jump{};
  bool post_wall_jump{};
  Collision real_last_tile_type{};
  bool this_tile_kills_you{};
  bool this_tile_jump_pad{};
  bool post_jump_pad{};
  bool dead{};
  static constexpr double move_speed = 0.72;
  static constexpr double move_acceleration = 0.05;
  static constexpr double acc_mult_in_air = 0.3;
  static constexpr double acc_mult_after_wall_jump = 0.4;
  static constexpr double acc_mult_decelerating = 2;
  static constexpr double gravity = 0.028;
  static constexpr double gravity_mult_input_held = 0.8;
  static constexpr double gravity_mult_input_released = 2;
  static constexpr double jump_strength = 1.55;
  static constexpr double air_resistance = 0.0015;
  static constexpr double wall_air_resistance = 0.1;
  static constexpr double ledge_jump_penalty = 0.75;
  static constexpr double fall_hurt_threshold = 3.0;
  static constexpr int fall_hurt_ticks = 100;
  static constexpr int dash_ticks = 24;
  static constexpr int dash_cooldown_ticks = 130;
  static constexpr double dash_vel = 1.6;
  static constexpr int dead_ticks = 300;

  AnimationStatus animation_status = AnimationStatus::Idle;
  int animation_frame = 0;
  bool facing_right;
  static constexpr size_t num_animations =
      static_cast<size_t>(AnimationStatus::last);
  std::array<Tigr*, num_animations> sprites;
  std::array<Tigr*, num_animations> sprites_flipped;
  static constexpr std::array sprite_filepaths{
      "bin/assets/Ducky/Idle.png",      "bin/assets/Ducky/Walk.png",
      "bin/assets/Ducky/Jump.png",      "bin/assets/Ducky/Air Idle.png",
      "bin/assets/Ducky/Wall Tech.png", "bin/assets/Ducky/Ledge Grab.png",
      "bin/assets/Ducky/Land.png",      "bin/assets/Ducky/Roll.png",
      "bin/assets/Ducky/Hurt.png"};
  static_assert(sprite_filepaths.size() == num_animations);
  static constexpr std::array animation_length{100, 20, 20, 20, 20,
                                               20,  20, 6,  50};
  static_assert(animation_length.size() == num_animations);
  static constexpr int sprite_size = 64;
  static constexpr Coords draw_offset = {-26, -28};

  Tigr* death_overlay;
};

#endif  // PLAYER_H