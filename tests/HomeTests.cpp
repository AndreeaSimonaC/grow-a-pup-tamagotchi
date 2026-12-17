#include "HomeView.h"
#include "DesktopCanvas.h"
#include <png.h>
#include <cstdio>
#include <cstdlib>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%s: %s\n", #expr, SDL_GetError()); std::exit(1); } } while (false)

static void render(int scale)
{
    auto* surface = SDL_CreateSurface(128*scale,160*scale,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface);
    auto* renderer = SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    CHECK(SDL_SetRenderLogicalPresentation(renderer,128,160,SDL_LOGICAL_PRESENTATION_INTEGER_SCALE));
    {
        DesktopCanvas room(renderer), puppy(renderer);
        CHECK(room.load("assets/sprites/home.png"));
        CHECK(puppy.load("assets/sprites/customize.png"));
        auto capture = [&](const char* path) {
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
        home::background(room);
        CHECK(SDL_RenderPresent(renderer));
        capture(scale==1?"room-native.png":"room-4x.png");
        std::vector<int> background;
        for (int y=0;y<160;++y)
            for (int x=0;x<128;++x) background.push_back(pixel(x,y));
        CHECK(pixel(64,106)!=pixel(64,135));
        for (int i=0;i<4;++i)
        {
            Adoption game;
            for(int j=0;j<i;++j) game.update(0,false,true,false);
            game.update(0,false,false,true);
            game.name.type(i==3 ? "Biscuit-Rose" : i==1 ? "I" : "Biscuit");
            game.apply(game.name.confirm());
            CHECK(game.page==Adoption::Page::Home);
            CHECK(int(game.profile.accessory)==i && game.profile.name==game.name.draft);
            home::scene(room,puppy,game);
            CHECK(SDL_RenderPresent(renderer));
            CHECK(pixel(64,78)!=background[78*128+64]);
            for(auto area : {home::hud,home::clockArea,home::activities})
                for(int y=area.y;y<area.y+area.height;++y)
                    for(int x=area.x;x<area.x+area.width;++x)
                        CHECK(pixel(x,y)==background[y*128+x]);
            home::Menu menu;
            auto draw = [&](home::Time t) {
                home::draw(room,puppy,game,menu,t);
                CHECK(SDL_RenderPresent(renderer));
            };
            const auto accessory = pixel(64,78);
            draw({14,28});
            CHECK(pixel(64,78)==accessory);
            CHECK(pixel(10,130)==home::yellow);
            CHECK(pixel(40,130)==home::cream);
            CHECK(pixel(18,9)==0xE86332 && pixel(25,9)==home::cream);
            CHECK(pixel(60,9)==0xED476B && pixel(102,9)==0xF59C10);
            CHECK(pixel(110,27)==home::ink);
            for (int x=0;x<128;++x)
                CHECK(pixel(x,2)==background[2*128+x]);
            for (int y=21;y<37;++y)
                for (int x=84;x<126;++x)
                    if (x<99 || x>121 || y<25 || y>31)
                        CHECK(pixel(x,y)==background[y*128+x]);
            if (i==0) capture(scale==1?"home-native.png":"home-4x.png");
            if (i==3 && scale==1) capture("home-long.png");
            menu.move(-1);
            CHECK(menu.selected()==home::Activity::Status);
            menu.move(1);
            for (int j=0;j<8;++j)
            {
                CHECK(int(menu.selected())==j && menu.page()==j/4);
                draw({21,35});
                CHECK(pixel(10+30*(j%4),130)==home::yellow);
                CHECK(pixel(91,24)==background[24*128+91]);
                CHECK(pixel(60+8*menu.page(),156)==home::ink);
                CHECK(pixel(68-8*menu.page(),156)!=home::ink);
                // The strip between the paws and activity row stays unobstructed.
                for (int y=110; y<home::activities.y; ++y)
                    for (int x=0; x<128; ++x)
                        CHECK(pixel(x,y)==background[y*128+x]);
                if (i==0 && j==4) capture(scale==1?"page2-native.png":"page2-4x.png");
                menu.press();
                menu.release();
                CHECK(menu.inside());
                menu.move(-1);
                draw({21,35});
                CHECK(pixel(0,0)==home::cream);
                if (i==0 && j==0) capture(scale==1?"entry-native.png":"entry-4x.png");
                menu.press();
                menu.tick(699);
                CHECK(menu.inside());
                menu.release();
                menu.press();
                menu.tick(700);
                menu.release();
                CHECK(!menu.inside() && int(menu.selected())==j && menu.page()==j/4);
                CHECK(game.profile.name==game.name.draft && int(game.profile.accessory)==i);
                menu.move(1);
            }
            CHECK(menu.selected()==home::Activity::Food);
            game.profile.needs.hunger = -5;
            game.profile.needs.energy = 120;
            draw({0,0});
            CHECK(pixel(18,9)==home::cream && pixel(121,9)==0xF59C10);
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
}

int main()
{
    CHECK((home::Time{6,0}.daylight() && !home::Time{18,0}.daylight()));
    CHECK(SDL_Init(0));
    render(1);
    render(4);
    SDL_Quit();
}
