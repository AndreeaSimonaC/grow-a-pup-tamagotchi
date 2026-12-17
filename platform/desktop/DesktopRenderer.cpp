#include "DesktopRenderer.h"

bool DesktopRenderer::Initialize()
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        return false;
    }

    window_ = SDL_CreateWindow(
        "Grow-A-Pup Simulator",
        WIDTH * SCALE,
        HEIGHT * SCALE,
        0);

    if (!window_)
    {
        SDL_Quit();
        return false;
    }

    renderer_ = SDL_CreateRenderer(window_, nullptr);

    if (!renderer_)
    {
        Shutdown();
        return false;
    }

    SDL_SetRenderLogicalPresentation(
        renderer_, WIDTH, HEIGHT,
        SDL_LOGICAL_PRESENTATION_INTEGER_SCALE);

    return true;
}

void DesktopRenderer::Clear()
{
    SDL_SetRenderDrawColor(renderer_, 26, 117, 107, 255);
    SDL_RenderClear(renderer_);
}

void DesktopRenderer::Present()
{
    SDL_RenderPresent(renderer_);
}

void DesktopRenderer::Shutdown()
{
    if (renderer_)
    {
        SDL_DestroyRenderer(renderer_);
        renderer_ = nullptr;
    }

    if (window_)
    {
        SDL_DestroyWindow(window_);
        window_ = nullptr;
    }

    SDL_Quit();
}