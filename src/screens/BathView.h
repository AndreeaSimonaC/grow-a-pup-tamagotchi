#pragma once
#include "BathMotion.h"
#include "FoodView.h"

namespace bath
{
constexpr SpriteRegion tools[]={{103,0,16,24},{122,0,24,24},{149,3,22,18}};
constexpr SpriteRegion drop{117,27,6,9}, bubble{104,27,11,11}, foam{137,27,28,15}, shine{125,26,11,11};

template<class Canvas>
void bathroom(Canvas& c,bool towel)
{
    c.clear(0xFFEACD);
    for (int y=0;y<96;y+=16)
        for (int x=0;x<128;x+=16)
        {
            c.fill(x,y,15,15,(x+y)%32?0xACE4DC:0xBCECE4);
            c.fill(x,y,15,1,0xDBFAEE);
            c.fill(x,y+14,15,1,0x92D2CD);
        }
    c.fill(0,95,128,65,0xFFD59C);
    for (int y=95;y<160;y+=14)
    {
        c.fill(0,y,128,1,0xE69969);
        c.fill(0,y+1,128,1,0xFFE7BA);
        for (int x=y%3*15;x<128;x+=54) c.fill(x,y,1,14,0xEFAE77);
    }
    c.sprite({110,68,35,19},1,15);
    if (towel) c.sprite(tools[2],102,17);
    c.sprite({0,61,108,22},10,99);
}

template<class Canvas>
void coat(Canvas& c,const Motion& m,const pup::Rig& rig,int t)
{
    if (m.wet)
    {
        rig.head.draw(c,{150,67,12,7},17,-16);
        rig.head.draw(c,drop,-22,-19+(t/120)%5);
        if (t%1100<720) rig.head.draw(c,drop,21,-12+(t%1100)/70);
        rig.body.draw(c,drop,10,9);
    }
    if (m.fluff)
    {
        rig.body.child(-14,12,-65).draw(c,{150,79,13,8},-6,-4);
        rig.body.child(15,13,65).draw(c,{150,79,13,8},-6,-4);
        if (t%870<520) c.sprite(shine,23,68-t%870/65);
        if (t%1130>530) c.sprite(shine,93,76-t%1130/80);
    }
    if (m.shake>=0 && m.shake<1200)
        for (int i=0;i<12;++i)
        {
            int age=m.shake-(i/2)*113;
            if (age<0 || age>570) continue;
            int side=i%2?1:-1;
            int x=64+side*(21+age/16);
            int y=54+(i*19)%37-age/9+age*age/4800;
            c.rotated(drop,x-3,y-4,x,y,side*(36+age/6));
        }
}

template<class Canvas>
void wash(Canvas& c,const Motion& m,const pup::Rig& rig,int t)
{
    if (t<1900) rig.body.draw(c,{168,66,9,8},-16,6);
    if (t<1430)
    {
        int x=ease(t,{{0,148},{700,85},{1140,79},{1430,148}});
        c.rotated(tools[0],x-8,6,x,18,-125);
        if (t>650 && t<1230) c.sprite(drop,x-13,19+t%220/20);
    }
    if (t>=1150 && t<2860)
    {
        int x=ease(t,{{1150,5},{1530,-16},{1850,12},{2240,-15},{2590,14},{2860,2}});
        rig.head.draw(c,foam,x-14,-40);
        rig.body.draw(c,foam,-16-x/2,4);
    }
    if (m.foam>=1) rig.head.draw(c,foam,-10,-42);
    if (m.foam>=2) rig.body.draw(c,foam,8,6);
    if (m.foam>=3) rig.head.draw(c,foam,-29,-39);
    if (m.foam>=4) rig.body.draw(c,foam,-31,5);
    if (m.foam>=5) rig.head.draw(c,foam,5,-36);
    if (t>2680 && t<3970)
    {
        int x=ease(t,{{2680,142},{3000,91},{3450,54},{3690,73},{3970,145}});
        c.rotated({107,44,37,14},x-13,6,x,13,-24);
        for (int i=0;i<5;++i)
            for (int j=0;j<3;++j)
            {
                int h=(t/5+7*i)%17+17*j;
                int dx=x-7+5*i-h/2;
                if (h>21 && dx>46 && dx<82) continue;
                c.rotated({176,0,4,12},dx,16+h,dx+2,22+h,26);
            }
    }
    if (t>530 && t<3900)
        for (int i=0;i<6;++i)
            c.sprite(bubble,(i%2?91:7)+(i*7)%21,87-(t/28+i*26)%70);
}

template<class Canvas>
void groom(Canvas& c,const home::Menu& menu,const pup::Rig& rig,int t)
{
    if (menu.refused())
    {
        int y=ease(t,{{0,17},{360,60},{1350,60},{1790,17}});
        c.sprite(tools[2],102-(y-17)/5,y);
        return;
    }
    const bool brush=menu.bathAction()==BathAction::Brush;
    // The brush pad is above and right of its handle. Stroke coordinates
    // describe the pad centre, or the centre of the towel.
    if (brush && t<3420)
    {
        int x=ease(t,{{0,57},{450,32},{710,17},{1110,19},{1510,-16},{1910,-18},
                      {2170,-6},{2600,5},{2810,16},{3170,17},{3420,80}});
        int y=ease(t,{{0,-31},{450,-13},{710,-2},{1110,18},{1510,0},{1910,17},
                      {2170,7},{2600,19},{2810,2},{3170,20},{3420,25}});
        int angle=ease(t,{{0,-75},{1100,-60},{1510,15},{2050,6},{2520,-50},{3100,-81}});
        rig.body.child(x,y,angle).draw(c,tools[1],-15,-8);
    }
    else if (!brush && t<2640)
    {
        int x=ease(t,{{0,50},{450,6},{730,-15},{1050,15},{1350,-9},{1620,-18},
                      {1940,-12},{2190,17},{2440,16},{2640,50}});
        int y=ease(t,{{0,-53},{450,-31},{730,-29},{1050,-27},{1350,-30},{1620,3},
                      {1940,16},{2190,1},{2440,15},{2640,-53}});
        auto joint=t<1350?rig.head:rig.body;
        joint.child(x,y,ease(t,{{0,0},{730,-20},{1050,18},{1620,-23},{2190,19},{2640,0}})).draw(c,tools[2],-11,-9);
    }
}

template<class Canvas>
void draw(Canvas& c, Canvas& puppy, Canvas& faces, const Adoption& game, const home::Menu& menu)
{
    const int t=menu.elapsed();
    const auto m=sample(menu,game.profile.needs,game.puppy.eyeFrame());
    const auto rig=m.rig();
    const bool playing=menu.phase()==Phase::Animation;
    bathroom(c,!playing || menu.bathAction()!=BathAction::Dry || (!menu.refused() && t>=2640));
    if (m.tub)
    {
        c.sprite({0,34,100,15},14,74);
        c.sprite({0,50,92,10},18,playing?ease(t,{{0,83},{650,77}}):78);
    }
    else puppy.sprite({56,100,60,6},34,106);
    food::drawPose(faces,puppy,game,m.pose,rig);
    coat(c,m,rig,t);
    if (playing)
    {
        if (m.tub) wash(c,m,rig,t);
        else groom(c,menu,rig,t);
    }
    if (m.tub)
    {
        c.sprite({0,0,100,33},14,86);
        c.sprite(foam,15,76);
        c.sprite(foam,84,76);
        c.sprite({144,44,21,17},18,68+(t/480)%2);
    }
    if (menu.phase()==Phase::Menu)
    {
        naming::pill(c,37,3,54,21,food::brown);
        naming::pill(c,38,4,52,19,food::cream);
        naming::text(c,64,7,"BATH",food::brown,false,2);
        for (int i=0;i<3;++i)
        {
            int x=4+i*41;
            naming::pill(c,x,120,38,39,food::brown);
            naming::pill(c,x+1,121,36,36,i==int(menu.bathAction())?food::yellow:food::cream);
            c.sprite(tools[i],x+19-tools[i].width/2,134-tools[i].height/2);
            naming::text(c,x+19,148,home::treatments[i].label,food::brown);
        }
        if (menu.held()) c.fill(14,117,100*menu.held()/home::Menu::holdMs,2,0x1A756B);
    }
    else if (playing)
    {
        naming::pill(c,13,129,102,19,food::cream);
        naming::text(c,64,135,menu.refused()?"Already dry!":menu.treatment().label,food::brown,true);
    }
    else
    {
        food::hearts(faces,t);
        naming::pill(c,7,3,114,19,food::cream);
        naming::text(c,64,9,menu.treatment().message,food::brown,true);
        food::button(c,37,"OK",true);
    }
}
}
