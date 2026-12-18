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

using namespace slumber;
using home::Phase;

struct TestClock : home::Clock
{
    Seconds now=1800000000;
    home::Time localTime() const override { return {14,30}; }
    Seconds utcSeconds() const override { return now; }
};

struct Session
{
    Adoption game;
    home::Menu menu;
    TestClock clock;
    Session()
    {
        game.page=Adoption::Page::Home;
        game.profile.name="Pip";
        game.profile.needs.history.speed=life::Speed::Real;
        game.profile.needs.advance(clock.now);
        menu.move(6);
        ok();
        CHECK(menu.inSleep());
    }
    void ok()
    {
        menu.press();
        menu.release(game.profile.needs,clock.utcSeconds());
    }
    void tick(unsigned dt)
    {
        game.update(dt);
        menu.tick(dt,game.profile.needs,clock.utcSeconds());
    }
};

static void lifecycle()
{
    Session s;
    auto& m=s.menu;
    auto& n=s.game.profile.needs;
    m.move(-1);
    CHECK(m.sleepAction()==Action::Wake);
    m.move(1);
    CHECK(m.sleepAction()==Action::Nap);
    m.move(-1);
    auto before=profile::encode(s.game.profile);
    s.ok();
    CHECK(m.refused());
    s.tick(awakeMs);
    CHECK(m.phase()==Phase::Menu && before==profile::encode(s.game.profile));
    m.move(1);
    s.ok();
    CHECK(m.resting() && n.rest.type==Action::Nap && n.energy.get()==70);
    s.tick(settleMs);
    m.back();
    m.move(-1);
    CHECK(m.settled() && m.settings() && m.sleepAction()==Action::Nap);
    m.back();
    s.clock.now+=120;
    s.tick(1);
    CHECK(n.energy.get()==80 && n.happiness.get()==86);
    auto partial=profile::encode(s.game.profile);
    s.clock.now-=60;
    s.tick(1000);
    s.clock.now+=60;
    s.tick(1000);
    CHECK(partial==profile::encode(s.game.profile));
    s.ok();
    CHECK(m.waking() && n.rest.state==State::Waking);
    s.clock.now+=5000;
    s.tick(wakeMs);
    CHECK(m.phase()==Phase::Result && n.energy.get()==78 && n.rest.state==State::Awake);
    s.ok();
    CHECK(m.phase()==Phase::Menu);
    m.press();
    s.tick(home::Menu::holdMs);
    m.release(n);
    CHECK(!m.inside() && m.selected()==home::Activity::Sleep);
    CHECK(timestamp(-1)==0 && timestamp(4102444800LL)==0);
    Session unset;
    unset.clock.now=0;
    unset.ok();
    unset.tick(120000);
    CHECK(unset.game.profile.needs.energy.get()==80);
    unset.tick(180000);
    CHECK(unset.menu.waking() && unset.game.profile.needs.energy.get()==95);

    // Losing the RTC briefly must not pay twice when it comes back.
    Session gap;
    gap.ok();
    auto initial=gap.clock.now;
    gap.clock.now=0;
    gap.tick(60000);
    gap.clock.now=initial+60;
    gap.tick(1);
    CHECK(gap.game.profile.needs.rest.credited==60);
    gap.clock.now=initial+120;
    gap.tick(1);
    CHECK(gap.game.profile.needs.rest.credited==120);

    for(int kind=0;kind<2;kind++)
    {
        Session online;
        online.menu.move(kind);
        online.ok();
        const auto plan=online.game.profile.needs.rest.plan();
        for(unsigned j=0;j<plan.seconds;j++)
        {
            online.clock.now++;
            online.tick(1000);
        }
        CHECK(online.menu.waking());
        CHECK(online.game.profile.needs.energy.get()==(kind?100:95));
        CHECK(online.game.profile.needs.health.get()==100);
    }
}

static void offline(int kind)
{
    Session s;
    auto& p=s.game.profile;
    p.accessory=pup::Accessory::Collar;
    p.needs.mastery[2]=80;
    p.needs.energy=12;
    p.needs.health=90;
    s.menu.move(kind);
    s.ok();
    auto plan=p.needs.rest.plan();
    CHECK(p.needs.rest.type==Action(kind));
    const Seconds start=s.clock.now;
    ProfileSlot slot("sleep-test.sav");
    CHECK(slot.write(p));
    ProfileSlot half(slot.path);
    CHECK(half.valid);
    Adoption resumed;
    resumed.resume(half.saved);
    home::Menu m;
    auto& n=resumed.profile.needs;
    m.resumeSleep(n,start+plan.seconds/2);
    CHECK(m.settled() && n.energy.get()==12+plan.energy/2);
    CHECK(n.rest.started==start && n.rest.last==start+plan.seconds/2);
    CHECK(resumed.puppy.selection()==p.accessory && n.mastery[2].get()==80);
    CHECK(resumed.profile.name=="Pip" && half.write(resumed.profile));
    ProfileSlot again(slot.path);
    CHECK(again.valid);
    auto& restored=again.saved.needs;
    m.resumeSleep(restored,start+plan.seconds/2);
    CHECK(restored.energy.get()==n.energy.get());
    m.resumeSleep(restored,start+plan.seconds+86400);
    CHECK(m.waking() && restored.energy.get()==std::max(18,std::min(100,12+plan.energy)-36));
    CHECK(restored.health.get()==90+plan.health && restored.happiness.get()==85+plan.happiness-12);
    auto record=profile::encode(again.saved);
    CHECK(profile::decode(record,p));
    m.resumeSleep(p.needs,start+plan.seconds+86400);
    CHECK(m.waking() && profile::encode(p)==record);
    m.tick(wakeMs,p.needs,start+2*86400);
    CHECK(m.phase()==Phase::Result && p.needs.rest.state==State::Awake);
    // Previous record layout: unchanged profile prefix and FNV checksum.
    record=profile::encode(p);
    record[3]=1;
    record[17]=100-record[17];
    profile::put(record,33,profile::checksum(record,33));
    CHECK(SDL_SaveFile(slot.path.c_str(),record.data(),profile::legacySize));
    ProfileSlot legacy(slot.path);
    p.needs.history={}; // Version one predates activity totals.
    p.needs.history.migrated=true;
    p.needs.history.speed=life::Speed::Real;
    CHECK(legacy.valid && profile::encode(legacy.saved)==profile::encode(p));
    record[4]^=1;
    CHECK(!profile::decode(record,p,profile::legacySize));
}

struct Art : DesktopCanvas
{
    using DesktopCanvas::DesktopCanvas;
    int mounts=0,item=0;
    bool dog=false,vet=false;
    void rotated(SpriteRegion r,int x,int y,int px,int py,float angle,float scale=1)
    {
        if((dog && r.y==0 && r.x>=90) || (vet && r.x%100==66))
        {
            const auto& mount=pup::mounts[item];
            CHECK(r.width==mount.region.width && r.height==mount.region.height);
            CHECK(px-x==mount.pivotX && py-y==mount.pivotY);
            CHECK(x>=0 && x+r.width<=128 && y>=0 && y+r.height<=118);
            CHECK(scale==1 && std::abs(angle)<=14);
            ++mounts;
        }
        DesktopCanvas::rotated(r,x,y,px,py,angle,scale);
    }
};

static void render(SDL_Renderer* renderer,SDL_Surface* surface,bool preview)
{
    Art room(renderer),dog(renderer),face(renderer),standing(renderer),vet(renderer),walk(renderer);
    CHECK(room.load("assets/sprites/sleep.png"));
    CHECK(dog.load("assets/sprites/customize.png"));
    CHECK(face.load("assets/sprites/food.png"));
    CHECK(standing.load("assets/sprites/training.png"));
    CHECK(vet.load("assets/sprites/vet.png"));
    CHECK(walk.load("assets/sprites/walk.png"));
    dog.dog=vet.vet=true;
    for(int a=0;a<4;a++) for(int kind=0;kind<2;kind++)
    {
        Session s;
        auto& m=s.menu;
        s.game.profile.accessory=pup::Accessory(a);
        dog.item=vet.item=a;
        m.move(kind);
        std::string base=kind?"sleep-bedtime":"sleep-nap";
        std::vector<unsigned> strip;
        int ms=0;
        auto frame=[&](std::string capture="")
        {
            dog.mounts=vet.mounts=0;
            home::draw(standing,dog,face,approaching(m)?walk:vet,s.game,m,s.clock.localTime(),&room);
            CHECK(SDL_RenderPresent(renderer));
            CHECK(dog.mounts+vet.mounts==1);
            if(preview)
            {
                auto pixels=static_cast<unsigned*>(surface->pixels);
                if(!capture.empty())
                {
                    if(a!=0) save(capture+"-item"+std::to_string(a)+".png",pixels,128,160);
                    else
                    {
                        save(capture+"-native.png",pixels,128,160);
                        std::vector<unsigned> large(512*640);
                        for(int y=0;y<640;y++) for(int x=0;x<512;x++)
                            large[y*512+x]=pixels[y/4*128+x/4];
                        save(capture+"-4x.png",large.data(),512,640);
                    }
                }
                if(a==0) strip.insert(strip.end(),pixels,pixels+128*160);
            }
            ms+=60;
            if(ms>=1000){ ms-=1000; s.clock.now++; }
            s.tick(60);
        };
        frame(kind?"":"sleep-menu");
        s.ok();
        for(int j=0;j<175;j++) frame(j==111?base:"");
        CHECK(m.settled());
        if(preview && a==0) save(base+"-frames.png",strip.data(),128,int(strip.size()/128));
        strip.clear();
        s.ok();
        CHECK(m.waking());
        for(int j=0;j<100;j++)
            frame(!kind?"":j==29?"sleep-wake":j==33?"sleep-stretch":j==89?"sleep-result":"");
        CHECK(m.phase()==Phase::Result);
        if(preview && !a && kind) save("sleep-wake-frames.png",strip.data(),128,int(strip.size()/128));
        s.ok();
        CHECK(m.phase()==Phase::Menu && int(m.sleepAction())==kind);
        CHECK(s.game.profile.accessory==pup::Accessory(a));
    }
}

int main(int argc,char**)
{
    CHECK(SDL_Init(0));
    lifecycle();
    offline(0);
    offline(1);
    auto* surface=SDL_CreateSurface(128,160,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface && surface->pitch==512);
    auto* renderer=SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    render(renderer,surface,argc>1);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}

