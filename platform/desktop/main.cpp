#include <SDL3/SDL.h>

#include "DesktopRenderer.h"
#include "GameInput.h"

int main()
{
    DesktopRenderer renderer;
    GameInput input;

    if (!renderer.Initialize())
    {
        return 1;
    }

    bool running = true;
    SDL_Event event;

    while (running)
    {
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                running = false;
            }

            if (event.type == SDL_EVENT_KEY_DOWN && !event.key.repeat)
            {
                switch (event.key.key)
                {
                case SDLK_A:
                case SDLK_LEFT:
                    input.Press(GameButton::Left);
                    break;

                case SDLK_D:
                case SDLK_RIGHT:
                    input.Press(GameButton::Right);
                    break;

                case SDLK_RETURN:
                case SDLK_SPACE:
                    input.Press(GameButton::OK);
                    break;

                case SDLK_ESCAPE:
                    running = false;
                    break;

                default:
                    break;
                }
            }
        }

        if (input.Consume(GameButton::Left))
        {
            SDL_SetWindowTitle(renderer.GetWindow(), "Grow-A-Pup - LEFT");
        }

        if (input.Consume(GameButton::Right))
        {
            SDL_SetWindowTitle(renderer.GetWindow(), "Grow-A-Pup - RIGHT");
        }

        if (input.Consume(GameButton::OK))
        {
            SDL_SetWindowTitle(renderer.GetWindow(), "Grow-A-Pup - OK");
        }

        renderer.Clear();
        renderer.Present();
        SDL_Delay(16);
    }

    renderer.Shutdown();
    return 0;
}