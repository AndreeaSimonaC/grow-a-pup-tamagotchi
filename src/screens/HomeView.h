#pragma once
#include "NameView.h"
#include "BathView.h"
#include "VetView.h"
#include "WalkView.h"
#include "TrainingView.h"
#include "SleepView.h"
#include "StatusView.h"
#include "GamesView.h"

namespace home
{
// Keep interface elements outside the approved room and puppy composition.
inline constexpr SpriteRegion hud{0,0,128,20};
inline constexpr SpriteRegion clockArea{84,21,42,16};
inline constexpr SpriteRegion activities{0,126,128,34};
inline constexpr int puppyOffset = 9;

template<class Canvas>
void background(Canvas& room)
{
    room.clear(0xFFDAA6);
    // Honey-coloured wall trim and a shallow baseboard.
    room.fill(0,0,128,20,0xF5BA7C);
    room.fill(0,18,128,2,0xC37A44);
    room.fill(0,20,128,1,0xFFEAC1);
    room.fill(0,78,128,9,0xA45430);
    room.fill(0,79,128,6,0xDF8B4F);
    room.fill(0,79,128,1,0xFFBD73);

    // Stagger the plank joints, leaving the foreground free for the activity bar.
    constexpr unsigned boards[] = {0xE69655,0xF2A75F,0xED9D5B,0xF6AF6B,0xE99B57,0xEA9B58};
    for (int i=0; i<6; ++i)
    {
        int y = 87 + i*13;
        int h = i==5 ? 8 : 13;
        room.fill(0,y,128,h,boards[i]);
        room.fill(0,y,128,1,0xC97A43);
        room.fill(0,y+1,128,1,0xFFBC77);
        for (int x=(i*37+12)%74; x<128; x+=74)
            room.fill(x,y+1,1,h-1,0xD78649);
    }

    room.sprite({0,0,68,54},14,23);
    room.fill(0,48,20,3,0xAB572C);
    room.fill(0,48,20,1,0xE79348);
    room.sprite({102,0,26,32},0,27);
    room.sprite({102,32,18,18},89,39);
    room.sprite({68,0,34,42},94,51);
    room.sprite({0,54,118,32},5,93);
}

template<class Canvas>
void scene(Canvas& room, Canvas& character, const Adoption& game)
{
    background(room);
    game.puppy.drawPuppy(character,puppyOffset);
}

inline constexpr unsigned ink=0x542B1D, cream=0xFFF2D6, yellow=0xFFCA50;

constexpr SpriteRegion icon(Activity activity)
{
    int i = int(activity);
    return {22*(i%4),96+22*(i/4),22,22};
}

// Small HUD glyphs, one bit per pixel. The bowl comes from the room atlas.
template<class Canvas>
void symbol(Canvas& c, int x, int y, const unsigned* rows, unsigned color)
{
    for (int j=0; j<10; ++j)
        for (int i=0; i<10; ++i)
            if (rows[j] & (512u>>i)) c.fill(x+i,y+j,1,1,color);
}

template<class Canvas>
void meters(Canvas& c, const Needs& needs)
{
    constexpr unsigned heart[] = {0,0xCC,0x1FE,0x3FF,0x3FF,0x1FE,0xFC,0x78,0x30,0};
    constexpr unsigned bolt[] = {0x3C,0x78,0xF0,0x1E0,0x1FE,0x7C,0x78,0x70,0x60,0x40};
    const int values[] = {needs.satiety.get(),needs.happiness.get(),needs.energy.get()};
    constexpr unsigned colors[] = {0xE86332,0xED476B,0xF59C10};
    for (int i=0; i<3; ++i)
    {
        int x=2+42*i;
        if (!i) c.sprite({88,96,12,12},x+2,3);
        else
        {
            symbol(c,x+3,5,i==1?heart:bolt,ink);
            symbol(c,x+3,4,i==1?heart:bolt,i==1?0xF04462:0xFFDC39);
        }
        // Clip the fill to the rounded track, including at 0% and 100%.
        const int width=(values[i]+2)/5;
        for (int row=0; row<5; ++row)
        {
            int inset = row==0 || row==4 ? 1 : 0;
            int span = 20-2*inset;
            int filled = std::clamp(width-inset,0,span);
            c.fill(x+16+inset,7+row,span,1,cream);
            if (filled) c.fill(x+16+inset,7+row,filled,1,colors[i]);
        }
    }
}

template<class Canvas>
void clockFace(Canvas& c, Time time)
{
    constexpr unsigned digits[][4] = {
        {62,65,65,62},{0,66,127,64},{98,81,73,70},{34,65,73,54},{28,18,127,16},
        {39,69,69,57},{62,73,73,50},{1,113,13,3},{54,73,73,54},{38,73,73,62}
    };
    const int number[] = {time.hour/10,time.hour%10,time.minute/10,time.minute%10};
    for (int i=0;i<4;++i)
        for (int col=0;col<4;++col)
            for (int row=0;row<7;++row)
                if (digits[number[i]][col] & (1<<row))
                    c.fill(99+5*i+(i>=2?4:0)+col,25+row,1,1,ink);
    c.fill(110,27,1,1,ink);
    c.fill(110,30,1,1,ink);
}

template<class Canvas>
void timeSettings(Canvas& c,const Menu& menu,const Needs& n)
{
    c.clear(0xFFEAC1);
    naming::text(c,64,10,"GAME TIME",journal::pine,true);
    constexpr std::string_view seasons[]={"Spring","Summer","Autumn","Winter"};
    naming::text(c,64,24,seasons[int(n.history.season())],ink);
    constexpr std::string_view names[]={"Real time","Cozy","Fast"};
    for(int i=0;i<3;i++)
    {
        int y=40+26*i;
        naming::pill(c,6,y,116,22,i==int(menu.choice(n))?yellow:cream);
        journal::label(c,12,y+7,names[i],true);
        journal::number(c,100,y+7,24/life::factors[i]);
        journal::label(c,103,y+7,"h");
    }
    naming::text(c,64,123,"Hours per game day",ink);
    naming::text(c,64,141,"OK to apply",journal::pine,true);
}

template<class Canvas>
void livingRoom(Canvas& c,Canvas& dog,Canvas& face,const Adoption& game,unsigned ms)
{
    const auto& n=game.profile.needs;
    const auto& h=n.history;
    if(h.origin==life::day) return scene(c,dog,game);
    background(c);
    life::ambience(c,h,ms,false);
    bool sleepy=n.energy.get()<life::tired || h.light()==life::Period::Night;
    bool quiet=sleepy || h.light()==life::Period::Evening || n.happiness.get()<life::lonely ||
               n.hygiene.get()<life::dirty || n.condition!=vet::Condition::Healthy;
    bool hungry=n.satiety.get()<=life::hungry || n.hydration.get()<life::waterHint;
    int t=ms%13700;
    int glance=food::ease(t,{{0,0},{2300,0},{2860,3},{3800,3},{4500,0}});
    int nod=quiet?food::ease(t,{{0,0},{5600,0},{6200,3},{7200,3},{8100,0}}):0;
    food::Pose p;
    p.eyes=nod==3?2:game.puppy.eyeFrame();
    p.wag=int((ms/(quiet?2:1))%1000000);
    p.perk=!quiet && ms>360 && ms<1030;
    int breath=food::ease(ms%3800,{{0,0},{1800,1},{3500,0}});
    auto rig=pup::Rig::seated({31,39},hungry?-glance:glance,nod-breath+(hungry?glance:0),
                              hungry?-glance:glance);
    dog.sprite({56,100,60,6},34,104);
    food::drawPose(face,dog,game,p,rig);
    if(nod==3 && t<6920) rig.head.draw(face,{0,134,26,18},-13,-12);
    if(ms<2000 || (t>8800 && t<11000))
    {
        auto mood=journal::mood(n);
        if(ms<2000) mood=h.age?"Welcome back!":"Hello!";
        else if(mood=="Feeling good!")
        {
            constexpr std::string_view greetings[]={"Good morning!","Play time?","Cozy evening","Sleepy time"};
            mood=greetings[int(h.light())];
        }
        naming::text(c,64,113,mood,ink,true);
    }
}

template<class Canvas>
void draw(Canvas& room, Canvas& character, Canvas& foodArt, Canvas& activityArt, const Adoption& game, const Menu& menu, Time time,
          Canvas* bedroom=nullptr)
{
    if(menu.settings()) return timeSettings(room,menu,game.profile.needs);
    if (menu.inGames()) return games::draw(room,character,foodArt,activityArt,game,menu);
    if (menu.inStatus()) return journal::draw(activityArt,character,room,game,menu);
    if (menu.inSleep() && bedroom)
        return slumber::draw(*bedroom,character,foodArt,room,activityArt,game,menu,time);
    if (menu.inTraining()) return training::draw(room,character,foodArt,activityArt,game,menu);
    if (menu.inWalk()) return walk::draw(activityArt,character,foodArt,game,menu);
    if (menu.inVet()) return vet::draw(activityArt,character,foodArt,game,menu);
    if (menu.inBath()) return bath::draw(activityArt,character,foodArt,game,menu);
    if (menu.inFood())
    {
        if (menu.phase()!=FoodPhase::Menu) background(room);
        food::draw(foodArt,character,game,menu);
        return;
    }
    if (menu.inside())
    {
        room.clear(cream);
        naming::pill(room,13,16,102,22,0x1A756B);
        naming::text(room,64,23,titles[int(menu.selected())],cream,true);
        naming::pill(room,45,57,38,38,yellow);
        room.sprite(icon(menu.selected()),53,65);
        naming::pill(room,5,121,118,22,0x1A756B);
        naming::text(room,64,128,"Hold OK to go back",cream);
        if (menu.held()) room.fill(14,145,100*menu.held()/Menu::holdMs,3,0x29BDAE);
        return;
    }
    livingRoom(room,character,foodArt,game,menu.idle());
    meters(room,game.profile.needs);
    clockFace(room,time);
    for (int i=0;i<4;++i)
    {
        int x=5+i*30;
        Activity item=Activity(menu.page()*4+i);
        naming::pill(room,x,126,28,27,ink);
        naming::pill(room,x+1,127,26,24,item==menu.selected()?yellow:cream);
        room.sprite(icon(item),x+3,128);
    }
    for (int i=0;i<2;++i)
    {
        int x=60+i*8;
        unsigned color=i==menu.page()?ink:0xC27741;
        room.fill(x-2,156,4,2,color);
        room.fill(x-1,155,2,4,color);
    }
}
}
