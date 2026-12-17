#pragma once

#include <SDL3/SDL.h>

class DesktopRenderer
{
public:
    static constexpr int WIDTH = 128;
    static constexpr int HEIGHT = 160;
    static constexpr int SCALE = 4;

    bool Initialize();
    void Clear();
    void Present();
    void Shutdown();

    SDL_Window *GetWindow() const { return window_; }
    SDL_Renderer *GetRenderer() const { return renderer_; }

private:
    SDL_Window *window_ = nullptr;
    SDL_Renderer *renderer_ = nullptr;
};