#include <FEHKeyboard.h>

#include "read_input.h"

namespace ReadInput
{
    bool ReadKey(Key key)
    {
        if (Keyboard.isPressed(key))
        {
            return true;
        }

        return false;
    }

    bool LeftArrow() 
    {
        return ReadKey(KEY_LEFT);
    }

    bool RightArrow()
    {
        return ReadKey(KEY_RIGHT);
    }

    bool UpArrow()
    {
        return ReadKey(KEY_UP);
    }

    bool DownArrow()
    {
        return ReadKey(KEY_RIGHT);
    }

    bool W()
    {
        return ReadKey(KEY_W);
    }

    bool A()
    {
        return ReadKey(KEY_A);
    }

    bool S()
    {
        return ReadKey(KEY_S);
    }

    bool D()
    {
        return ReadKey(KEY_D);
    }
};
