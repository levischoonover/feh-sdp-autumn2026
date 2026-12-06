#ifndef MOB_H
#define MOB_H

#include <array>

#include "tigr.h"
#include "types.h"


class Level;


enum class AnimationStatusBee {
    Fly,
    Attack,
    last
};

enum class AnimationStatusBoar {
    Walk,
    Run,
    last
};

enum class AnimationStatusSnail {
    Walk,
    Hide,
    Unhide,
    last
};

struct CoordsInt {
    int x;
    int y;
};


class Mob
{
    public:
        Mob(Coords sp);
        void tick(const Level& level);
        void draw(const Coords& camera) const;
        Coords position;
        Coords size;
    private:
        Coords velocity{};
        static constexpr double move_speed = 0.72;
        static constexpr double gravity = 0.028;

        bool facing_right;

};


class Bee : public Mob
{
    public:
        Bee(Coords sp);
    private:
        AnimationStatusBee animation_status{};
        static constexpr size_t num_animations = static_cast<size_t>(AnimationStatusBee::last);
        std::array<Tigr*, num_animations> sprites;
        std::array<Tigr*, num_animations> sprites_flipped;
        static constexpr std::array sprite_filepaths{
            "bin/assets/Mob/Small Bee/Fly-Sheet.png",
            "bin/assets/Mob/Small Bee/Attack-Sheet.png"
        };
        static_assert(sprite_filepaths.size() == num_animations);
        static constexpr std::array animation_length{
            20,
            20
        };
        static_assert(animation_length.size() == num_animations);
        static constexpr CoordsInt sprite_size = { 64, 64 };
        static constexpr Coords draw_offset = { -32, -32 };

};


class Boar : public Mob
{
    public:
        Boar(Coords sp);
    private:
        AnimationStatusBoar animation_status{};
        static constexpr size_t num_animations = static_cast<size_t>(AnimationStatusBoar::last);
        std::array<Tigr*, num_animations> sprites;
        std::array<Tigr*, num_animations> sprites_flipped;
        static constexpr std::array sprite_filepaths{
            "bin/assets/Mob/Boar/Walk/Walk-Base-Sheet.png",
            "bin/assets/Mob/Boar/Run/Run-Sheet.png"
        };
        static_assert(sprite_filepaths.size() == num_animations);
        static constexpr std::array animation_length{
            20,
            20
        };
        static_assert(animation_length.size() == num_animations);
        static constexpr CoordsInt sprite_size = { 48, 32 };
        static constexpr Coords draw_offset = { -24, -16 };
};



class Snail : public Mob
{
    public:
        Snail(Coords sp);
    private:
        AnimationStatusSnail animation_status{};
        static constexpr size_t num_animations = static_cast<size_t>(AnimationStatusSnail::last);
        std::array<Tigr*, num_animations> sprites;
        std::array<Tigr*, num_animations> sprites_flipped;
        static constexpr std::array sprite_filepaths{
            "bin/assets/Mob/Snail/walk-Sheet.png",
            "bin/assets/Mob/Snail/Hide-Sheet.png",
            "bin/assets/Mob/Snail/Unhide-Sheet.png"
        };
        static_assert(sprite_filepaths.size() == num_animations);
        static constexpr std::array animation_length{
            20,
            20,
            20
        };
        static_assert(animation_length.size() == num_animations);
        static constexpr CoordsInt sprite_size = { 48, 32 };
        static constexpr Coords draw_offset = { -24, -16 };

};

#endif