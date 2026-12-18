#include "DesktopSession.h"
#include <cstdio>
#include <cstdlib>
#include <vector>

#define CHECK(x) do {if(!(x)){std::fprintf(stderr,"%d %s %s\n",__LINE__,#x,SDL_GetError());std::exit(1);}}while(false)
constexpr unsigned epoch=1800000000;
using namespace home;

static void simulation()
{
    using namespace life;
    for(unsigned hour=0;hour<24;hour++)
        CHECK(period(hour)==(hour<6?Period::Night:hour<12?Period::Morning:
              hour<18?Period::Day:hour<22?Period::Evening:Period::Night));
    for(int mode=0;mode<3;mode++)
    {
        PuppyProfile pet;
        pet.name="Bean";
        auto& n=pet.needs;
        auto& h=n.history;
        h.speed=Speed(mode);
        h.initialize(21600,epoch);
        n.advance(epoch);
        auto online=pet;
        unsigned length=day/factors[mode];
        for(unsigned t=1;t<=length;t++) online.needs.advance(epoch+t);
        n.advance(epoch+length);
        CHECK(h.days()==1 && h.time()==21600);
        CHECK(n.satiety.get()==40 && n.hydration.get()==20 && n.hygiene.get()==75);
        CHECK(n.happiness.get()==73 && n.energy.get()==34 && n.health.get()==100);
        n.advance(epoch);
        n.advance(0);
        n.advance(epoch+length);
        CHECK(profile::encode(pet)==profile::encode(online));
        Menu m;
        m.move(3);
        auto ok=[&]{m.press();m.release(n,epoch+length);};
        ok(); ok();
        CHECK(m.refused() && m.thirsty());
        m.tick(m.duration(),n,epoch+length);
        CHECK(n.history.totals[int(journal::Event::Walk)]==0);
        n.hydration=90;
        m.move(1); ok();
        m.tick(m.duration(),n,epoch+length);
        m.tick(5000,n,epoch+length);
        CHECK(h.destinations[1]==1 && h.totals[int(journal::Event::Walk)]==1);
        for(unsigned season=1;season<=4;season++)
        {
            n.advance(epoch+season*seasonDays*length);
            CHECK(h.season()==Season(season%4));
            CHECK(h.stage()==(season<3?"Young Dog":"Adult"));
            PuppyProfile restored;
            CHECK(profile::decode(profile::encode(pet),restored));
            CHECK(restored.needs.history.days()==season*seasonDays);
            CHECK(restored.needs.history.destinations==h.destinations);
        }
        n.advance(epoch+900000000);
        CHECK(n.satiety.get()==food.floor && n.energy.get()==stamina.floor);
        CHECK(n.hydration.get()==water.floor && n.happiness.get()==joy.floor);
        CHECK(n.hygiene.get()==cleanliness.floor && n.health.get()==100);
    }
    PuppyProfile p;
    p.name="Milo";
    p.needs.advance(epoch);
    p.needs.satiety=89;
    p.needs.history.last+=3*day;
    auto b=profile::encode(p);
    b[3]=4; b[17]=11;
    profile::put(b,124,profile::checksum(b,124));
    CHECK(profile::decode(b,p,128));
    CHECK(p.needs.history.days()==3 && p.needs.satiety.get()==89 && p.needs.history.speed==Speed::Real);
    CHECK(!profile::decode(b,p,126));
    b[48]^=1;
    CHECK(!profile::decode(b,p,128));

    // Mid-nap speed change, cancellation, and repeated resume at the same time.
    p.needs={};
    auto& n=p.needs;
    Menu menu;
    menu.move(int(Activity::Sleep));
    auto ok=[&](unsigned t){menu.press(); menu.release(n,epoch+t);};
    ok(0); ok(0);
    menu.tick(6000,n,epoch+6);
    CHECK(n.rest.credited==36 && menu.settled());
    menu.move(1); menu.move(1); menu.back();
    CHECK(n.history.speed==Speed::Cozy && !menu.settings());
    menu.move(1); menu.move(1); ok(6);
    CHECK(n.history.age==36 && n.history.speed==Speed::Fast);
    n.advance(epoch+16);
    CHECK(n.rest.credited==276);
    PuppyProfile restored;
    CHECK(profile::decode(profile::encode(p),restored));
    Menu returning;
    auto& r=restored.needs;
    returning.resumeSleep(r,epoch+17);
    returning.resumeSleep(r,epoch+17);
    CHECK(r.energy.get()==95 && returning.waking());
    returning.tick(slumber::wakeMs,r,epoch+17);
    returning.tick(slumber::wakeMs,r,epoch+17);
    CHECK(r.history.totals[int(journal::Event::Nap)]==1);
    CHECK(r.energy.get()==95 && r.history.age==300);
}

struct Script : SessionDriver, Clock
{
    unsigned utc=epoch;
    Time localTime() const override { return {8,0}; }
    unsigned utcSeconds() const override { return utc; }
    struct Step { char key; const char* capture; unsigned ms,seconds; };
    std::vector<Step> steps;
    unsigned index=0;
    void add(char key=' ',const char* capture=nullptr,unsigned ms=16,unsigned seconds=0)
    { steps.push_back({key,capture,ms,seconds}); }
    unsigned input() override
    {
        SDL_Event e{};
        if(index==0) while(SDL_PollEvent(&e)) {}
        if(index==steps.size()) { e.type=SDL_EVENT_QUIT; CHECK(SDL_PushEvent(&e)); return 0; }
        auto s=steps[index++];
        utc+=s.seconds;
        if(s.key=='N')
        {
            e.type=SDL_EVENT_TEXT_INPUT;
            e.text.text="Maple";
            CHECK(SDL_PushEvent(&e));
        }
        else if(s.key!=' ')
        {
            e.key.key=s.key=='L'?SDLK_LEFT:s.key=='R'?SDLK_RIGHT:SDLK_RETURN;
            if(s.key!='U') { e.type=SDL_EVENT_KEY_DOWN; CHECK(SDL_PushEvent(&e)); }
            if(s.key!='D') { e.type=SDL_EVENT_KEY_UP; CHECK(SDL_PushEvent(&e)); }
        }
        return s.ms;
    }
    void rendered(SDL_Renderer* renderer,const Adoption& game,const Menu& menu) override
    {
        auto label=steps[index-1].capture;
        if(!label) return;
        std::string name=label;
        if(name=="asleep") CHECK(menu.settled());
        if(name=="wake") CHECK(menu.waking());
        if(name=="settings") CHECK(menu.settings());
        if(name=="home" || name=="return") CHECK(game.page==Adoption::Page::Home && !menu.inside());
        if(name[0]=='A') CHECK(menu.inside() && int(menu.selected())==name[1]-'0');
        auto surface=SDL_RenderReadPixels(renderer,nullptr);
        CHECK(surface && surface->w==512 && surface->h==640);
        CHECK(SDL_SavePNG(surface,("life-"+name+"-4x.png").c_str()));
        auto small=SDL_ScaleSurface(surface,128,160,SDL_SCALEMODE_NEAREST);
        CHECK(small && SDL_SavePNG(small,("life-"+name+".png").c_str()));
        SDL_DestroySurface(small);
        SDL_DestroySurface(surface);
    }
    void back(){add('D');add('U',nullptr,750);}
    void resume(){index=0; steps.clear(); add('O');add('R');add('O',"return");}
};

int main()
{
    simulation();
    DesktopRenderer renderer;
    CHECK(renderer.Initialize());
    std::string file="life-test-"+std::to_string(SDL_GetPerformanceCounter())+".sav";
    ProfileSlot slot(file);
    Script a;
    a.add('O',"start"); a.add('O',"customize"); a.add('R'); a.add('O');
    a.add('N',"name"); a.add('O',"home");
    a.add(' ',"morning",2800,10);
    for(int i=0;i<8;i++)
    {
        static const char* names[]={"A0","A1","A2","A3","A4","A5","A6","A7"};
        if(i) a.add('R');
        a.add('O',names[i]);
        if(i==3) { a.add('O'); a.add(' ',"park",1400); a.add(' ',nullptr,12000); a.add('O'); }
        if(i==7)
        {
            a.add('O',"needs"); a.back(); a.add('R'); a.add('O',"profile");
            a.add('O',"settings"); a.add('R'); a.add('O'); a.back();
        }
        a.back();
    }
    a.add('L'); a.add('O'); a.add('R'); a.add('O'); a.add(' ',"asleep",6500,7);
    CHECK(runMenu(renderer,a,slot,&a));
    ProfileSlot loaded(file);
    auto& p=loaded.saved;
    CHECK(loaded.valid && p.name=="Maple" && p.accessory==pup::Accessory::Bow);
    CHECK(p.needs.history.speed==life::Speed::Fast && p.needs.history.age==60+7*24);
    CHECK(p.needs.rest.credited==168 && p.needs.history.destinations[0]==1);
    Script b;
    b.utc=a.utc+600;
    b.add('O'); b.add('R'); b.add('O',"asleep");
    b.add('L'); b.add('L'); b.add('O');
    b.add(' ',nullptr,16,10);
    CHECK(runMenu(renderer,b,loaded,&b));
    ProfileSlot sleeping(file);
    CHECK(sleeping.saved.needs.rest.credited==168+600*24+60);
    Script c;
    c.utc=b.utc+2400;
    c.add('O'); c.add('R'); c.add('O'); c.add(' ',"wake",2200);
    c.add(' ',"rested",3000); c.add('O'); c.back();
    CHECK(runMenu(renderer,c,sleeping,&c));
    ProfileSlot awake(file);
    CHECK(awake.saved.needs.history.totals[int(journal::Event::Bedtime)]==1);
    Script d;
    d.utc=c.utc;
    d.resume();
    auto target=[&](unsigned days,unsigned hour,const char* name){
        auto age=days*life::day+(hour-8)*3600;
        auto seconds=unsigned((age-awake.saved.needs.history.age)/6);
        d.add(' ',name,hour==13?3200:hour==19?9400:6500,seconds);
        d.add('O'); d.add('L'); d.add('O'); // Water before walking
        d.add(' ',nullptr,4000); d.add('O'); d.back();
        d.add('R'); d.add('R'); d.add('R'); d.add('O'); d.add('O');
        d.add(' ',hour==13?"day-walk":hour==19?"sunset-walk":"night-walk",2600);
        CHECK(runMenu(renderer,d,awake,&d));
        CHECK(awake.saved.needs.history.age==age);
    };
    target(14,13,"summer");
    d.resume(); target(28,19,"autumn");
    d.resume(); target(42,23,"winter");
    CHECK(awake.saved.needs.history.stage()=="Adult");
    CHECK(awake.saved.needs.history.destinations[0]==1); // Interrupted walks
    CHECK(awake.saved.needs.history.totals[int(journal::Event::Drink)]==3);
    d.resume();
    d.add('L'); d.add('O'); d.add('O',"adult-needs"); d.back();
    d.add('R'); d.add('O',"adult"); d.back();
    d.add('L'); d.add('L'); d.add('O'); d.add('L'); d.add('L',"destinations");
    CHECK(runMenu(renderer,d,awake,&d));
    CHECK(SDL_SaveFile(file.c_str(),"bad",3));
    ProfileSlot recovered(file);
    CHECK(recovered.valid && recovered.saved.name=="Maple");
    CHECK(recovered.write(recovered.saved));
    CHECK(!ProfileSlot(file).repair && ProfileSlot(file).valid);
    renderer.Shutdown();
}
