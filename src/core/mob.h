#ifndef MOB_H
#define MOB_H

#include <vector>

#include <tigr.h>

#include "types.h"


class Level;
class Player;

enum class MobType {
    Bee,
    Boar,
    Snail,
    None
};


enum class AnimationStatusBee {
    Fly,
    Attack,
    Die,
    last
};

enum class AnimationStatusBoar {
    Walk,
    Run,
    Die,
    Idle,
    last
};

enum class AnimationStatusSnail {
    Walk,
    Hide,
    Unhide,
    Die,
    last
};

struct CoordsInt {
    int x;
    int y;
};


class Mob
{
    public:
        Mob(Coords sp, MobType mt);
        void tick(const Level& level, const Player& player);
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

#endif