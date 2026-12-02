#ifndef PLAYER_H
#define PLAYER_H

struct Coords
{
    double x;
    double y;
};

class Player 
{
    public:
        Player();
        void tick();
        void draw() const; // const: drawing does not modify member variables
    private:
        Coords position;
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
        static constexpr double jump_strength = 1.9;
};

#endif
