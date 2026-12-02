#ifndef PLAYER_H
#define PLAYER_H

#include "types.h"
#include "level.h"

class Player 
{
    public:
        Player(const Level& level);
        void tick(const Level& level);
        void draw(const Coords& camera) const; // const: drawing does not modify member variables
        Coords position;
    private:
        Coords velocity{0, 0};
        bool up_input_consumed = false;
        bool on_ground = false;
        static constexpr Coords size{16, 16};
        static constexpr double move_speed = 1.1;
        static constexpr double move_acceleration = 0.05;
        static constexpr double acc_mult_in_air = 0.3;
        static constexpr double acc_mult_decelerating = 2;
        static constexpr double gravity = 0.05;
        static constexpr double gravity_mult_input_held = 0.8;
        static constexpr double gravity_mult_input_released = 2;
        static constexpr double jump_strength = 2.1;
};

#endif
