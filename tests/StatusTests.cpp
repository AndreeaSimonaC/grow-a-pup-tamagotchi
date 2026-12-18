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

using namespace home;
using journal::Event;
constexpr slumber::Seconds epoch=1800000000;
struct Session
{
    PuppyProfile p;
    Menu menu;
    Needs& n=p.needs;
    void ok() { menu.press(); menu.release(n,epoch); }
    void visit(Activity a,int index=0)
    {
        menu=Menu{};
        menu.move(int(a));
        ok();
        menu.move(index);
        CHECK(menu.inside() && menu.selected()==a);
    }
    void finish(Event event)
    {
        auto expected=n.history.totals;
        menu.tick(menu.duration()-1,n,epoch);
        CHECK(expected==n.history.totals);
        menu.tick(1,n,epoch);
        CHECK(menu.phase()==Phase::Result);
        ++expected[int(event)];
        CHECK(expected==n.history.totals);
        menu.tick(10000,n,epoch);
        ok();
        CHECK(menu.phase()==Phase::Menu && expected==n.history.totals);
    }
    void back()
    {
        menu.press();
        menu.tick(Menu::holdMs,n);
        menu.release(n);
    }
};

static PuppyProfile completeActivities()
{
    Session s;
    s.p.name="Maple";
    // Start the preview puppy with room for each reward.
    s.n.satiety=20;
    s.n.happiness=17;
    s.n.health=84;
    s.n.hygiene=41;
    s.n.hydration=37;
    s.n.history.speed=life::Speed::Real;
    s.n.advance(epoch-9*journal::day);
    s.n.history.last=epoch;
    s.n.history.age=9*journal::day;
    s.p.accessory=pup::Accessory::Bandana;
    for(int i=0;i<3;i++)
    {
        s.visit(Activity::Food,i);
        s.ok();
        s.finish(Event(i));
    }
    s.visit(Activity::Bath);
    s.ok();
    s.finish(Event::Bath);
    s.visit(Activity::Walk);
    s.ok();
    s.finish(Event::Walk);
    s.visit(Activity::Vet);
    s.ok();
    s.finish(Event::Checkup);
    for(int i=0;i<4;i++)
    {
        s.visit(Activity::Training,i);
        for(int j=0;j<4-i;j++)
        {
            s.ok();
            s.ok();
            if(i==2){ s.menu.tick(training::windowStart,s.n); s.ok(); }
            s.finish(Event::Training);
        }
        CHECK(s.n.mastery[i].get()==(4-i)*5);
    }
    for(int i=0;i<2;i++)
    {
        s.visit(Activity::Sleep,i);
        s.ok();
        s.menu.resumeSleep(s.n,s.n.history.last+s.n.rest.plan().seconds);
        CHECK(s.menu.waking());
        s.finish(i?Event::Bedtime:Event::Nap);
    }
    for(int i=0;i<int(Event::Count);i++)
        CHECK(s.n.history.totals[i]==(i==int(Event::Training)?10:1));
    return s.p;
}

static void rejected()
{
    Session s;
    s.n.satiety=100;
    s.n.hydration=100;
    for(int i:{0,2})
    {
        s.visit(Activity::Food,i);
        s.ok();
        CHECK(s.menu.refused());
        s.menu.tick(s.menu.duration(),s.n);
    }
    s.visit(Activity::Food,1);
    for(int i=0;i<2;i++){ s.ok(); s.finish(Event::Treat); }
    s.ok();
    CHECK(s.menu.refused());
    s.menu.tick(s.menu.duration(),s.n);
    CHECK(s.n.history.totals[int(Event::Treat)]==2);
    s.visit(Activity::Training);
    s.ok();
    s.ok();
    s.back();
    s.visit(Activity::Training,2);
    s.ok();
    s.ok();
    s.menu.tick(training::windowEnd+1,s.n);
    CHECK(s.menu.lesson().practice);
    s.visit(Activity::Sleep);
    s.ok();
    s.menu.tick(slumber::settleMs,s.n,epoch+30);
    s.ok();
    s.menu.tick(slumber::wakeMs,s.n);
    for(auto a:{Activity::Walk,Activity::Training,Activity::Bath,Activity::Vet,Activity::Sleep})
    {
        s.n.energy=1;
        s.visit(a,a==Activity::Vet?1:a==Activity::Bath || a==Activity::Sleep?2:0);
        s.ok();
        CHECK(s.menu.refused());
        s.menu.tick(s.menu.duration(),s.n);
    }
    for(int i=0;i<int(Event::Count);i++) CHECK(s.n.history.totals[i]==(i==1?2:0));
}

static void persistence(PuppyProfile p)
{
    using namespace journal;
    auto& h=p.needs.history;
    CHECK(h.stage()=="Puppy" && h.days()==9);
    const auto birth=h.since;
    p.needs.advance(birth+youngDays*day);
    CHECK(h.stage()=="Young Dog");
    p.needs.advance(birth+adultDays*day);
    p.needs.advance(epoch);
    p.needs.advance(0);
    CHECK(h.stage()=="Adult" && h.days()==adultDays);
    p.needs.rest.start(slumber::Action::Bedtime,birth+adultDays*day);
    p.needs.advance(birth+adultDays*day+3600);
    ProfileSlot slot("status-test.sav");
    CHECK(slot.write(p));
    ProfileSlot reload(slot.path);
    CHECK(reload.valid && profile::encode(reload.saved)==profile::encode(p));
    reload.saved.needs.advance(birth+(adultDays+8)*day);
    CHECK(reload.saved.needs.history.days()==adultDays+8);
    for(int version:{1,2})
    {
        auto b=profile::encode(p);
        int size=version==1?profile::legacySize:profile::sleepSize;
        b[3]=version;
        b[17]=100-b[17];
        profile::put(b,size-4,profile::checksum(b,size-4));
        CHECK(SDL_SaveFile(slot.path.c_str(),b.data(),size));
        ProfileSlot migrated(slot.path);
        CHECK(migrated.valid);
        auto expected=p;
        expected.needs.history={};
        expected.needs.history.migrated=true;
        expected.needs.history.speed=life::Speed::Real;
        expected.needs.appetite={};
        if(version==2) expected.needs.history.since=expected.needs.history.last=expected.needs.rest.last;
        if(version==1) expected.needs.rest={};
        CHECK(profile::encode(migrated.saved)==profile::encode(expected));
        migrated.saved.needs.advance(epoch);
        CHECK(migrated.saved.needs.history.days()==0);
        b[4]^=1;
        CHECK(!profile::decode(b,expected,size));
    }
    h.totals[0]=UINT32_MAX;
    h.record(Event::Meal);
    CHECK(h.totals[0]==UINT32_MAX);
}
static void render(SDL_Renderer* renderer,SDL_Surface* surface,const PuppyProfile& p,bool preview)
{
    DesktopCanvas art(renderer),dog(renderer),trainingArt(renderer),unused(renderer);
    CHECK(art.load("assets/sprites/status.png"));
    CHECK(dog.load("assets/sprites/customize.png"));
    CHECK(trainingArt.load("assets/sprites/training.png"));
    Session s;
    s.p=p;
    s.visit(Activity::Status);
    auto& m=s.menu;
    auto pixel=[&](int x,int y){
        Uint8 r,g,b,a;
        CHECK(SDL_ReadSurfacePixel(surface,x,y,&r,&g,&b,&a));
        return unsigned((r<<16)|(g<<8)|b);
    };
    auto draw=[&](std::string name){
        Adoption game;
        game.resume(s.p);
        home::draw(trainingArt,dog,unused,art,game,m,{});
        CHECK(SDL_RenderPresent(renderer));
        if(!preview || name.empty()) return;
        auto pixels=static_cast<unsigned*>(surface->pixels);
        auto base="status-"+name;
        save(base+"-native.png",pixels,128,160);
        std::vector<unsigned> large(512*640);
        for(int y=0;y<640;y++) for(int x=0;x<512;x++)
            large[y*512+x]=pixels[y/4*128+x/4];
        save(base+"-4x.png",large.data(),512,640);
    };
    m.move(-1);
    CHECK(m.browser().section==journal::Section::Journal);
    m.move(1);
    draw("menu");
    CHECK(pixel(20,46)==journal::honey && pixel(20,76)==0xFFF0CC);
    for(int i=0;i<4;i++)
    {
        auto before=profile::encode(s.p);
        s.ok();
        CHECK(m.phase()==Phase::Reading && int(m.browser().section)==i);
        if(i==0)
        {
            draw("needs");
            int values[]={s.n.satiety.get(),s.n.happiness.get(),s.n.energy.get(),
                          s.n.hygiene.get(),s.n.health.get(),s.n.hydration.get()};
            for(int j=0;j<6;j++)
            {
                int filled=0;
                for(int x=36;x<117;x++) filled+=pixel(x,45+18*j)!=0xEFDFC7;
                CHECK(filled==(values[j]*81+50)/100);
            }
            s.n.energy=0;
            CHECK(journal::mood(s.n)=="Ready for a nap");
            draw("");
            CHECK(pixel(36,81)==0xEFDFC7);
            s.p=p;
        }
        else if(i==1)
        {
            for(int item=0;item<4;item++)
            {
                s.p.accessory=pup::Accessory(item);
                draw(item?"profile-"+std::to_string(item):"profile");
            }
            s.p=p;
        }
        else if(i==2)
        {
            draw("tricks");
            for(int j=0;j<4;j++)
            {
                int filled=0;
                for(int x=44;x<117;x++) filled+=pixel(x,53+j*29)!=0xEFDFC7;
                CHECK(filled==(s.n.mastery[j].get()*73+50)/100);
            }
        }
        else
        {
            m.move(-1);
            CHECK(m.browser().page==journal::pages-1);
            m.move(1);
            for(int j=0;j<journal::pages;j++)
            {
                CHECK(m.browser().page==j);
                draw("journal-"+std::to_string(j+1));
                m.move(1);
            }
            CHECK(m.browser().page==0);
            s.n.history.totals[0]=UINT32_MAX;
            draw("");
            s.p=p;
        }
        s.back();
        CHECK(m.phase()==Phase::Menu && m.inStatus() && int(m.browser().section)==i);
        CHECK(profile::encode(s.p)==before);
        m.move(1);
    }
    s.back();
    CHECK(!m.inside() && m.selected()==Activity::Status);
}

int main(int argc,char**)
{
    CHECK(SDL_Init(0));
    const auto p=completeActivities();
    rejected();
    persistence(p);
    auto* surface=SDL_CreateSurface(128,160,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface && surface->pitch==512);
    auto* renderer=SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    render(renderer,surface,p,argc>1);
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}

