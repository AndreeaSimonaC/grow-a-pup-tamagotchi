#include "DesktopCanvas.h"
#include <png.h>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%s: %s\n", #expr, SDL_GetError()); std::exit(1); } } while (false)

static void capture(int scale, const char* path)
{
    auto* surface = SDL_CreateSurface(128*scale, 160*scale, SDL_PIXELFORMAT_RGBA32);
    CHECK(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    CHECK(SDL_SetRenderLogicalPresentation(renderer, 128, 160, SDL_LOGICAL_PRESENTATION_INTEGER_SCALE));
    {
        DesktopCanvas canvas(renderer);
        CHECK(canvas.load("assets/branding/splash.png"));
        SplashScreen splash;
        splash.draw(canvas);
        CHECK(SDL_RenderPresent(renderer));
        auto pixel = [&](int x, int y) {
            Uint8 r,g,b,a;
            CHECK(SDL_ReadSurfacePixel(surface,x*scale,y*scale,&r,&g,&b,&a));
            return (r<<16) | (g<<8) | b;
        };
        CHECK(pixel(9,26) == 0x29BDAE);
        CHECK(pixel(64,70) != 0x29BDAE);
        CHECK(pixel(56,140) == 0x1A756B);
        png_image image{};
        image.version = PNG_IMAGE_VERSION;
        image.width = surface->w;
        image.height = surface->h;
        image.format = PNG_FORMAT_RGBA;
        CHECK(png_image_write_to_file(&image, path, 0, surface->pixels, surface->pitch, nullptr));
        CHECK(!splash.update(500,false));
        splash.draw(canvas);
        CHECK(SDL_RenderPresent(renderer));
        CHECK(pixel(40,140) == 0xFFF3D9);
        CHECK(pixel(56,140) != 0x1A756B);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
}

int main()
{
    SplashScreen timer, skip;
    CHECK(!timer.update(1999,false));
    CHECK(timer.update(1,false));
    CHECK(skip.update(0,true));
    CHECK(skip.update(0,false));
    CHECK(SDL_Init(0));
    capture(1,"splash-native.png");
    capture(4,"splash-4x.png");
    SDL_Quit();
}


