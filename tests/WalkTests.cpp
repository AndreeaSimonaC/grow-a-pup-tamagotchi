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

struct WalkCanvas : DesktopCanvas
{
    using DesktopCanvas::DesktopCanvas;
    int item=-1, drawn=0;
    pup::Transform anchor{};

    void rotated(SpriteRegion region,int x,int y,int px,int py,float degrees,float zoom=1)
    {
        if (item>=0 && region.y==0 && region.x>=90)
        {
            const auto& mount=pup::mounts[item];
            CHECK(region.width==mount.region.width);
            CHECK(region.x==mount.region.x);
            CHECK(px-x==mount.pivotX && py-y==mount.pivotY);
            CHECK(px==std::lround(anchor.x) && py==std::lround(anchor.y));
            CHECK(degrees==anchor.angle && zoom==anchor.scale);
            ++drawn;
        }
        DesktopCanvas::rotated(region,x,y,px,py,degrees,zoom);
    }
};

// Flood-fill the rendered puppy on transparent pixels. A detached ear,
// paw, accessory or tail can pass anchor checks but not this silhouette test.
static void connected(SDL_Surface* surface)
{
    constexpr int width=128, size=width*160;
    bool solid[size]{};
    for (int i=0;i<size;++i)
        solid[i]=static_cast<unsigned char*>(surface->pixels)[4*i+3]>=96;
    std::vector<int> queue;
    int largest=0, total=0;
    for (int i=0;i<size;++i)
    {
        if (!solid[i]) continue;
        queue.clear();
        queue.push_back(i);
        solid[i]=false;
        for (size_t j=0;j<queue.size();++j)
        {
            int k=queue[j];
            CHECK(k%width>0 && k%width<width-1 && k>=width && k<size-width);
            for (int d:{-width-1,-width,-width+1,-1,1,width-1,width,width+1})
                if (solid[k+d])
                {
                    solid[k+d]=false;
                    queue.push_back(k+d);
                }
        }
        total+=int(queue.size());
        largest=std::max(largest,int(queue.size()));
    }
    if (total-largest>3) std::fprintf(stderr,"detached: %d pixels\n",total-largest);
    CHECK(largest>1300 && total-largest<=3);
}

static void movement()
{
    using namespace walk;
    Outing trip;
    trip.place=Place::Beach;
    auto advance=[&](int from,int to){
        for (int t=from;t<to;t+=10) trip.tick(10,t);
    };
    advance(0,3000);
    CHECK(trip.next==8);
    for (int i=0;i<8;++i)
    {
        const auto mark=trip.tracks[i];
        CHECK(mark.direction==1 && mark.far==(i%2==0));
        CHECK(mark.x==startX+rearHip+8+halfStride*(i+1));
    }
    advance(3000,4280);
    CHECK(trip.next==10);
    CHECK(trip.tracks[8].direction==-1 && !trip.tracks[8].far);
    CHECK(trip.tracks[9].direction==-1 && trip.tracks[9].far);
    CHECK(trip.tracks[8].x-trip.tracks[9].x==halfStride);
    CHECK(trip.tracks[8].x==startX+rearHip+87-7);

    trip.begin();
    trip.react(0);
    advance(0,200);
    int before=trip.next;
    advance(200,540);
    CHECK(trip.next==before);
    CHECK(trip.jump(540)>0);
    CHECK(pup::spring(110,9)<0 && pup::spring(370,9)==9);
    CHECK(pup::spring(640,9)<0 && pup::spring(820,9)==0);
    for (int t=0;t<=820;t+=10)
    {
        int lift=pup::spring(t,6);
        CHECK(std::abs(lift-pup::spring(t-10,6))<=1);
        auto r=pup::Rig::seatedReaction(44,lift,0,0,0);
        CHECK(r.paws.y==103-std::max(lift,0));
    }
}

static void cycle(SDL_Surface* surface,SDL_Renderer* renderer,WalkCanvas& art,
                  WalkCanvas& puppy,WalkCanvas& faces,const Adoption& game,bool preview)
{
    using namespace walk;
    for (auto facing:{Facing::Right,Facing::Left})
    {
        const bool left=facing==Facing::Left;
        std::vector<unsigned char> frames;
        for (int i=0;i<stride;++i)
        {
            home::Menu menu;
            home::Needs needs;
            menu.move(3);
            menu.press(); menu.release(needs);
            menu.press(); menu.release(needs);
            // Sample one complete constant-speed stride in the guided walk.
            menu.tick(120+(48+i)*2760/96,needs);
            auto m=sample(menu,0);
            CHECK(m.frame==i);
            m.facing=facing;
            m.x=30;
            const auto rig=m.rig();
            puppy.item=int(game.profile.accessory);
            puppy.anchor=rig.anchor(game.profile.accessory);
            puppy.drawn=0;
            CHECK(SDL_SetRenderDrawColor(renderer,0,0,0,0));
            CHECK(SDL_RenderClear(renderer));
            character(art,puppy,faces,game,m);
            CHECK(SDL_FlushRenderer(renderer));
            CHECK(puppy.drawn==1);
            connected(surface);
            // Only the near pair can reach row 118. Follow the front pad
            // through all sixteen support samples in both directions.
            const int phase=(i+15)%stride;
            if (phase<=stanceEnd)
            {
                const int centre=48+8-phase;
                int sole=0;
                for (int x=centre-5;x<=centre+5;++x)
                {
                    const int screenX=m.x+(left?67-x:x);
                    auto* pixel=static_cast<unsigned char*>(surface->pixels)+118*surface->pitch+4*screenX;
                    if (pixel[3]>=128) ++sole;
                }
                CHECK(sole>=6);
            }
            puppy.item=-1;
            if (!preview) continue;
            art.clear(0xBCECCA);
            art.fill(0,104,128,56,0xFBD19B);
            for (int x=-stride+(left?i:-i);x<128;x+=stride)
            {
                art.fill(x,127,4,1,0xE2A66B);
                art.fill(x+9,110,3,1,0xE2A66B);
            }
            puppy.sprite({56,100,60,6},34,115);
            character(art,puppy,faces,game,m);
            CHECK(SDL_RenderPresent(renderer));
            auto* zoom=SDL_ScaleSurface(surface,384,480,SDL_SCALEMODE_NEAREST);
            CHECK(zoom);
            auto* top=static_cast<unsigned char*>(zoom->pixels)+zoom->pitch*96;
            frames.insert(frames.end(),top,top+zoom->pitch*300);
            SDL_DestroySurface(zoom);
        }
        if (preview) save(left?"walk-left-frames.png":"walk-right-frames.png",
                         frames.data(),384,300*stride);
    }
}

static void test(SDL_Renderer* renderer,SDL_Surface* surface,int accessory,bool preview)
{
    using namespace home;
    WalkCanvas room(renderer), puppy(renderer), faces(renderer), outdoor(renderer);
    CHECK(room.load("assets/sprites/home.png") && puppy.load("assets/sprites/customize.png"));
    CHECK(faces.load("assets/sprites/food.png") && outdoor.load("assets/sprites/walk.png"));
    Adoption game;
    for (int i=0;i<accessory;++i) game.update(0,false,true,false);
    game.update(0,false,false,true);
    game.name.type("Biscuit");
    game.apply(game.name.confirm());
    cycle(surface,renderer,outdoor,puppy,faces,game,preview);
    auto& needs=game.profile.needs;
    Menu menu;
    auto tap=[&]{ menu.press(); menu.release(needs); };
    auto tick=[&](unsigned dt){ menu.tick(dt,needs); game.update(dt); };
    auto shot=[&](std::string name){
        if (!preview) return;
        save(name+"-native.png",surface->pixels,128,160);
        auto* enlarged=SDL_ScaleSurface(surface,512,640,SDL_SCALEMODE_NEAREST);
        CHECK(enlarged);
        save(name+"-4x.png",enlarged->pixels,512,640);
        SDL_DestroySurface(enlarged);
    };
    auto render=[&]{
        home::draw(room,puppy,faces,outdoor,game,menu,{12,0});
        CHECK(SDL_RenderPresent(renderer));
        CHECK(int(game.profile.accessory)==accessory && game.profile.accessory==game.puppy.selection());
    };
    menu.move(3);
    tap();
    CHECK(menu.inWalk());
    menu.move(-1);
    CHECK(menu.outing().place==walk::Place::Forest);
    menu.move(1);
    render();
    shot("walk-menu");
    const char* names[]={"park","beach","forest","sleepy"};
    int sampleMs[]={3280,3700,6120,800};
    int happy[]={10,13,12,0}, cost[]={6,10,9,0};
    for (int i=0;i<4;++i)
    {
        const bool sleepy=i==3;
        CHECK(int(menu.outing().place)==i%3);
        needs.energy=sleepy?10:50;
        needs.health=85; needs.happiness=65; needs.hygiene=90;
        tap();
        CHECK(menu.phase()==Phase::Animation && menu.refused()==sleepy);
        std::string base=std::string("walk-")+names[i];
        std::vector<unsigned char> frames;
        auto append=[&]{
            if (!preview) return;
            auto* p=static_cast<unsigned char*>(surface->pixels);
            frames.insert(frames.end(),p,p+128*160*4);
        };
        bool gait[walk::stride]{};
        int previous=0;
        bool sawHop=false, sawReach=false, sawSniff=false, wentBack=false;
        for (int t=0;menu.phase()==Phase::Animation;t+=20)
        {
            CHECK(t<11000 && needs.energy.get()==(sleepy?10:50) && needs.happiness.get()==65);
            if (accessory!=0 && accessory!=3 && t==1180) menu.move(1);
            if (accessory!=0 && accessory!=3 && t==1560) CHECK(menu.outing().offset()==(sleepy?0:walk::halfStride));
            if (accessory!=0 && accessory!=3 && t==1640) menu.move(-1);
            if (accessory!=0 && accessory!=3 && t==2080)
            {
                tap();
                CHECK(bool(menu.outing().reaction)==!sleepy);
            }
            if (!sleepy && accessory==1 && t==5900)
            {
                tap();
                CHECK(menu.outing().gesture==(i==0?walk::Gesture::Look:i==1?walk::Gesture::Hop:walk::Gesture::Paw));
            }
            if (!sleepy)
            {
                auto m=walk::sample(menu,game.puppy.eyeFrame());
                CHECK(std::abs(m.distance-previous)<=2 && m.frame>=0 && m.frame<32);
                CHECK(m.scroll+m.x==m.distance-18);
                if (m.frame<walk::stride) gait[m.frame]=true;
                sawHop|=m.hop>5;
                sawReach|=m.reach==3;
                sawSniff|=m.sniff>=19;
                wentBack|=m.distance<previous;
                previous=m.distance;
                // Centre the isolated sprite so entrance clipping cannot
                // hide a disconnected tail or create a false split.
                m.x=20;
                puppy.item=accessory;
                puppy.anchor=m.rig().anchor(game.profile.accessory);
                puppy.drawn=0;
                CHECK(SDL_SetRenderDrawColor(renderer,0,0,0,0));
                CHECK(SDL_RenderClear(renderer));
                walk::character(outdoor,puppy,faces,game,m);
                CHECK(SDL_FlushRenderer(renderer));
                connected(surface);
                CHECK(puppy.drawn==1);
                puppy.item=-1;
            }
            render();
            if (t==sampleMs[i]) shot(base);
            if (t%40==0) append();
            tick(20);
        }
        CHECK(menu.phase()==(sleepy?Phase::Menu:Phase::Result));
        if (!sleepy)
        {
            for (bool seen:gait) CHECK(seen);
            CHECK(sawSniff && sawHop==(i==1) && sawReach==(i==2));
            if (accessory==3) CHECK(wentBack==(i==1));
        }
        for (int f=0;f<21;++f) {render();append();tick(40);}
        if (preview) save(base+"-frames.png",frames.data(),128,frames.size()/512);
        CHECK(needs.happiness.get()==65+happy[i] && needs.energy.get()==(sleepy?10:50-cost[i]));
        CHECK(needs.health.get()==85+(i==0 || i==2) && needs.hygiene.get()==(i==1?87:90));
        if (!sleepy) { shot(base+"-result"); tap(); }
        CHECK(menu.phase()==Phase::Menu && int(menu.outing().place)==i%3);
        menu.move(1);
    }
    needs.hygiene=1; needs.energy=11; needs.happiness=99;
    tap(); tick(10300); menu.press(); tick(100); menu.release(needs);
    CHECK(menu.phase()==Phase::Result && needs.hygiene.get()==0 && needs.happiness.get()==100);
    tap(); menu.press(); tick(Menu::holdMs); menu.release(needs);
    CHECK(!menu.inside() && menu.selected()==Activity::Walk);
}

int main(int argc,char** argv)
{
    movement();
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
