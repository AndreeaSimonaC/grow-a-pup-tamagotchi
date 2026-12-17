#include "HomeView.h"
#include "ProfileSlot.h"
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

using namespace training;

static void ok(home::Menu& m,home::Needs& n)
{
    m.press();
    m.release(n);
}

static void logic()
{
    using home::Phase;
    for(int skill:{0,5,35,50,80,98,100})
    {
        home::Menu m;
        home::Needs n;
        m.move(5);
        ok(m,n);
        CHECK(m.inTraining());
        m.move(-1);
        CHECK(m.lesson().trick==Trick::Fetch);
        m.move(1);
        for(int i=0;i<4;i++)
        {
            CHECK(int(m.lesson().trick)==i);
            n.mastery[i]=skill;
            n.happiness=99;
            n.energy=10;
            ok(m,n);
            CHECK(m.phase()==Phase::Animation && m.lesson().step==Step::Ready);
            CHECK(m.lesson().unsure==(skill==0 || skill==50));
            m.tick(5000,n);
            ok(m,n);
            if(i==2)
            {
                CHECK(m.lesson().step==Step::Hold);
                m.tick(windowStart-1,n);
                ok(m,n);
                CHECK(m.lesson().step==Step::Hold);
                m.tick(1,n);
                ok(m,n);
            }
            CHECK(m.lesson().step==Step::Perform);
            m.tick(m.duration()-1,n);
            CHECK(n.mastery[i].get()==skill);
            m.press();
            m.tick(1,n);
            m.release(n);
            CHECK(m.phase()==Phase::Result);
            m.tick(7000,n);
            CHECK(n.energy.get()==8 && n.happiness.get()==100);
            CHECK(n.mastery[i].get()==std::min(skill+5,100));
            for(int j=i+1;j<4;j++) CHECK(n.mastery[j].get()==0);
            ok(m,n);
            CHECK(m.phase()==Phase::Menu && int(m.lesson().trick)==i);
            m.move(1);
        }
        m.press();
        m.tick(700,n);
        m.release(n);
        CHECK(!m.inside() && m.selected()==home::Activity::Training);
    }
    home::Menu m;
    home::Needs n;
    m.move(5);
    ok(m,n);
    m.move(2);
    ok(m,n);
    ok(m,n);
    m.tick(windowEnd+1,n);
    CHECK(m.lesson().practice && n.mastery[2].get()==2 && n.energy.get()==70);
    ok(m,n);
    ok(m,n);
    ok(m,n);
    m.tick(windowEnd,n);
    ok(m,n);
    CHECK(m.lesson().step==Step::Perform);
    m.press();
    m.tick(home::Menu::holdMs,n);
    m.release(n);
    CHECK(m.phase()==Phase::Menu && n.mastery[2].get()==2 && n.energy.get()==70);
    ok(m,n);
    m.back();
    CHECK(m.phase()==Phase::Menu);
    n.energy=1;
    auto joyBefore=n.happiness.get();
    for(int i=0;i<4;i++)
    {
        ok(m,n);
        CHECK(m.refused());
        m.tick(m.duration(),n);
        CHECK(m.phase()==Phase::Menu && n.energy.get()==1 && n.happiness.get()==joyBefore);
        m.move(1);
    }
    for(int pause:{0,900})
    {
        auto prev=fetch(0,pause,0);
        CHECK(prev.ballY==119 && fetch(440,pause,0).ballY==31);
        for(int t=10;t<=5300+pause;t+=10)
        {
            const auto f=fetch(t,pause,0);
            CHECK(std::abs(f.ballX-prev.ballX)<=4 && std::abs(f.ballY-prev.ballY)<=4);
            CHECK(f.carrying==(t>=2140+pause && t<4550+pause));
            if(f.carrying)
                CHECK(std::abs(f.ballX-f.gait.rig().head.x)<=1);
            prev=f;
        }
        CHECK(prev.ballY==119 && prev.ballX==12);
    }
}

static void persistence()
{
    PuppyProfile p;
    p.name="Pip-Rose";
    p.accessory=pup::Accessory::Cap;
    p.needs.mastery={{0,100,24,31}};
    home::Menu m;
    m.move(5);
    ok(m,p.needs);
    ok(m,p.needs);
    ok(m,p.needs);
    m.tick(m.duration(),p.needs);
    CHECK(p.needs.mastery[0].get()==5);
    p.needs.groomedMs=89000;
    p.needs.wet=true;
    p.needs.condition=vet::Condition::Recovering;
    p.needs.energy=22;
    ProfileSlot slot("training-test.sav");
    CHECK(slot.write(p));
    ProfileSlot reload(slot.path);
    CHECK(reload.valid && profile::encode(reload.saved)==profile::encode(p));
    Adoption game;
    game.resume(reload.saved);
    CHECK(game.puppy.selection()==p.accessory && game.page==Adoption::Page::Home);
    auto damaged=profile::encode(p);
    damaged[29]^=1;
    CHECK(!profile::decode(damaged,p));
    PuppyProfile fresh;
    fresh.name="New";
    CHECK(reload.write(fresh));
    ProfileSlot reset(slot.path);
    CHECK(reset.valid && reset.saved.needs.mastery[1].get()==0);
}

struct Art : DesktopCanvas
{
    using DesktopCanvas::DesktopCanvas;
    int mounts=0,item=0;
    bool dog=false,rest=false;
    void rotated(SpriteRegion r,int x,int y,int px,int py,float angle,float scale=1)
    {
        if((dog && r.y==0 && r.x>=90) || (rest && r.x%100==66))
        {
            const auto& mount=pup::mounts[item];
            CHECK(r.width==mount.region.width && r.height==mount.region.height);
            CHECK(px-x==mount.pivotX && py-y==mount.pivotY);
            CHECK(x>=0 && x+r.width<=128 && y>=0 && y+r.height<=127);
            CHECK(scale==1 && std::abs(angle)<=14);
            ++mounts;
        }
        DesktopCanvas::rotated(r,x,y,px,py,angle,scale);
    }
};

static void render(SDL_Renderer* renderer,SDL_Surface* surface,bool preview)
{
    Art yard(renderer),dog(renderer),face(renderer),rest(renderer),run(renderer);
    CHECK(yard.load("assets/sprites/training.png"));
    CHECK(dog.load("assets/sprites/customize.png"));
    CHECK(face.load("assets/sprites/food.png"));
    CHECK(rest.load("assets/sprites/vet.png"));
    CHECK(run.load("assets/sprites/walk.png"));
    dog.dog=true;
    rest.rest=true;
    const char* labels[]={"sit","down","stay","fetch"};
    for(int a=0;a<4;a++) for(int i=0;i<4;i++)
    {
        Adoption game;
        game.profile.accessory=pup::Accessory(a);
        dog.item=rest.item=a;
        auto& n=game.profile.needs;
        home::Menu m;
        m.move(5);
        ok(m,n);
        m.move(i);
        std::string base=std::string("training-")+labels[i];
        std::vector<unsigned> strip;
        auto frame=[&](std::string capture="")
        {
            dog.mounts=rest.mounts=0;
            home::draw(yard,dog,face,i==3?run:rest,game,m,{});
            CHECK(SDL_RenderPresent(renderer));
            CHECK(dog.mounts+rest.mounts==1);
            if(preview && !capture.empty() && a!=0)
                save(capture+"-item"+std::to_string(a)+".png",surface->pixels,128,160);
            if(preview && a==0)
            {
                auto pixels=static_cast<unsigned*>(surface->pixels);
                if(!capture.empty())
                {
                    save(capture+"-native.png",pixels,128,160);
                    std::vector<unsigned> large(512*640);
                    for(int y=0;y<640;y++) for(int x=0;x<512;x++)
                        large[y*512+x]=pixels[y/4*128+x/4];
                    save(capture+"-4x.png",large.data(),512,640);
                }
                strip.insert(strip.end(),pixels,pixels+128*160);
            }
            game.update(60);
            m.tick(60,n);
        };
        frame(i==0?"training-menu":"");
        ok(m,n);
        for(int j=0;j<14;j++) frame();
        ok(m,n);
        for(int j=0;j<130 && m.phase()==home::Phase::Animation;j++)
        {
            if(i==2 && j==36) ok(m,n);
            constexpr int key[]={34,44,31,54};
            frame(j==key[i]?base:"");
        }
        CHECK(m.phase()==home::Phase::Result);
        for(int j=0;j<17;j++) frame(j==3?base+"-result":"");
        if(preview && a==0) save(base+"-frames.png",strip.data(),128,int(strip.size()/128));
    }
}

int main(int argc,char**)
{
    CHECK(SDL_Init(0));
    logic();
    persistence();
    auto* surface=SDL_CreateSurface(128,160,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface && surface->pitch==512);
    auto* renderer=SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    render(renderer,surface,argc>1);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}

