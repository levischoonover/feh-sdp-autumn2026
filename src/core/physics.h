#ifndef PHYSICS_H
#define PHYSICS_H

namespace Physics
{
    float MoveHorizontal(float& elapsed, float currentX, float playerWidth);
    float MoveVertical(float& elapsed, float currentY, float playerHeight);
};

#endif
