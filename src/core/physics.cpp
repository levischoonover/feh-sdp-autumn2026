#include "src/core/read_input.h"

#include "src/core/physics.h"

namespace Physics
{
    // currently is just linaer movement, should be changed to some sort of
    // curve in the future
    float MoveHorizontal(float elasped)
    {
        if (ReadInput::LeftArrow() || ReadInput::A())
        {
            return -100.0 * elasped;
        }
        else if (ReadInput::RightArrow() || ReadInput::D())
        {
            return 100.0 * elasped;
        }

        return 0.0;
    }

    float MoveVertical(float elasped)
    {
        // this is a headache idk how to make gravity you got this <3
    }
};
