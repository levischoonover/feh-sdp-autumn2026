#ifndef GAME_H
#define GAME_H

#include "tigr.h"

struct Statistics
{
    int coins;
    int jumps;
    int blocks_walked;
};

class Level;

class Game
{
    public:
        Game();
        void draw(const Level& level) const;
        void save() const;
        int coins;
        Statistics stats;
    private:
        Tigr* hud_tigr;

};


#endif