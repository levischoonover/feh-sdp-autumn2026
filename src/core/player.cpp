#include "FEHLCD.h"

#include "src/core/physics.h"
#include "src/core/player.h"

Player::Player() 
{
    LCD.SetFontColor(RED);
    LCD.DrawCircle(xPosition, yPosition, 10);
    LCD.FillCircle(xPosition, yPosition, 10);
}

void Player::UpdatePlayer(float elasped)
{
    UpdatePosition(elasped);
}

void Player::DrawPlayer()
{
    LCD.SetFontColor(RED);
    LCD.DrawCircle(xPosition, yPosition, 10);
    LCD.FillCircle(xPosition, yPosition, 10);
}

void Player::ErasePlayer()
{
    LCD.SetFontColor(BLACK);
    LCD.FillCircle(xPosition, yPosition, 10);
    LCD.FillCircle(xPosition, yPosition, 10);
}

void Player::UpdatePosition(float elasped)
{
    ErasePlayer();

    xPosition += Physics::MoveHorizontal(elasped);

    DrawPlayer();
}

void Player::UpdateStatus()
{

}
