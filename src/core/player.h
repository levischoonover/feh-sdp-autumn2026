#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"
#include "level.h"
#include "game.h"
#include <cstddef>
#include <array>

#include <tigr.h>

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

class Player
{
    public:
        Player(const Level& level, const Game& game);
        void tick(Level& level, Game& game);
        void draw(const Coords& camera) const; // const: drawing does not modify member variables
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
        bool on_ledge{}; // Only valid if on_wall=true
        bool on_right_wall{}; // Only valid if on_wall=true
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
        static constexpr int dash_ticks = 48;
        static constexpr int dash_cooldown_ticks = 130;
        static constexpr double dash_vel = 1.6;
        static constexpr int dead_ticks = 300;

        AnimationStatus animation_status = AnimationStatus::Idle;
        int animation_frame = 0;
        bool facing_right;
        static constexpr size_t num_animations = static_cast<size_t>(AnimationStatus::last);
        std::array<Tigr*, num_animations> sprites;
        std::array<Tigr*, num_animations> sprites_flipped;
        static constexpr std::array sprite_filepaths{
            "bin/assets/Ducky/Idle.png",
            "bin/assets/Ducky/Walk.png",
            "bin/assets/Ducky/Jump.png",
            "bin/assets/Ducky/Air Idle.png",
            "bin/assets/Ducky/Wall Tech.png",
            "bin/assets/Ducky/Ledge Grab.png",
            "bin/assets/Ducky/Land.png",
            "bin/assets/Ducky/Roll.png",
            "bin/assets/Ducky/Hurt.png"
        };
        static_assert(sprite_filepaths.size() == num_animations);
        static constexpr std::array animation_length{
            100, // AnimationStatus::Idle
            20, // AnimationStatus::Walk
            20, // AnimationStatus::Jump
            20, // AnimationStatus::Fall
            20, // AnimationStatus::Wall
            20, // AnimationStatus::Ledge
            20, // AnimationStatus::Land
            6, // AnimationStatus::Dash
            50 // AnimationStatus::Dead
        };
        static_assert(animation_length.size() == num_animations);
        static constexpr int sprite_size = 64;
        static constexpr Coords draw_offset = { -26, -28 };

        Tigr* death_overlay;
};

#endif
