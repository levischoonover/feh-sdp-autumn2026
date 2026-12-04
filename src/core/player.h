#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"
#include "level.h"
#include "game.h"
#include <cstddef>
#include <array>

enum class AnimationStatus {
    Idle,
    Walk,
    Jump,
    Fall,
    last
};

class Player
{
    public:
        Player(const Level& level);
        void tick(Level& level, Game& game);
        void draw(const Coords& camera) const; // const: drawing does not modify member variables
        Coords position;
        static constexpr Coords size{12, 12};
    private:
        Coords velocity{0, 0};
        bool up_input_consumed = false;
        bool up_input_buffered = false;
        bool down_input_buffered = false;
        bool on_ground = false;
        bool double_jump = true;
        static constexpr double move_speed = 0.75;
        static constexpr double move_acceleration = 0.05;
        static constexpr double acc_mult_in_air = 0.3;
        static constexpr double acc_mult_decelerating = 2;
        static constexpr double gravity = 0.028;
        static constexpr double gravity_mult_input_held = 0.8;
        static constexpr double gravity_mult_input_released = 2;
        static constexpr double jump_strength = 1.6;
        static constexpr double air_resistance = 0.0015;

        AnimationStatus animation_status = AnimationStatus::Idle;
        int animation_frame = 0;
        bool facing_right;
        static constexpr size_t num_animations = static_cast<size_t>(AnimationStatus::last);
        std::array<Tigr*, num_animations> sprites;
        std::array<Tigr*, num_animations> sprites_flipped;
        static constexpr std::array<char*, num_animations> sprite_filepaths{
            "bin/assets/Ducky/Idle.png",
            "bin/assets/Ducky/Walk.png",
            "bin/assets/Ducky/Jump.png",
            "bin/assets/Ducky/Air Idle.png"
        };
        static constexpr std::array<int, num_animations> animation_length{
            100, // AnimationStatus::Idle
            20, // AnimationStatus::Walk
            20, // AnimationStatus::Jump
            20 // AnimationStatus::Fall
        };
        static constexpr int sprite_size = 64;
        static constexpr Coords draw_offset = { -26, -28 };
};

#endif
