#include "NameView.h"
#include "StartScreen.h"
#include "DesktopCanvas.h"
#include <png.h>
#include <cstdio>
#include <cstdlib>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr, "%s: %s\n", #expr, SDL_GetError()); std::exit(1); } } while (false)

static void input()
{
    using Page = Adoption::Page;
    using Result = NameScreen::Result;
    SplashScreen splash;
    StartScreen start;
    CHECK(splash.update(2000,false));
    CHECK(start.update(0,false,false,true,false)==StartScreen::Action::NewGame);
    Adoption g;
    g.update(0,false,true,true);
    CHECK(g.page==Page::Name);
    auto& n = g.name;
    CHECK(n.confirm()==Result::Editing && n.invalid);
    n.type("   ");
    CHECK(n.confirm()==Result::Editing && n.draft.empty());
    n.type("Abcdefghijklmn");
    CHECK(n.draft=="Abcdefghijkl");
    for (int i=0;i<14;++i) n.backspace();
    n.type("  A1d!a-B e  ");
    CHECK(n.draft=="  Ada-B e  ");
    g.apply(Result::Back);
    CHECK(g.page==Page::Customize && g.puppy.selection()==CustomizeScreen::Accessory::Bow);
    g.update(1,false,false,true);
    CHECK(n.draft=="  Ada-B e  " && g.profile.name.empty());
    g.apply(n.confirm());
    CHECK(g.page==Page::Home && g.profile.name=="Ada-B e");
    CHECK(g.profile.accessory==CustomizeScreen::Accessory::Bow);

    Adoption picker;
    picker.update(0,true,false,true);
    auto& p = picker.name;
    p.selector = true;
    auto tap = [&]{ p.press(); picker.update(100); picker.apply(p.release()); };
    tap();
    p.move(-1);
    CHECK(p.index==NameScreen::done);
    p.move(-1);
    tap();
    CHECK(p.draft.empty());
    p.move(-1);
    p.move(-1);
    tap();
    CHECK(p.draft=="-");
    p.move(1);
    tap();
    CHECK(p.draft=="- ");
    p.move(1);
    p.press();
    picker.update(699);
    CHECK(picker.page==Page::Name);
    picker.update(1);
    CHECK(picker.page==Page::Customize && p.draft=="- ");
    CHECK(p.release()==Result::Editing && p.draft=="- ");
    picker.update(0,false,false,true);
    p.move(1);
    p.move(1);
    p.move(1);
    tap();
    CHECK(p.draft=="- B");
    p.move(-1);
    p.move(-1);
    tap();
    CHECK(picker.page==Page::Home && picker.profile.name=="- B");
    CHECK(picker.profile.accessory==CustomizeScreen::Accessory::Cap);
}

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
        Adoption game;
        game.update(0,false,false,true);
        game.name.type("Biscuit");
        auto capture = [&](const char* path) {
            naming::draw(canvas,game);
            CHECK(SDL_RenderPresent(renderer));
            png_image image{};
            image.version = PNG_IMAGE_VERSION;
            image.width = surface->w;
            image.height = surface->h;
            image.format = PNG_FORMAT_RGBA;
            CHECK(png_image_write_to_file(&image,path,0,surface->pixels,surface->pitch,nullptr));
        };
        capture(scale==1?"name-native.png":"name-4x.png");
        auto cursor = [&] {
            Uint8 r,g,b,a;
            CHECK(SDL_ReadSurfacePixel(surface,88*scale,102*scale,&r,&g,&b,&a));
            return r;
        };
        CHECK(cursor()==0x1A);
        game.update(501);
        naming::draw(canvas,game);
        CHECK(SDL_RenderPresent(renderer));
        CHECK(cursor()==0xFF);
        game.name.selector=true;
        game.name.move(-1);
        game.update(500);
        capture(scale==1?"picker-native.png":"picker-4x.png");
        game.name.type("-Rose");
        CHECK(game.name.draft.size()==12);
        if (scale==1) capture("name-long.png");
        game.apply(game.name.confirm());
        if (scale==1) capture("temporary-home.png");
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
}

int main()
{
    input();
    CHECK(SDL_Init(0));
    render(1);
    render(4);
    SDL_Quit();
}
