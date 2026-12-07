#ifndef MOB_H
#define MOB_H

#include <tigr.h>

#include <vector>

#include "types.h"

class Level;
class Player;

// The kinds of mob the level can spawn.
//
// Members:
//   Bee:  hovers toward the player when close, wanders otherwise.
//   Boar: walks the ground and charges when it spots the player.
//   Snail: crawls slowly and hides in its shell when the player is near.
//   None: sentinel value; no mob is currently of this type.
//
// Author: Levi Schoonover.
enum class MobType { Bee, Boar, Snail, None };

// The animations a bee mob can play. The last enumerator is one past
// the final animation and is used as the animation count.
//
// Members:
//   Fly:    the bee is moving.
//   Attack: the bee is hovering nearly in place.
//   Die:    the bee's death animation.
//   last:   sentinel: the number of bee animations.
//
// Author: Levi Schoonover.
enum class AnimationStatusBee { Fly, Attack, Die, last };

// The animations a boar mob can play. The last enumerator is one past
// the final animation and is used as the animation count.
//
// Members:
//   Walk: the boar is walking at its normal speed.
//   Run:  the boar is charging, e.g. after spotting the player.
//   Die:  the boar's death animation.
//   Idle: the boar is standing still.
//   last: sentinel: the number of boar animations.
//
// Author: Levi Schoonover.
enum class AnimationStatusBoar { Walk, Run, Die, Idle, last };

// The animations a snail mob can play. The last enumerator is one past
// the final animation and is used as the animation count.
//
// Members:
//   Walk:   the snail is crawling.
//   Hide:   the snail is retracted into its shell while the player has
//           just been detected.
//   Unhide: the snail is emerging from its shell once the detection
//           window has mostly run out.
//   Die:    the snail's death animation.
//   last:   sentinel: the number of snail animations.
//
// Author: Levi Schoonover.
enum class AnimationStatusSnail { Walk, Hide, Unhide, Die, last };

// A position or extent with integer coordinates; used for the sprite
// sheet frame size, where fractional pixels make no sense.
//
// Members:
//   x: the horizontal component, in pixels.
//   y: the vertical component, in pixels.
//
// Author: Levi Schoonover.
struct CoordsInt {
  int x;
  int y;
};

// One enemy mob in the level (a bee, boar, or snail): its collision box
// and position, its sprite sheets and animations, and the simple
// type-specific AI that moves it. Mobs are spawned from the map's spawn
// points and ticked and drawn by the Level.
//
// Members:
//   position:        top-left corner of the mob's collision box, in
//                    world pixels.
//   size:            width and height of the collision box, in pixels.
//   mt:              the kind of mob (bee, boar, or snail).
//   velocity:        current velocity, in pixels per tick.
//   move_speed:      target horizontal walking speed, in pixels per tick
//                    (set per mob type).
//   gravity:         constant downward acceleration, in pixels per tick
//                    squared.
//   animation_frame: ticks elapsed in the current animation; for a dead
//                    mob it counts the death animation up to dead_ticks.
//   facing_right:    true when the mob faces the right direction.
//   on_ground:       true while the mob rests on a surface.
//   dead:            true once the mob has been killed.
//   really_dead:     unused flag; no code reads or writes it.
//   jump_strength:   upward speed the mob's own jump imparts; also the
//                    knockback speed when the mob dies on a hazard
//                    (set per mob type).
//   move_acceleration: fraction of the speed difference applied per tick.
//   air_resistance:  quadratic drag coefficient applied to the vertical
//                    velocity.
//   wants_to_move_right: the AI's current horizontal direction.
//   wants_to_jump:   set when the AI wants the mob to jump (a charging
//                    boar jumps when it hits a wall).
//   player_detected_ticks: ticks remaining in the "player detected"
//                    state; the boar charges and the snail stops and
//                    hides while it is positive, and it counts down to
//                    0 when the player is not detected.
//   animation_index: index of the current animation (see the
//                    AnimationStatus enums).
//   num_animations:  number of animations for this mob type.
//   sprites:         one sprite sheet per animation, as loaded.
//   sprites_flipped: horizontally mirrored copies of each sprite sheet,
//                    precomputed for drawing in the other direction.
//   sprite_filepaths: paths of the sprite sheet PNGs, one per animation.
//   animation_length: number of ticks each sprite sheet frame is shown.
//   sprite_size:     width and height of one frame in a sprite sheet.
//   draw_offset:     pixel offset from the collision box to the sprite's
//                    top-left corner when drawing.
//   dead_ticks:      ticks the death animation plays before the mob
//                    disappears.
//
// Author: Levi Schoonover.
class Mob {
 public:
  // Constructs a mob of the given kind at the given spawn position:
  // sets the type-specific collision box (raised by its height so the
  // mob stands on the spawn point), animation list and lengths, sprite
  // sheet paths, drawing offset, and movement parameters, then loads
  // each sprite sheet and precomputes its horizontally mirrored copy.
  // A sprite file that cannot be loaded shows a fatal error and halts
  // the program.
  //
  // Args:
  //   sp: the spawn position (the mob's feet), in world pixels.
  //   mt: the kind of mob to create.
  //
  // Returns: nothing; the object is constructed.
  //
  // Author: Levi Schoonover.
  Mob(Coords sp, MobType mt);

  // Advances the mob by one tick: applies the type-specific AI (the bee
  // drifts toward the player when within range and wanders otherwise;
  // the boar charges at four times its walking speed while it has
  // detected the player; the snail stops while the player is detected),
  // moves the mob with gravity and jump-pad launches, resolves
  // collisions against blocks, one-way platforms, half-tiles (slabs),
  // and deadly tiles, turns the mob around at ledges it would walk off,
  // kills it on deadly tiles or when it leaves the map, detects the
  // player's proximity, and updates the animation state and frame
  // counter. A dead mob only plays its slowed death animation.
  //
  // Args:
  //   level:  the level whose terrain, tile size, map width, and jump
  //           pad velocity the mob interacts with.
  //   player: the player the mob's AI reacts to.
  //
  // Returns: nothing.
  //
  // Author: Levi Schoonover.
  void tick(const Level& level, const Player& player);

  // Draws the mob: blits the current frame of its current animation
  // from the sprite sheet, using the precomputed mirrored copy when the
  // mob faces right, offset from the camera by draw_offset. A mob whose
  // death animation has finished is not drawn.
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
  Coords size;

 private:
  MobType mt;

  Coords velocity{};
  double move_speed;
  static constexpr double gravity = 0.028;
  int animation_frame = 0;
  bool facing_right{};
  bool on_ground{};
  bool dead{};
  bool really_dead{};
  double jump_strength;
  static constexpr double move_acceleration = 0.05;
  static constexpr double air_resistance = 0.0015;
  bool wants_to_move_right = true;
  bool wants_to_jump{};
  long bee_patrol = 250;

  int player_detected_ticks = 0;

  size_t animation_index;
  size_t num_animations;
  std::vector<Tigr*> sprites;
  std::vector<Tigr*> sprites_flipped;
  std::vector<char*> sprite_filepaths;
  std::vector<int> animation_length;
  CoordsInt sprite_size;
  Coords draw_offset;
  int dead_ticks;
};

#endif  // MOB_H