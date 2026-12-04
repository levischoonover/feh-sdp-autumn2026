#ifndef GAME_H
#define GAME_H

#include "tigr.h"

class Level;

class Game
{
    public:
        struct Statistics {
            int coins = 0;
            int jumps = 0;
            int blocks_walked = 0;
            int deaths = 0;
        };
        Game();
        ~Game();
        void draw(const Level& level) const;
        void save() const;
        int coins;
        static Statistics* ReturnStats();
    private:
        Statistics stats;
        Tigr* hud_tigr;
};

#endif
