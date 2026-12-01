#include <FEHKeyboard.h>

#include "read_input.h"

bool ReadKey(Key key)
{
    if (Keyboard.isPressed(key))
    {
        return true;
    }

    return false;
}

bool ReadInput::LeftArrow() 
{
    return ReadKey(KEY_LEFT);
}

bool ReadInput::RightArrow()
{
    return ReadKey(KEY_RIGHT);
}

bool ReadInput::UpArrow()
{
    return ReadKey(KEY_UP);
}

bool ReadInput::DownArrow()
{
    return ReadKey(KEY_DOWN);
}

bool ReadInput::W()
{
    return ReadKey(KEY_W);
}

bool ReadInput::A()
{
    return ReadKey(KEY_A);
}

bool ReadInput::S()
{
    return ReadKey(KEY_S);
}

bool ReadInput::D()
{
    return ReadKey(KEY_D);
}
