#include "src/core/read_input.h"

#include "src/core/physics.h"

// tune physics here
const float moveSpeed = 100.0f;
const float gravity = 500.0f;
const float jumpStrength = 250.0f;

// screen bounds
const float screenWidth = 320.0f;
const float screenHeight = 240.0f;

float Physics::MoveHorizontal(float& elapsed, float currentX, float playerWidth)
{
    float movement = 0.0f;
    // center is the position 
    // which needs to be considered when setting hard bounds
    float width = playerWidth / 2.0f; 
    
    if (ReadInput::LeftArrow() || ReadInput::A())
    {
        movement = -moveSpeed * elapsed;
    }
    else if (ReadInput::RightArrow() || ReadInput::D())
    {
        movement = moveSpeed * elapsed;
    }

    // left clamp
    if (currentX + movement < width)
    {
        movement = width - currentX;
    }
        
    // right clamp
    if (currentX + movement > screenWidth - width)
    {
        movement = screenWidth - width - currentX;
    }
        
    return movement;
}

float Physics::MoveVertical(float& elapsed, float currentY, float playerHeight)
{
    // persistent variables still scoped to this function
    // that way edge detection and velocity are retained
    static float verticalVelocity = 0.0f;
    static bool jumpWasDown = false;

    // center is the position 
    // which needs to be considered when setting hard bounds
    float height = playerHeight / 2.0f;
    float minY = height;
    float maxY = screenHeight - height;

    // edge detection so player needs to press again to jump
    // not relevant for the horizontal movement
    bool jumpDown = ReadInput::UpArrow() || ReadInput::W();
    bool jumpPressed = jumpDown && !jumpWasDown;
    jumpWasDown = jumpDown;

    // can only jump when touching the ground
    if (currentY >= maxY)
    {
        verticalVelocity = 0.0f;

        if (jumpPressed)
        {
            verticalVelocity = -jumpStrength;
        }
    }

    // apply gravity.
    verticalVelocity += gravity * elapsed;

    float movement = verticalVelocity * elapsed;
    float nextY = currentY + movement;

    // top clamp
    if (nextY < 0.0f)
    {
        movement = -currentY;
        verticalVelocity = 0.0f;
    }

    // bottom clamp
    else if (nextY > maxY)
    {
        movement = maxY - currentY;
        verticalVelocity = 0.0f;
    }

    return movement;
}
