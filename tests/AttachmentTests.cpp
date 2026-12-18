#include "HomeView.h"
#include "DesktopCanvas.h"
#include <png.h>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#define CHECK(expr) do { if (!(expr)) { std::fprintf(stderr,"%d: %s %s\n",__LINE__,#expr,SDL_GetError()); std::exit(1); } } while(false)

static void checkRig(const food::Pose& pose)
{
    const auto rig=food::rigFor(pose);
    using pup::Accessory;
    const auto neck=rig.anchor(Accessory::Bandana);
    CHECK(neck.x==rig.anchor(Accessory::Collar).x);
    CHECK(std::abs(neck.x-rig.body.x)<2);
    CHECK(std::abs(neck.angle)<=std::abs(pose.tilt)*0.5f);
    if (std::abs(pose.x)>=6)
    {
        CHECK((neck.x-63)*pose.x>15);
        CHECK(std::abs(neck.x-63)<std::abs(pose.x));
    }
    const auto cap=rig.anchor(Accessory::Cap), bow=rig.anchor(Accessory::Bow);
    CHECK(cap.angle==pose.tilt && bow.angle==pose.tilt);
    CHECK(std::abs(std::hypot(cap.x-bow.x,cap.y-bow.y)-42)<0.001f);
    const auto scaled=pup::Rig::seated({100,200,90,2},pose.x,pose.down,pose.tilt);
    for (int i=0;i<4;++i)
    {
        auto a=rig.anchor(Accessory(i)), b=scaled.anchor(Accessory(i));
        CHECK(b.scale==2 && std::abs(b.angle-a.angle-90)<0.001f);
        CHECK(std::abs(b.x-100+2*(a.y-rig.root.y))<0.001f);
        CHECK(std::abs(b.y-200-2*(a.x-rig.root.x))<0.001f);
    }
}

// Inspect the actual draw commands too, so bypassing the rig fails the test.
struct CheckedCanvas : DesktopCanvas
{
    using DesktopCanvas::DesktopCanvas;
    int accessory=-1, draws=0;
    pup::Transform expected{};

    void rotated(SpriteRegion r,int x,int y,int px,int py,float angle,float scale=1)
    {
        if (accessory>=0 && r.y==0 && r.x>=90)
        {
            const auto& mount=pup::mounts[accessory];
            CHECK(r.x==mount.region.x && r.width==mount.region.width);
            CHECK(px-x==mount.pivotX && py-y==mount.pivotY);
            CHECK(px==std::lround(expected.x) && py==std::lround(expected.y));
            CHECK(angle==expected.angle && scale==expected.scale);
            ++draws;
        }
        DesktopCanvas::rotated(r,x,y,px,py,angle,scale);
    }
};

static void scene(int id, bool preview, SDL_Surface* surface, SDL_Renderer* renderer)
{
    DesktopCanvas room(renderer);
    CheckedCanvas puppy(renderer), art(renderer);
    CHECK(room.load("assets/sprites/home.png"));
    CHECK(puppy.load("assets/sprites/customize.png"));
    CHECK(art.load("assets/sprites/food.png"));
    Adoption games[4];
    for (int i=0;i<4;++i)
    {
        auto& game=games[i];
        for (int j=0;j<i;++j) game.update(0,false,true,false);
        game.update(0,false,false,true);
        game.name.type("Biscuit");
        game.apply(game.name.confirm());
        CHECK(int(game.profile.accessory)==i);
    }
    home::Menu menu;
    home::Needs stats;
    if (id==3) stats.satiety=100;
    menu.press();
    menu.release(stats);
    menu.move(id%3);
    menu.press();
    menu.release(stats);
    CHECK(menu.refused()==(id==3));
    const bool idle=id==4;
    const unsigned duration=idle ? 1800 : menu.duration();
    std::vector<unsigned char> frames;
    for (unsigned t=0;t<duration;t+=20)
    {
        if (!idle) checkRig(food::sample(menu,0));
        const auto start=frames.size();
        const bool capture=preview && t%60==0;
        if (capture) frames.resize(start+512*160*4);
        for (int i=0;i<4;++i)
        {
            auto& game=games[i];
            home::background(room);
            const auto rig=idle ? pup::Rig::seated({31,30+home::puppyOffset})
                                : food::rigFor(food::sample(menu,game.puppy.eyeFrame()));
            puppy.accessory=i;
            puppy.draws=0;
            puppy.expected=rig.anchor(pup::Accessory(i));
            if (idle) game.puppy.drawPuppy(puppy,home::puppyOffset);
            else food::action(art,puppy,game,menu);
            CHECK(puppy.draws==1);
            CHECK(SDL_RenderPresent(renderer));
            if (capture)
                for (int y=0;y<160;++y)
                    SDL_memcpy(frames.data()+start+(512*y+128*i)*4,
                               static_cast<unsigned char*>(surface->pixels)+y*surface->pitch,128*4);
            game.update(20);
        }
        menu.tick(20,stats);
    }
    if (!preview) return;
    constexpr const char* names[]={"kibble","treat","water","refusal","idle"};
    auto path=std::string("attachments-")+names[id]+".png";
    png_image image{};
    image.version=PNG_IMAGE_VERSION;
    image.width=512;
    image.height=frames.size()/(512*4);
    image.format=PNG_FORMAT_RGBA;
    CHECK(png_image_write_to_file(&image,path.c_str(),0,frames.data(),0,nullptr));
}

int main(int argc, char** argv)
{
    CHECK(SDL_Init(0));
    auto* surface=SDL_CreateSurface(128,160,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface);
    auto* renderer=SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    for (int i=0;i<5;++i)
        scene(i,argc==2 && std::string(argv[1])=="--preview",surface,renderer);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}
