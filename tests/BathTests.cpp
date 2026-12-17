#include "HomeView.h"
#include "DesktopCanvas.h"
#include <png.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"%d: %s %s\n",__LINE__,#expr,SDL_GetError()); std::exit(1); } } while(false)

static void save(std::string path,const void* pixels,int width,int height)
{
    png_image image{};
    image.version=PNG_IMAGE_VERSION;
    image.width=width;
    image.height=height;
    image.format=PNG_FORMAT_RGBA;
    CHECK(png_image_write_to_file(&image,path.c_str(),0,pixels,0,nullptr));
}

static void test(SDL_Renderer* renderer,SDL_Surface* surface,int accessory,bool preview)
{
    using namespace home;
    DesktopCanvas room(renderer), puppy(renderer), faces(renderer), bathroom(renderer);
    CHECK(room.load("assets/sprites/home.png") && puppy.load("assets/sprites/customize.png"));
    CHECK(faces.load("assets/sprites/food.png") && bathroom.load("assets/sprites/bath.png"));
    Adoption game;
    for (int i=0;i<accessory;++i) game.update(0,false,true,false);
    game.update(0,false,false,true);
    game.name.type("Biscuit");
    game.apply(game.name.confirm());
    auto& needs=game.profile.needs;
    needs.hygiene=40;
    needs.happiness=60;
    Menu menu;
    auto tap=[&]{ menu.press(); menu.release(needs); };
    auto tick=[&](unsigned dt){ menu.tick(dt,needs); game.update(dt); };
    auto render=[&]{
        home::draw(room,puppy,faces,bathroom,game,menu,{12,0});
        CHECK(SDL_RenderPresent(renderer));
        CHECK(int(game.profile.accessory)==accessory && game.profile.accessory==game.puppy.selection());
    };
    auto shot=[&](std::string name){
        if (!preview) return;
        save(name+"-native.png",surface->pixels,128,160);
        auto* enlarged=SDL_ScaleSurface(surface,512,640,SDL_SCALEMODE_NEAREST);
        CHECK(enlarged);
        save(name+"-4x.png",enlarged->pixels,512,640);
        SDL_DestroySurface(enlarged);
    };
    menu.move(1);
    tap();
    CHECK(menu.inBath() && menu.bathAction()==BathAction::Wash);
    render();
    shot("bath-menu");
    menu.move(-1);
    CHECK(menu.bathAction()==BathAction::Dry);
    menu.move(1);
    CHECK(menu.bathAction()==BathAction::Wash);
    const int hygiene[]={75,85,85,85}, happiness[]={65,73,77,77};
    const int sampleMs[]={2100,1800,780,480};
    const char* names[]={"wash","brush","dry","already-dry"};
    for (int i=0;i<4;++i)
    {
        const auto choice=menu.bathAction();
        CHECK(int(choice)==std::min(i,2));
        tap();
        CHECK(menu.phase()==Phase::Animation && menu.refused()==(i==3));
        menu.move(1);
        tap();
        CHECK(menu.bathAction()==choice && menu.phase()==Phase::Animation);
        const auto before=needs;
        std::vector<unsigned char> frames;
        auto append=[&]{
            if (!preview) return;
            auto* p=static_cast<unsigned char*>(surface->pixels);
            frames.insert(frames.end(),p,p+128*160*4);
        };
        std::string base=std::string("bath-")+names[i];
        bool sawTilt=false, sawBlink=false;
        for (int t=0;menu.phase()==Phase::Animation;t+=20)
        {
            CHECK(t<6000);
            CHECK(needs.hygiene.get()==before.hygiene.get() && needs.happiness.get()==before.happiness.get());
            CHECK(needs.wet==before.wet);
            auto motion=bath::sample(menu,needs,game.puppy.eyeFrame());
            sawTilt |= std::abs(motion.pose.tilt)>5;
            sawBlink |= motion.pose.eyes==2;
            auto rig=motion.rig();
            auto anchor=rig.anchor(game.profile.accessory);
            CHECK(anchor.angle==((accessory==0 || accessory==2)?rig.neck.angle:rig.head.angle));
            render();
            if (t==sampleMs[i]) shot(base);
            if (t%60==0) append();
            tick(20);
        }
        CHECK(sawTilt && sawBlink);
        CHECK(menu.phase()==(i==3 ? Phase::Menu : Phase::Result));
        for (int n=0;n<12;++n) { render(); append(); tick(60); }
        if (preview) save(base+"-frames.png",frames.data(),128,frames.size()/512);
        CHECK(needs.hygiene.get()==hygiene[i] && needs.happiness.get()==happiness[i]);
        CHECK(needs.wet==(i<2));
        if (i==1) CHECK(needs.groomedMs>0);
        if (i!=3) { shot(base+"-result"); tap(); }
        CHECK(menu.phase()==Phase::Menu && menu.bathAction()==choice);
        if (i<2) menu.move(1);
    }
    needs.hygiene=99;
    needs.happiness=99;
    menu.move(1);
    tap();
    tick(6500);
    CHECK(needs.wet && needs.hygiene.get()==100 && needs.happiness.get()==100);
    tap();
    menu.press();
    tick(Menu::holdMs);
    menu.release(needs);
    CHECK(!menu.inside() && menu.selected()==Activity::Bath);
    tap();
    CHECK(needs.wet && menu.inBath());
}

int main(int argc,char** argv)
{
    CHECK(SDL_Init(0));
    auto* surface=SDL_CreateSurface(128,160,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface && surface->pitch==512);
    auto* renderer=SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    for (int i=0;i<4;++i) test(renderer,surface,i,i==0 && argc==2 && std::string(argv[1])=="--preview");
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}
