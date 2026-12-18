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
        DesktopCanvas room(renderer), puppy(renderer), foodArt(renderer), bathArt(renderer), vetArt(renderer), walkArt(renderer), trainingArt(renderer), bedroom(renderer), statusArt(renderer), gamesArt(renderer);
        CHECK(gamesArt.load("assets/sprites/games.png"));
        CHECK(statusArt.load("assets/sprites/status.png"));
        CHECK(bedroom.load("assets/sprites/sleep.png"));
        CHECK(trainingArt.load("assets/sprites/training.png"));
        CHECK(walkArt.load("assets/sprites/walk.png"));
        CHECK(vetArt.load("assets/sprites/vet.png"));
        CHECK(bathArt.load("assets/sprites/bath.png"));
        CHECK(foodArt.load("assets/sprites/food.png"));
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
                home::draw(menu.inGames()?gamesArt:menu.inTraining() || menu.inSleep() || menu.inStatus()?trainingArt:room,puppy,foodArt,menu.inStatus()?statusArt:menu.inWalk() || menu.inGames()?walkArt:menu.inVet()?vetArt:bathArt,game,menu,t,&bedroom);
                CHECK(SDL_RenderPresent(renderer));
            };
            const auto accessory = pixel(64,78);
            draw({14,28});
            CHECK(pixel(64,78)==accessory);
            CHECK(pixel(10,130)==home::yellow);
            CHECK(pixel(40,130)==home::cream);
            CHECK(pixel(18,9)==0xE86332 && pixel(32,9)==home::cream);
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
                menu.release(game.profile.needs);
                CHECK(menu.inside());
                if (menu.inFood())
                {
                    CHECK(menu.foodItem()==home::FoodItem::Kibble && menu.phase()==home::FoodPhase::Menu);
                    menu.move(-1);
                    CHECK(menu.foodItem()==home::FoodItem::Water);
                    menu.move(1);
                    const char* native[]={"food-native.png","treat-native.png","water-native.png"};
                    const char* large[]={"food-4x.png","treat-4x.png","water-4x.png"};
                    for (int item=0;item<3;++item)
                    {
                        CHECK(int(menu.foodItem())==item);
                        draw({14,28});
                        for (int row=0;row<3;++row)
                            CHECK(pixel(112,53+34*row)==(item==row?home::yellow:0xFFF9E9));
                        if (!i) capture(scale==1?native[item]:large[item]);
                        using Phase = home::FoodPhase;
                        auto& stats=game.profile.needs;
                        auto tap=[&]{ menu.press(); menu.tick(70,stats); menu.release(stats); };
                        auto preview=[&](const char* stage) {
                            draw({14,28});
                            if (i==0 || (i==3 && scale==1))
                            {
                                const char* names[]={"kibble","treat","water"};
                                std::string path=std::string(names[item])+"-"+stage+
                                    (i==3?"-cap.png":scale==1?"-native.png":"-4x.png");
                                capture(path.c_str());
                            }
                        };
                        tap();
                        CHECK(menu.phase()==Phase::Animation && !menu.refused());
                        menu.move(1);
                        CHECK(int(menu.foodItem())==item);
                        unsigned frame=item==0?820:item==1?910:1060;
                        menu.tick(frame,stats);
                        preview("animation");
                        menu.tick(menu.duration()-frame-1,stats);
                        CHECK(menu.phase()==Phase::Animation && stats.satiety.get()==65 &&
                              stats.happiness.get()==85 && stats.hydration.get()==50);
                        menu.tick(1,stats);
                        CHECK(menu.phase()==Phase::Result);
                        preview("result");
                        menu.tick(5000,stats);
                        CHECK(stats.satiety.get()==(item==0?100:item==1?70:65));
                        CHECK(stats.happiness.get()==(item==0?90:item==1?100:88));
                        CHECK(stats.hydration.get()==(item==2?90:50));
                        tap();
                        CHECK(menu.phase()==Phase::Menu && int(menu.foodItem())==item);
                        if (item==1)
                        {
                            tap();
                            CHECK(!menu.refused());
                            menu.tick(menu.duration(),stats);
                            tap();
                            CHECK(stats.satiety.get()==75 && stats.happiness.get()==100);
                        }
                        auto before=stats;
                        tap();
                        CHECK(menu.phase()==Phase::Animation && menu.refused());
                        menu.tick(900,stats);
                        preview("refusal");
                        CHECK(food::sample(menu,0).x<0);
                        menu.tick(300,stats);
                        CHECK(food::sample(menu,0).x>0);
                        menu.tick(menu.duration()-1200,stats);
                        CHECK(menu.phase()==Phase::Result && menu.refused());
                        preview("refused-result");
                        CHECK(stats.satiety.get()==before.satiety.get() &&
                              stats.happiness.get()==before.happiness.get() &&
                              stats.hydration.get()==before.hydration.get());
                        CHECK(stats.hygiene.get()==90 && stats.health.get()==100);
                        CHECK(game.profile.accessory==game.puppy.selection());
                        tap();
                        CHECK(menu.phase()==Phase::Menu && int(menu.foodItem())==item);
                        stats=home::Needs{};
                        menu.move(1);
                    }
                    CHECK(menu.foodItem()==home::FoodItem::Kibble);
                    menu.move(-1);
                    CHECK(menu.selected()==home::Activity::Food);
                    CHECK(game.profile.needs.satiety.get()==65 && game.profile.needs.happiness.get()==85);
                }
                else menu.move(-1);
                draw({21,35});
                if (menu.inGames()) CHECK(menu.play().kind==games::Kind::Run);
                else if (menu.inStatus()) CHECK(menu.browser().section==journal::Section::Journal);
                else if (menu.inSleep()) CHECK(menu.sleepAction()==slumber::Action::Wake);
                else if (menu.inTraining()) CHECK(menu.lesson().trick==training::Trick::Fetch);
                else if (menu.inWalk()) CHECK(menu.outing().place==walk::Place::Forest);
                else if (menu.inVet()) CHECK(menu.vetAction()==vet::Action::Recovery);
                else if (!menu.inBath()) CHECK(pixel(0,0)==home::cream);
                else CHECK(menu.bathAction()==home::BathAction::Dry);
                CHECK(menu.inside());
                menu.press();
                menu.tick(699,game.profile.needs);
                CHECK(menu.inside());
                menu.cancelPress();
                menu.press();
                menu.tick(700,game.profile.needs);
                menu.release(game.profile.needs);
                CHECK(!menu.inside() && int(menu.selected())==j && menu.page()==j/4);
                CHECK(game.profile.name==game.name.draft && int(game.profile.accessory)==i);
                menu.move(1);
            }
            CHECK(menu.selected()==home::Activity::Food);
            game.profile.needs.satiety = -5;
            game.profile.needs.energy = 120;
            draw({0,0});
            CHECK(pixel(18,9)==home::cream && pixel(121,9)==0xF59C10);
        }
    }
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
}

static void motion()
{
    for (int item=0;item<3;++item)
    {
        home::Menu menu;
        home::Needs stats;
        menu.press();
        menu.release(stats);
        menu.move(item);
        menu.press();
        menu.release(stats);
        bool perk=false, chew=false, lick=false, emptied=false, ripples=false;
        int laps=0, lastTongue=0;
        while (menu.phase()==home::FoodPhase::Animation)
        {
            auto pose=food::sample(menu,0);
            perk |= pose.perk;
            chew |= pose.mouth==food::Mouth::Bite;
            lick |= pose.mouth==food::Mouth::Nose;
            emptied |= pose.pieces==0;
            ripples |= pose.ripple!=0;
            if (pose.tongue && !lastTongue) ++laps;
            lastTongue=pose.tongue;
            menu.tick(20,stats);
        }
        CHECK(lick && perk==(item==1) && emptied==(item==0));
        CHECK(chew==(item!=2) && ripples==(item==2));
        CHECK(laps==(item==2?6:0));
    }
}

static void thresholds()
{
    using namespace home;
    Needs needs;
    Appetite a;
    needs.satiety=Appetite::full;
    CHECK(a.refuses(FoodItem::Kibble,needs));
    needs.satiety=Appetite::full-1;
    CHECK(!a.refuses(FoodItem::Kibble,needs));
    needs.hydration=Appetite::hydrated-1;
    CHECK(!a.refuses(FoodItem::Water,needs));
    needs.hydration=Appetite::hydrated;
    CHECK(a.refuses(FoodItem::Water,needs));
    needs.satiety=Appetite::snackSatisfied;
    a.recordSnack();
    CHECK(!a.refuses(FoodItem::Treat,needs));
    a.tick(1000);
    a.recordSnack();
    CHECK(a.refuses(FoodItem::Treat,needs));
    needs.satiety=0;
    CHECK(!a.refuses(FoodItem::Treat,needs));
    needs.satiety=100;
    a.tick(Appetite::snackWindowMs-1000);
    CHECK(!a.refuses(FoodItem::Treat,needs));
}

int main()
{
    CHECK((home::Time{6,0}.daylight() && !home::Time{18,0}.daylight()));
    thresholds();
    motion();
    CHECK(SDL_Init(0));
    render(1);
    render(4);
    SDL_Quit();
}
