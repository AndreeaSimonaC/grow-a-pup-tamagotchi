#pragma once
#include <SDL3/SDL.h>
#include "SplashScreen.h"

class DesktopCanvas
{
public:
    explicit DesktopCanvas(SDL_Renderer* renderer) : renderer_(renderer) {}
    DesktopCanvas(const DesktopCanvas&) = delete;
    DesktopCanvas& operator=(const DesktopCanvas&) = delete;
    ~DesktopCanvas() { if(atlas_) SDL_DestroyTexture(atlas_); }

    bool load(const char* path);
    void tint(int x,int y,int w,int h,unsigned rgb,int alpha)
    {
        if(!alpha) return;
        SDL_BlendMode previous;
        SDL_GetRenderDrawBlendMode(renderer_,&previous);
        SDL_SetRenderDrawBlendMode(renderer_,SDL_BLENDMODE_BLEND);
        SDL_SetRenderDrawColor(renderer_,rgb>>16,(rgb>>8)&255,rgb&255,alpha);
        SDL_FRect rect{float(x),float(y),float(w),float(h)};
        SDL_RenderFillRect(renderer_,&rect);
        SDL_SetRenderDrawBlendMode(renderer_,previous);
    }
    void clear(unsigned rgb);
    void sprite(SpriteRegion region, int x, int y, bool mirror=false);
    void fill(int x, int y, int width, int height, unsigned rgb);
    void rotated(SpriteRegion region, int x, int y, int pivotX, int pivotY, float degrees, float scale=1);
    void dot(int x, int y, unsigned rgb);

private:
    void color(unsigned rgb);
    SDL_Renderer* renderer_;
    SDL_Texture* atlas_ = nullptr;
};
