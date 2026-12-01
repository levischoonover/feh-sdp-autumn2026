#ifndef PLAYER_H
#define PLAYER_H

class Player 
{
    public:
        Player();
        void UpdatePlayer(float& elasped);
    private:
        float xPosition = 100;
        float yPosition = 100;
        void DrawPlayer();
        void ErasePlayer();
        void UpdatePosition(float& elasped);
        void UpdateStatus();
};

#endif
