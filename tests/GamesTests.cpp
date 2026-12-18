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

using namespace games;
using home::Phase;
struct Play
{
    Adoption game;
    home::Menu menu;
    home::Needs& n=game.profile.needs;
    Play(int kind=0)
    {
        game.page=Adoption::Page::Home;
        game.profile.name="Pip";
        menu.move(2);
        ok();
        menu.move(kind);
        CHECK(menu.inGames() && int(menu.play().kind)==kind);
    }
    void tick(unsigned dt) { game.update(dt); menu.tick(dt,n); }
    void ok() { menu.press(); menu.release(n); }
    void hold() { menu.press(); tick(home::Menu::holdMs); menu.release(n); }
    void aim(int from,int to)
    {
        while(from!=to)
        {
            int d=from<to?1:-1;
            menu.move(d);
            from+=d;
        }
    }
};

static void rules()
{
    Play p;
    auto& m=p.menu;
    m.move(-1);
    CHECK(m.play().kind==Kind::Run);
    m.move(1);
    p.n.happiness=99;
    p.n.energy=8;
    p.ok();
    p.tick(15000);
    CHECK(m.phase()==Phase::Result && m.play().score==0);
    p.tick(5000);
    CHECK(p.n.happiness.get()==100 && p.n.energy.get()==5 && p.n.history.arcade.total()==1);
    p.ok();
    p.ok();
    CHECK(m.refused());
    p.tick(sleepyMs);
    CHECK(m.phase()==Phase::Menu && p.n.history.arcade.total()==1);
    p.hold();
    CHECK(!m.inside() && m.selected()==home::Activity::Games);
    for(int i=0;i<4;i++)
    {
        Play cancel(i);
        auto before=profile::encode(cancel.game.profile);
        cancel.ok();
        cancel.tick(i==0?14900:500);
        cancel.hold();
        CHECK(cancel.menu.phase()==Phase::Menu && cancel.menu.inGames());
        CHECK(profile::encode(cancel.game.profile)==before);
    }

    Play catchAll;
    catchAll.ok();
    for(int i=0;i<5;i++)
    {
        auto& b=catchAll.menu.play().ball;
        catchAll.aim(b.lane,b.target);
        catchAll.tick(920);
        catchAll.ok();
        catchAll.tick(2080);
        CHECK(catchAll.menu.play().score==i+1);
    }
    Play miss;
    miss.ok();
    auto& b=miss.menu.play().ball;
    miss.aim(b.lane,(b.target+1)%3);
    miss.tick(920); miss.ok(); miss.tick(2080);
    miss.aim(b.lane,b.target);
    miss.ok(); miss.tick(3000);
    CHECK(miss.menu.play().score==0);

    Play search(1);
    search.ok();
    for(int i=0;i<3;i++)
    {
        auto& b=search.menu.play().bone;
        int marked=b.order[b.answer];
        search.ok();
        search.tick(1800);
        for(int k=0;k<2+i;k++)
        {
            search.tick(560);
            auto left=box(b,b.pair),right=box(b,b.pair+1);
            CHECK(std::abs(left.x-right.x)<=1 && right.y-left.y>=24);
            search.tick(560);
            CHECK(b.order[b.answer]==marked);
        }
        CHECK(b.phase==Bone::Phase::Choose);
        search.aim(b.slot,(b.answer+(i==1))%3);
        search.ok();
        search.tick(2300);
    }
    CHECK(search.menu.phase()==Phase::Result && search.menu.play().score==2);

    Play memory(2);
    memory.ok();
    const auto& cards=memory.menu.play().cards;
    memory.ok();
    memory.tick(140);
    CHECK(cardWidth(cards,0)==2);
    memory.menu.move(1);
    memory.menu.press();
    memory.tick(200);
    memory.menu.release(memory.n);
    CHECK(cards.first==0 && cards.slot==0 && cards.second<0);
    int wrong=1;
    while(cards.deck[wrong]==cards.deck[0]) ++wrong;
    memory.aim(0,wrong);
    memory.ok();
    memory.tick(300);
    memory.ok();
    CHECK(cards.phase==Memory::Phase::Show && cards.attempts==1);
    memory.tick(1180);
    CHECK(cards.first<0 && memory.menu.play().score==0);
    for(int i=0;i<4;i++)
    {
        memory.aim(cards.slot,i);
        memory.ok(); memory.tick(280);
        for(int j=i+1;j<4;j++) if(cards.deck[i]==cards.deck[j])
        {
            memory.aim(i,j);
            memory.ok(); memory.tick(1200);
            CHECK(cards.matched[i] && cards.matched[j]);
        }
        if(memory.menu.phase()==Phase::Result) break;
    }
    CHECK(memory.menu.phase()==Phase::Result && cards.attempts==3);
    Play run(3);
    run.ok();
    const auto& r=run.menu.play().run;
    for(int i=0;i<9;i++)
    {
        int lane=i%3==0?1-r.obstacle:r.obstacle;
        run.menu.move(lane?1:-1);
        run.tick(1750);
        CHECK(r.ground==Run::y(lane));
        if(i%3==1) run.ok();
        run.tick(500);
        CHECK((r.stumble>0)==(i%3==2));
        run.tick(1750);
    }
    CHECK(run.menu.phase()==Phase::Result && run.menu.play().score==6);
    Session a,batch;
    a.kind=batch.kind=Kind::Run;
    a.begin(); batch.begin();
    for(int j=0;j<317;j++) a.tick(37);
    batch.tick(317*37);
    CHECK(a.run.index==batch.run.index && a.run.t==batch.run.t && a.score==batch.score);
}

static void persistence()
{
    Play p;
    auto& g=p.n.history.arcade;
    for(int i=0;i<4;i++)
    {
        g.complete(Kind(i),2);
        g.complete(Kind(i),3);
        CHECK(g.games[i].plays==2 && g.games[i].best==(i==2?2:3));
    }
    p.n.advance(1800000000);
    p.n.history.record(journal::Event::Meal);
    p.n.mastery[1]=65;
    ProfileSlot slot("games-test.sav");
    CHECK(slot.write(p.game.profile));
    ProfileSlot saved(slot.path);
    CHECK(saved.valid && saved.saved.needs.history.arcade.total()==8);
    auto bytes=profile::encode(p.game.profile);
    CHECK(profile::encode(saved.saved)==bytes);
    bytes[3]=3;
    bytes[17]=100-bytes[17];
    p.n.history.speed=life::Speed::Real;
    profile::put(bytes,profile::gamesAt,profile::checksum(bytes,profile::gamesAt));
    CHECK(SDL_SaveFile(slot.path.c_str(),bytes.data(),profile::journalSize));
    ProfileSlot old(slot.path);
    g={};
    CHECK(old.valid && profile::encode(old.saved)==profile::encode(p.game.profile));
}
struct Art:DesktopCanvas
{
    using DesktopCanvas::DesktopCanvas;
    int accessory=-1,drawn=0;
    void rotated(SpriteRegion region,int x,int y,int px,int py,float angle,float scale=1)
    {
        if(accessory>=0 && region.y==0 && region.x>=90)
        {
            const auto& mount=pup::mounts[accessory];
            CHECK(region.x==mount.region.x && region.height==mount.region.height);
            CHECK(px-x==mount.pivotX && py-y==mount.pivotY);
            CHECK(x>=0 && x+region.width<=128 && y>=0 && y+region.height<=150);
            CHECK(scale==1 && std::abs(angle)<=15);
            ++drawn;
        }
        DesktopCanvas::rotated(region,x,y,px,py,angle,scale);
    }
};

// Replay ordinary button edges through Home. Never modify a live game's state.
static void inputs(Play& p)
{
    auto& m=p.menu;
    const auto& s=m.play();
    if(s.kind==Kind::Catch)
    {
        auto& b=s.ball;
        if(b.t>=240 && b.t<800 && b.lane!=b.target) m.move(b.target>b.lane?1:-1);
        if(b.ball!=2 && b.t>=880 && b.t<960) p.ok();
    }
    else if(s.kind==Kind::Bone)
    {
        auto& b=s.bone;
        if(b.phase!=Bone::Phase::Choose) return;
        int ms=m.elapsed()%400;
        if(ms>=40) return;
        int next=(b.answer+(b.round==1))%3;
        if(next==b.slot) p.ok(); else m.move(1);
    }
    else if(s.kind==Kind::Memory)
    {
        const auto& cards=s.cards;
        if(cards.phase!=Memory::Phase::Pick || m.elapsed()%480>=40) return;
        int next=0;
        if(cards.first==-1)
        {
            while(next<4 && cards.matched[next]) ++next;
        }
        else
        {
            const bool match=cards.attempts>0;
            while(next<4 && (next==cards.first || (cards.deck[next]==cards.deck[cards.first])!=match)) ++next;
        }
        if(next==cards.slot) p.ok(); else m.move(1);
    }
    else
    {
        auto& r=s.run;
        if(r.t==800)
        {
            const int lane=r.index%2?r.obstacle:1-r.obstacle;
            m.move(lane?1:-1);
        }
        if(r.index%2 && r.index!=5 && r.t>=1500 && r.t<1540) p.ok();
    }
}

static void render(SDL_Renderer* renderer,SDL_Surface* surface,bool preview)
{
    Art art(renderer),dog(renderer),face(renderer),trail(renderer),journalArt(renderer);
    CHECK(art.load("assets/sprites/games.png"));
    CHECK(dog.load("assets/sprites/customize.png"));
    CHECK(face.load("assets/sprites/food.png"));
    CHECK(trail.load("assets/sprites/walk.png"));
    CHECK(journalArt.load("assets/sprites/status.png"));
    auto pixels=static_cast<unsigned*>(surface->pixels);
    auto shot=[&](std::string name){
        if(!preview) return;
        save(name+"-native.png",pixels,128,160);
        std::vector<unsigned> large(512*640);
        for(int y=0;y<640;y++) for(int x=0;x<512;x++)
            large[y*512+x]=pixels[y/4*128+x/4];
        save(name+"-4x.png",large.data(),512,640);
    };
    const char* labels[]={"catch","bone","memory","run"};
    for(int item=0;item<4;item++)
    {
        Play p;
        auto& m=p.menu;
        p.game.profile.accessory=pup::Accessory(item);
        dog.accessory=item;
        for(int i=0;i<4;i++)
        {
            std::string name=std::string("games-")+labels[i];
            std::vector<unsigned> frames;
            auto draw=[&]{
                dog.drawn=0;
                home::draw(art,dog,face,trail,p.game,m,{});
                CHECK(SDL_RenderPresent(renderer));
                CHECK(dog.drawn==1);
                if(preview && item==0) frames.insert(frames.end(),pixels,pixels+128*160);
            };
            CHECK(int(m.play().kind)==i);
            if(!item && !i) { draw(); shot("games-menu"); }
            int energy=p.n.energy.get(),happiness=p.n.happiness.get();
            p.ok();
            int dt=preview && !item?40:(i==3?100:80);
            for(int j=0;j<1000 && m.phase()==Phase::Animation;j++)
            {
                inputs(p);
                draw();
                const int key[]={32,58,152,155};
                if(j==key[i] && item==0) shot(name);
                p.tick(dt);
            }
            CHECK(m.phase()==Phase::Result);
            CHECK(p.n.energy.get()==energy-cost && p.n.happiness.get()==std::min(100,happiness+joy));
            CHECK(p.n.history.arcade.total()==unsigned(i+1));
            CHECK(p.n.history.arcade.games[i].plays==1);
            for(int j=0;j<1200;j+=dt){ draw(); p.tick(dt); }
            if(preview && !item)
            {
                shot(name+"-result");
                // Four columns keep tall 25 fps captures within PNG decoder limits.
                const int count=int(frames.size()/(128*160));
                const int height=160*((count+3)/4);
                std::vector<unsigned> sheet(512*height);
                for(int j=0;j<(count+3)/4*4;j++) for(int y=0;y<160;y++)
                    std::copy_n(frames.data()+(std::min(j,count-1)*160+y)*128,128,
                                sheet.data()+512*(j/4*160+y)+j%4*128);
                save(name+"-frames.png",sheet.data(),512,height);
            }
            p.ok();
            CHECK(m.phase()==Phase::Menu && int(m.play().kind)==i);
            m.move(1);
        }
        p.hold();
        m.move(5); p.ok(); m.move(-1); p.ok(); m.move(-1);
        CHECK(m.inStatus() && m.browser().page==journal::pages-1);
        home::draw(art,dog,face,journalArt,p.game,m,{});
        CHECK(SDL_RenderPresent(renderer));
        if(!item) shot("games-journal");
    }
}

int main(int argc,char**)
{
    CHECK(SDL_Init(0));
    rules();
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

