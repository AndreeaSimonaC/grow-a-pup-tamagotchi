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

struct VetCanvas : DesktopCanvas
{
    using DesktopCanvas::DesktopCanvas;
    int item=-1, drawn=0;
    pup::Transform anchor{};

    void rotated(SpriteRegion region,int x,int y,int px,int py,float degrees,float zoom=1)
    {
        if (item>=0 && ((region.y==0 && region.x>=90) || (region.y>=104 && region.x%100==66)))
        {
            const auto& mount=pup::mounts[item];
            CHECK(region.width==mount.region.width);
            if (region.y>=104) CHECK((region.y-104)%76==item*22);
            else CHECK(region.x==mount.region.x);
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
    CHECK(largest>1300 && total-largest<=3);
}

static void test(SDL_Renderer* renderer,SDL_Surface* surface,int accessory,bool preview)
{
    using namespace home;
    VetCanvas room(renderer), puppy(renderer), faces(renderer), clinic(renderer);
    CHECK(room.load("assets/sprites/home.png") && puppy.load("assets/sprites/customize.png"));
    CHECK(faces.load("assets/sprites/food.png") && clinic.load("assets/sprites/vet.png"));
    Adoption game;
    for (int i=0;i<accessory;++i) game.update(0,false,true,false);
    game.update(0,false,false,true);
    game.name.type("Biscuit");
    game.apply(game.name.confirm());
    auto& needs=game.profile.needs;
    using C=vet::Condition;
    using A=vet::Action;
    Menu menu;
    auto tap=[&]{ menu.press(); menu.release(needs); };
    auto tick=[&](unsigned dt){ menu.tick(dt,needs); game.update(dt); };
    auto render=[&]{
        const auto m=vet::sample(menu,game.puppy.eyeFrame());
        const auto r=m.rig();
        const bool bib=m.bed && game.profile.accessory!=pup::Accessory::Cap;
        puppy.item=bib?-1:accessory;
        clinic.item=bib?accessory:-1;
        puppy.drawn=clinic.drawn=0;
        puppy.anchor=r.anchor(game.profile.accessory);
        clinic.anchor=m.restAnchor(r,game.profile.accessory);
        if (m.bed || menu.vetAction()==A::Treatment)
        {
            CHECK(SDL_SetRenderDrawColor(renderer,0,0,0,0));
            CHECK(SDL_RenderClear(renderer));
            vet::patient(clinic,puppy,faces,m,r,game.profile.accessory);
            if(m.posture)
            {
                auto pad=m.paw(r);
                CHECK(pad.y>=86 && pad.y<=93);
                CHECK(pad.angle==0);
            }
            CHECK(SDL_FlushRenderer(renderer));
            connected(surface);
            puppy.drawn=clinic.drawn=0;
        }
        home::draw(room,puppy,faces,clinic,game,menu,{12,0});
        CHECK(SDL_RenderPresent(renderer));
        CHECK(puppy.drawn+clinic.drawn==1);
        CHECK(int(game.profile.accessory)==accessory && game.profile.accessory==game.puppy.selection());
    };
    auto shot=[&](std::string name){
        if (!preview || accessory) return;
        save(name+"-native.png",surface->pixels,128,160);
        auto* enlarged=SDL_ScaleSurface(surface,512,640,SDL_SCALEMODE_NEAREST);
        CHECK(enlarged);
        save(name+"-4x.png",enlarged->pixels,512,640);
        SDL_DestroySurface(enlarged);
    };
    CHECK(needs.condition==C::Healthy);
    menu.move(4);
    tap();
    CHECK(menu.inVet() && menu.vetAction()==A::Checkup);
    menu.move(-1);
    CHECK(menu.vetAction()==A::Recovery);
    menu.move(1);
    render();
    shot("vet-menu");
    // All condition injection is local to this test executable.
    struct Visit
    {
        A action;
        C before,after;
        int energy, healthGain, energyGain, happyGain;
        const char* message;
        const char* file;
        int frame;
    };
    const Visit visits[]={
        {A::Checkup,C::Healthy,C::Healthy,70,0,0,2,"Looking great!","checkup",900},
        {A::Checkup,C::Sick,C::Sick,70,0,0,2,"Needs some rest!",nullptr,0},
        {A::Checkup,C::Injured,C::Injured,70,0,0,2,"A sore paw!",nullptr,0},
        {A::Checkup,C::Recovering,C::Recovering,70,0,0,2,"On the mend!",nullptr,0},
        {A::Medicine,C::Healthy,C::Healthy,70,0,0,0,"No medicine needed!","no-medicine",620},
        {A::Medicine,C::Sick,C::Recovering,70,12,0,0,"Feeling better!","medicine",1620},
        {A::Treatment,C::Healthy,C::Healthy,70,0,0,0,"No boo-boos!","no-treatment",620},
        {A::Treatment,C::Injured,C::Recovering,70,10,0,0,"All patched up!","treatment",2780},
        {A::Recovery,C::Healthy,C::Healthy,100,0,0,0,"Feeling great!","rested",680},
        {A::Recovery,C::Healthy,C::Healthy,50,0,12,2,"Rested and happy!",nullptr,0},
        {A::Recovery,C::Recovering,C::Healthy,50,5,12,2,"Feeling stronger!","recovery",2900}
    };
    for (auto v:visits)
    {
        needs.condition=v.before;
        needs.energy=v.energy;
        needs.health=60;
        needs.happiness=75;
        menu.move(int(v.action)-int(menu.vetAction()));
        tap();
        bool needed=v.healthGain || v.happyGain;
        CHECK(menu.phase()==Phase::Animation && menu.refused()!=needed);
        CHECK(menu.care().message==v.message);
        menu.move(1);
        menu.press();
        CHECK(menu.vetAction()==v.action);
        std::vector<unsigned char> frames;
        auto append=[&]{
            if (!preview || !v.file || (accessory && (v.action!=A::Recovery || !needed))) return;
            auto* p=static_cast<unsigned char*>(surface->pixels);
            frames.insert(frames.end(),p,p+128*160*4);
        };
        std::string base=std::string("vet-")+(v.file?v.file:"");
        if (accessory) base+="-"+std::to_string(accessory);
        for (int t=0;menu.phase()==Phase::Animation;t+=20)
        {
            CHECK(t<7500 && needs.condition==v.before);
            CHECK(needs.health.get()==60 && needs.energy.get()==v.energy && needs.happiness.get()==75);
            auto m=vet::sample(menu,game.puppy.eyeFrame());
            auto r=m.rig();
            auto anchor=r.anchor(game.profile.accessory);
            CHECK(anchor.angle==((accessory==0 || accessory==2)?r.neck.angle:r.head.angle));
            render();
            if (v.file && t==v.frame) shot(base);
            if(v.action==A::Treatment && needed)
            {
                if(t==1300) shot(base+"-raised");
                if(t==2700) shot(base+"-bandage");
                if(t==4220) shot(base+"-relief");
            }
            if (t%60==0) append();
            tick(20);
        }
        menu.release(needs);
        CHECK(menu.phase()==(needed?Phase::Result:Phase::Menu));
        for (int i=0;i<14;++i) {render(); append(); tick(60);}
        if (!frames.empty()) save(base+"-frames.png",frames.data(),128,frames.size()/512);
        if (needed)
        {
            if (v.file) shot(base+"-result");
            tap();
        }
        CHECK(menu.phase()==Phase::Menu && menu.vetAction()==v.action);
        CHECK(needs.health.get()==60+v.healthGain && needs.energy.get()==v.energy+v.energyGain);
        CHECK(needs.condition==v.after && needs.happiness.get()==75+v.happyGain);
        if (v.healthGain)
        {
            tap();
            tick(8000);
            CHECK(needs.health.get()==60+v.healthGain);
            if (menu.phase()==Phase::Result) tap();
        }
    }
    needs.condition=C::Recovering;
    needs.energy=99; needs.health=99; needs.happiness=99;
    tap(); tick(9000);
    CHECK(needs.health.get()==100 && needs.energy.get()==100 && needs.happiness.get()==100);
    tap();
    menu.press(); tick(Menu::holdMs); menu.release(needs);
    CHECK(!menu.inside() && menu.selected()==Activity::Vet && menu.page()==1);
    CHECK(!vet::plan(A::Medicine,C::Injured,50).needed);
    CHECK(!vet::plan(A::Treatment,C::Sick,50).needed);
}

int main(int argc,char** argv)
{
    vet::Motion previous;
    for (int t=0;t<6900;t+=10)
    {
        vet::Motion current;
        vet::rest(current,t);
        auto a=previous.rig(), b=current.rig();
        CHECK(std::abs(a.head.x-b.head.x)<=1 && std::abs(a.head.y-b.head.y)<=2);
        CHECK(std::abs(a.neck.y-b.neck.y)<=2);
        CHECK(std::abs(previous.p.eyes-current.p.eyes)<=1);
        previous=current;
    }
    CHECK(SDL_Init(0));
    auto* surface=SDL_CreateSurface(128,160,SDL_PIXELFORMAT_RGBA32);
    CHECK(surface && surface->pitch==512);
    auto* renderer=SDL_CreateSoftwareRenderer(surface);
    CHECK(renderer);
    for (int i=0;i<4;++i) test(renderer,surface,i,argc==2 && std::string(argv[1])=="--preview");
    SDL_DestroyRenderer(renderer);
    SDL_DestroySurface(surface);
    SDL_Quit();
}
