#include "StartScreen.h"
#include "DesktopCanvas.h"
#include <png.h>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%s: %s\n", #expr, SDL_GetError()); std::exit(1); } } while (false)

static void render(int scale)
{
    auto* surface = SDL_CreateSurface(128*scale,160*scale,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    CHECK(SDL_SetRenderLogicalPresentation(renderer,128,160,SDL_LOGICAL_PRESENTATION_INTEGER_SCALE));
    {
        DesktopCanvas canvas(renderer);
        CHECK(canvas.load("assets/sprites/start.png"));
        StartScreen menu;
        auto capture = [&](const char* path) {
            menu.draw(canvas);
            CHECK(SDL_RenderPresent(renderer));
            png_image image{};
            image.version = PNG_IMAGE_VERSION;
            image.width = surface->w;
            image.height = surface->h;
            image.format = PNG_FORMAT_RGBA;
            CHECK(png_image_write_to_file(&image,path,0,surface->pixels,surface->pitch,nullptr));
        };
        auto pixel = [&](int x,int y) {
            Uint8 r,g,b,a;
            CHECK(SDL_ReadSurfacePixel(surface,x*scale,y*scale,&r,&g,&b,&a));
            return (r<<16)|(g<<8)|b;
        };
        capture(scale==1?"start-native.png":"start-4x.png");
        const auto yellow = pixel(20,113), cream = pixel(20,140);
        CHECK((yellow&255) < (cream&255));
        const auto eye = pixel(55,67), sky = pixel(4,17);
        menu.update(2110,false,false,false,false);
        CHECK(menu.eyes()==StartScreen::Eyes::Half);
        capture("half.png");
        CHECK(pixel(55,67)!=eye);
        CHECK(pixel(4,17)!=sky);
        menu.update(65,false,false,false,false);
        CHECK(menu.eyes()==StartScreen::Eyes::Closed);
        capture("closed.png");
        CHECK(pixel(55,67)!=eye);
        menu.update(110,false,true,false,false);
        CHECK(menu.eyes()==StartScreen::Eyes::Open);
        capture(scale==1?"continue-native.png":"continue-4x.png");
        CHECK(pixel(55,67)==eye);
        CHECK(pixel(20,113)==cream && pixel(20,140)==yellow);
        CHECK(menu.update(0,false,false,true,false)==StartScreen::Action::NoSave);
        capture("no-save.png");
        CHECK(menu.update(1199,true,false,true,false)==StartScreen::Action::None);
        CHECK(menu.update(1,false,false,true,true)==StartScreen::Action::Continue);
        CHECK(menu.update(0,true,false,true,false)==StartScreen::Action::NewGame);
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
}

int main()
{
    CHECK(SDL_Init(0));
    render(1);
    render(4);
    SDL_Quit();
}
