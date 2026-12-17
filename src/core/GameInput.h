#pragma once

enum class GameButton
{
    Left,
    Right,
    OK
};

class GameInput
{
public:
    void Press(GameButton button)
    {
        switch (button)
        {
        case GameButton::Left:
            left_ = true;
            break;
        case GameButton::Right:
            right_ = true;
            break;
        case GameButton::OK:
            ok_ = true;
            break;
        }
    }

    bool Consume(GameButton button)
    {
        bool *pressed = nullptr;

        switch (button)
        {
        case GameButton::Left:
            pressed = &left_;
            break;
        case GameButton::Right:
            pressed = &right_;
            break;
        case GameButton::OK:
            pressed = &ok_;
            break;
        }

        if (!pressed || !*pressed)
        {
            return false;
        }

        *pressed = false;
        return true;
    }

private:
    bool left_ = false;
    bool right_ = false;
    bool ok_ = false;
};