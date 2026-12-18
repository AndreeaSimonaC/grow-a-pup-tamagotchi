#pragma once
#include "WalkMotion.h"
#include "Ambience.h"
#include "FoodView.h"

namespace walk
{
constexpr SpriteRegion oak{0,200,64,80}, pine{64,200,47,80}, bush{112,200,50,31};
constexpr SpriteRegion cloud{112,234,36,18}, sun{115,255,24,24}, flower{164,200,17,22};
constexpr SpriteRegion leaf{222,200,15,16}, mushroom{238,200,17,18}, shell{258,202,18,12};
constexpr SpriteRegion print{278,202,12,8};

template<class Canvas>
void menuView(Canvas& c, Canvas& puppy, const home::Menu& menu)
{
    c.clear(0x82E0C8);
    naming::pill(c,15,9,98,24,0x459F8D);
    naming::pill(c,15,7,98,23,food::cream);
    naming::text(c,64,11,"WALK",food::brown,true,2);
    for (int i=0;i<3;++i)
    {
        int y=38+i*35;
        bool active=int(menu.outing().place)==i;
        naming::pill(c,5,y,118,32,food::brown);
        naming::pill(c,6,y+1,116,30,active?0xEAA238:0xE8C597);
        naming::pill(c,6,y+1,116,27,active?food::yellow:food::cream);
        c.sprite({36*i,284,36,28},10,y+1);
        naming::text(c,83,y+8,trips[i].title,food::brown,false,2);
    }
    puppy.sprite({184,72,16,16},10,142);
    puppy.sprite({184,72,16,16},102,142);
    if (menu.held()) c.fill(30,149,68*menu.held()/home::Menu::holdMs,3,0x1A756B);
}

template<class Canvas>
void shore(Canvas& c,int t,int scroll,int wave)
{
    c.fill(0,55,128,45,0x29B4D3);
    c.fill(0,68,128,28,0x56DAD8);
    c.fill(0,83,128,77,0xFFDE91);
    for (int row=0;row<3;++row)
        for (int x=-30+(t/115+row*13)%31;x<128;x+=31)
            c.fill(x,58+row*8,6+row*2,1,0xC4FBF9);
    constexpr int ripple[]={0,1,2,2,1,0,-1,-1};
    for(int x=0;x<128;x+=2)
    {
        int y=83+ripple[((x+scroll)/4+t/130)%8]+wave*std::clamp(x-53,0,45)/45;
        c.fill(x,78,2,y-78,0x8DE8E1);
        c.fill(x,y,2,3,0xFFFBE4);
        c.fill(x,y+3,2,2,0xF5BD72);
    }
    for(int x=-(scroll%48);x<128;x+=48)
    {
        c.fill(x,107,4,2,0xEFB86D);
        c.fill(x+21,128,3,1,0xEBA85D);
        c.sprite(shell,x+18,143);
    }
}

template<class Canvas>
void trail(Canvas& c,int scroll,bool woods)
{
    const unsigned grass=woods?0x75B452:0xA5DA46;
    c.fill(0,72,128,88,grass);
    for (int x=-48-(scroll/5)%45;x<128;x+=45) c.sprite(bush,x,49);
    for (int x=-68-(scroll/2)%118;x<128;x+=118)
    {
        if (woods)
        {
            c.sprite(pine,x+35,-3);
            c.sprite(pine,x+68,5);
            c.sprite(pine,x,9);
        }
        else c.sprite(oak,x,5);
        c.sprite(bush,x+10,62);
        if (!woods) c.sprite({165,238,44,23},x+68,68);
    }
    constexpr int curve[]={0,1,3,5,7,8,8,7,5,3,1,0};
    for (int x=0;x<128;x+=2)
    {
        int y=98+curve[((x+scroll)/8)%12]*(woods?2:1);
        c.fill(x,y,2,31,woods?0xDB985C:0xE9A465);
        c.fill(x,y+2,2,27,woods?0xF4C37F:0xFFCF91);
    }
    for(int x=-80-scroll%80;x<128;x+=80)
    {
        c.sprite(woods?mushroom:flower,x+14,81);
        c.fill(x+36,116,4,1,0xDD9559);
        c.fill(x+57,124,3,2,0xE6A15D);
        c.sprite(woods?leaf:flower,x+7,138);
        c.sprite(bush,x+38,143);
        if(woods) c.sprite(mushroom,x+53,134);
    }
}

template<class Canvas>
void landscape(Canvas& c, Place place,int t,const Motion& m,bool night=false)
{
    c.clear(place==Place::Forest?0xB3EAC5:0x66D9FA);
    if(!night) c.sprite(sun,93,9);
    for (int x=-45-((t/220+m.scroll/7)%99);x<128;x+=99)
    {
        c.sprite(cloud,x,27);
        c.sprite(cloud,x+49,10);
    }
    if (place==Place::Beach) shore(c,t,m.scroll,m.wave);
    else trail(c,m.scroll,place==Place::Forest);
}

template<class Canvas>
void character(Canvas& c,Canvas& puppy,Canvas& faces,const Adoption& game,const Motion& m)
{
    const auto r=m.rig();
    const auto item=game.profile.accessory;
    const bool left=m.facing==Facing::Left;
    c.sprite({272,m.wag*26,28,26},int(r.tail.x),int(r.tail.y),left);
    c.sprite(m.sprite(),int(r.root.x),int(r.root.y),left);
    if (item!=pup::Accessory::Cap) r.wear(puppy,item);
    if (m.ear==3) r.head.draw(faces,{0,153,64,49},-32,-43);
    else if (m.ear) r.head.draw(c,{164+64*(m.ear-1),263,64,48},-32,-42);
    else r.head.draw(faces,{0,86,64,44},-32,-38);
    r.eyes(puppy,m.face.eyes);
    if (item==pup::Accessory::Cap) r.wear(puppy,item);
    if (m.face.mouth==food::Mouth::Closed) r.head.draw(faces,{66,86,22,18},-11,-12);
}

template<class Canvas>
void explore(Canvas& c, Canvas& puppy, Canvas& faces,const Adoption& game,const home::Menu& menu)
{
    const auto& trip=menu.outing();
    int t=menu.elapsed();
    auto m=sample(menu,game.puppy.eyeFrame());
    const auto& world=game.profile.needs.history;
    landscape(c,trip.place,t,m,world.origin!=life::day && world.light()==life::Period::Night);
    life::ambience(c,world,t,true);
    if (trip.place==Place::Beach)
        for (auto mark:trip.tracks)
        {
            if (!mark.direction) continue;
            const int x=mark.x-m.scroll;
            if (x<-6 || x>133) continue;
            c.sprite({mark.direction>0?220:232,mark.far?250:239,11,11},
                     x-5,mark.far?109:114);
        }
    puppy.sprite({56,100,60,6},m.x+9,115);
    // Let the muzzle overlap flowers, mushrooms and shells.
    if (trip.place==Place::Park) c.sprite(flower,216-m.scroll,98);
    if (trip.place==Place::Beach) c.sprite(shell,159-m.scroll,103);
    if (trip.place==Place::Forest) c.sprite(mushroom,143-m.scroll,100);
    character(c,puppy,faces,game,m);
    switch(trip.place)
    {
    case Place::Park:
    {
        int x=ease(t,{{1550,136},{3100,89},{3710,98},{4300,91},{5340,105},{6210,140}});
        int y=ease(t,{{1550,21},{3100,48},{3530,30},{4330,52},{5270,29},{6210,49}});
        c.sprite({182+20*(t/110%2),200,20,16},x,y);
        break;
    }
    case Place::Beach:
        break;
    case Place::Forest:
    {
        int x=ease(t,{{4290,104},{5050,85},{5500,99},{6060,72},{6450,96},{6920,89}});
        int y=ease(t,{{4290,-16},{5180,32},{6060,100},{6480,76},{7140,112}});
        int spin=ease(t,{{4290,10},{5180,144},{6060,250},{6600,390},{7140,480}});
        if(t>6000) x+=88-m.scroll;
        c.rotated(leaf,x,y,x+7,y+8,spin);
        break;
    }
    }
    if (m.face.hearts || (m.reacting && !m.sniff)) food::hearts(faces,t);
    naming::pill(c,4,4,52,15,food::cream);
    naming::text(c,30,8,trip.trip().title,food::brown,true);
    auto prompt=prompts[int(trip.reaction?trip.gesture:trip.context(t))];
    naming::pill(c,31,138,66,16,food::cream);
    naming::text(c,64,142,prompt,food::brown);
}

template<class Canvas>
void draw(Canvas& c,Canvas& puppy,Canvas& faces,const Adoption& game,const home::Menu& menu)
{
    if (menu.phase()==home::Phase::Menu) return menuView(c,puppy,menu);
    if (menu.phase()==home::Phase::Animation && !menu.refused())
        return explore(c,puppy,faces,game,menu);
    int t=menu.elapsed();
    const auto& world=game.profile.needs.history;
    landscape(c,menu.outing().place,t,{},world.origin!=life::day && world.light()==life::Period::Night);
    life::ambience(c,world,t,true);
    food::Pose p;
    p.eyes=game.puppy.eyeFrame();
    p.wag=t*2;
    if(menu.refused())
    {
        p.down=ease(t,{{0,0},{730,6},{1620,6},{2080,0}});
        p.eyes=t<460 || t>1660?1:2;
        p.tilt=ease(t,{{0,0},{780,9},{1560,9},{2100,0}});
    }
    auto r=pup::Rig::seated({31,43},0,p.down,p.tilt);
    food::drawPose(faces,puppy,game,p,r);
    if(menu.refused())
    {
        if(t>520 && t<1230) r.head.draw(faces,{0,134,26,18},-13,-12);
        else r.head.draw(faces,{66,86,22,18},-11,-12);
    }
    else food::hearts(faces,t);
    naming::pill(c,4,5,120,19,food::cream);
    naming::text(c,64,11,menu.refused()?(menu.thirsty()?"Water first!":"Too sleepy!"):menu.outing().trip().message,food::brown,true);
    if(!menu.refused()) food::button(c,37,"OK",true);
}
}
