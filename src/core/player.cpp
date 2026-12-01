#include "FEHLCD.h"
#include "src/core/physics.h"

#include "src/core/player.h"

// set hitboxes here
const float playerWidth = 21.0f;
const float playerHeight = 21.0f;

Player::Player() 
{
    LCD.SetFontColor(RED);
    LCD.DrawCircle(xPosition, yPosition, 10);
    LCD.FillCircle(xPosition, yPosition, 10);
}

void Player::UpdatePlayer(float& elapsed)
{
    UpdatePosition(elapsed);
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

void Player::UpdatePosition(float& elapsed)
{
    ErasePlayer();

    xPosition += Physics::MoveHorizontal(elapsed, xPosition, playerWidth);
    yPosition += Physics::MoveVertical(elapsed, yPosition, playerWidth);

    DrawPlayer();
}

void Player::UpdateStatus()
{

}
