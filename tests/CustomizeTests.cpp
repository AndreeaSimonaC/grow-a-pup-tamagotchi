#include "CustomizeScreen.h"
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
        CHECK(canvas.load("assets/sprites/customize.png"));
        CustomizeScreen menu;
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
        using A = CustomizeScreen::Accessory;
        CHECK(menu.selection()==A::Bandana && !menu.hasConfirmation());
        capture(scale==1?"customize-native.png":"customize-4x.png");
        const int yellow = pixel(10,107);
        const int cream = pixel(40,107);
        CHECK((yellow&255) < (cream&255));
        const int scarf = pixel(61,78);
        menu.update(0,false,true,false);
        capture(scale==1?"bow-native.png":"bow.png");
        CHECK(menu.selection()==A::Bow && pixel(61,78)!=scarf);
        CHECK(pixel(10,107)==cream && pixel(40,107)==yellow);
        menu.update(0,false,true,false);
        capture(scale==1?"collar-native.png":"collar.png");
        CHECK(menu.selection()==A::Collar);
        menu.update(0,false,true,false);
        capture(scale==1?"cap-native.png":"cap.png");
        CHECK(menu.selection()==A::Cap);
        menu.update(0,false,true,false);
        CHECK(menu.selection()==A::Bandana);
        menu.update(0,true,false,false);
        CHECK(menu.update(0,false,false,true));
        CHECK(menu.hasConfirmation() && menu.confirmed()==A::Cap);
        menu.update(0,false,true,false);
        CHECK(menu.confirmed()==A::Cap);
        menu = CustomizeScreen{};
        bool seen[3][3]{};
        for (int t=0;t<2400;t+=50)
        {
            int e=menu.eyeFrame(), w=menu.tailFrame();
            CHECK(e>=0 && e<3 && w>=0 && w<3);
            if (!seen[e][w] && scale==4)
            {
                char path[40];
                std::snprintf(path,sizeof(path),"pose-%d-%d.png",e,w);
                capture(path);
            }
            seen[e][w]=true;
            menu.update(50,false,false,false);
        }
        CHECK(seen[0][0] && seen[0][1] && seen[0][2] && seen[1][1] && seen[2][2]);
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

