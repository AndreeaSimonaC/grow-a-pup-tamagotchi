#pragma once
#include "VetMotion.h"
#include "FoodView.h"

namespace vet
{
constexpr SpriteRegion icons[]={{0,0,24,24},{24,0,24,24},{48,0,24,24},{72,0,23,24}};
constexpr SpriteRegion patch{150,25,13,9}, heart{112,89,18,14};

template<class Canvas>
void clinic(Canvas& c,bool bed)
{
    c.clear(0xBCECDF);
    for(int x=0;x<128;x+=22)
    {
        c.fill(x,0,1,86,0xA7DDCE);
        c.fill(x+1,0,1,86,0xD5F6E5);
    }
    c.fill(0,0,128,4,0xFFF0CA);
    c.fill(0,68,128,92,0xFFE2B8);
    c.fill(0,68,128,3,0xECAF7A);
    c.fill(0,71,128,2,0xFFF3D4);
    for (int x=4;x<128;x+=24) c.fill(x,73,1,22,0xF5CCA1);
    c.sprite({68,26,24,24},5,9);
    c.sprite({32,28,32,22},95,14);
    c.sprite({1,26,28,24},2,45);
    if (bed) c.sprite({0,73,108,30},10,81);
    else c.sprite({0,52,108,21},10,92);
}

template<class Canvas>
void body(Canvas& puppy,const Motion& m,const pup::Rig& r)
{
    const int wag=CustomizeScreen::wagFrame(m.p.wag);
    r.drawTail(puppy,wag);
    r.body.draw(puppy,{0,38,64,22},-32,0);
    if (!m.lift) r.paws.draw(puppy,{0,59,64,13},0,0);
    else
    {
        r.paws.draw(puppy,{0,59,19,13},0,0);
        r.paws.draw(puppy,{32,59,32,13},32,0);
        r.paws.draw(puppy,{19,65,4,4},19,6);
        m.paw(r).draw(puppy,{19,55,13,16},-6,-10);
    }
}

template<class Canvas>
void instruments(Canvas& c,const home::Menu& menu,const Motion& m,const pup::Rig& r)
{
    int t=menu.elapsed();
    if (menu.refused())
    {
        c.sprite(icons[int(menu.vetAction())],96,51);
        return;
    }
    switch(menu.vetAction())
    {
    case Action::Checkup:
        if (t<1610)
        {
            int dx=ease(t,{{0,-75},{630,-6},{1360,-6},{1610,-78}});
            r.neck.child(dx,12,12).draw(c,icons[0],-19,-11);
        }
        else if (t<3390)
        {
            // Arc over the crown between ears, with a pause on each ear.
            int x=ease(t,{{1610,-70},{1870,-22},{2180,-22},{2550,22},{3010,22},{3390,78}});
            int y=ease(t,{{1610,-33},{1870,-29},{2180,-29},{2350,-48},{2550,-18},{3010,-18},{3390,-26}});
            int angle=ease(t,{{2180,189},{2550,345}});
            r.head.child(x,y,angle).draw(c,{95,3,19,11},-5,-5);
        }
        else if (t<4400)
        {
            int x=ease(t,{{3390,75},{3690,15},{4130,15},{4400,75}});
            r.head.child(x,-12,16).draw(c,{118,6,25,6},-2,-3);
        }
        break;
    case Action::Medicine:
        if (t<2600)
        {
            int x=ease(t,{{0,136},{530,94},{2090,94},{2600,136}});
            c.sprite(icons[1],x,72);
        }
        if (t>=710 && t<2320)
        {
            int x=ease(t,{{710,79},{1230,20},{1590,2},{1790,2},{2320,79}});
            int angle=ease(t,{{710,20},{1500,0},{1750,-19},{2110,14}});
            r.head.child(x,0,angle).draw(c,{97,t<1740?23:34,30,9},-7,-4);
        }
        break;
    case Action::Treatment:
    {
        auto paw=m.paw(r);
        if (t<1780) paw.draw(c,{166,25,6,5},-3,-3);
        if (t>1030 && t<2250)
        {
            int x=ease(t,{{1030,-60},{1480,-2},{1650,2},{1840,-2},{1990,1},{2250,-60}});
            paw.child(x,0,x/2).draw(c,{130,23,17,17},-8,-8);
        }
        if (t>=2290)
        {
            // Unroll from the inner edge across the pad, already in contact.
            int width=ease(t,{{2290,0},{2740,patch.width}});
            if(width) paw.draw(c,{patch.x+patch.width-width,patch.y,width,patch.height},7-width,-4);
        }
        break;
    }
    case Action::Recovery:
        if (t>1900 && t<4880)
            c.sprite(heart,77,43-((t-1900)%1490)/80);
        break;
    }
}

template<class Canvas>
void restDetails(Canvas& c,Canvas& puppy,const Motion& m,const pup::Rig& r,pup::Accessory item)
{
    const int x=100*(m.frame%3), y=104+76*(m.frame/3);
    r.eyes(puppy,m.p.eyes);
    if (item==pup::Accessory::Cap) r.wear(puppy,item);
    else
    {
        const auto& mount=pup::mounts[int(item)];
        const SpriteRegion bib{x+66,y+22*int(item),mount.region.width,mount.region.height};
        m.restAnchor(r,item).draw(c,bib,-mount.pivotX,-mount.pivotY);
    }
}

template<class Canvas>
void restingPuppy(Canvas& c,Canvas& puppy,const Motion& m,const pup::Rig& r,pup::Accessory item)
{
    const int x=100*(m.frame%3), y=104+76*(m.frame/3);
    r.drawTail(puppy,CustomizeScreen::wagFrame(m.p.wag));
    r.root.draw(c,{x,y,66,76},-1,0);
    restDetails(c,puppy,m,r,item);
}

template<class Canvas>
void patient(Canvas& c,Canvas& puppy,Canvas& faces,const Motion& m,const pup::Rig& r,pup::Accessory item)
{
    if (m.bed) restingPuppy(c,puppy,m,r,item);
    else
    {
        if(m.posture)
        {
            const auto& pose=treatmentPoses[m.posture];
            r.drawTail(puppy,CustomizeScreen::wagFrame(m.p.wag));
            r.root.draw(c,{pose.x,pose.y,48,34},8,38);
        }
        else body(puppy,m,r);
        if (item!=pup::Accessory::Cap) r.wear(puppy,item);
        if (m.p.perk) r.head.draw(faces,{0,153,64,49},-32,-43);
        else r.head.draw(faces,{0,86,64,44},-32,-38);
        r.eyes(puppy,m.p.eyes);
        if (item==pup::Accessory::Cap) r.wear(puppy,item);
    }
    if (m.p.mouth==food::Mouth::Closed) r.head.draw(faces,{66,86,22,18},-11,-12);
    if (m.p.mouth==food::Mouth::Bite) r.head.draw(faces,{0,134,26,18},-13,-12);
    if (m.p.mouth==food::Mouth::Lip) r.head.draw(faces,{26,134,26,18},-13,-12);
}

template<class Canvas>
void draw(Canvas& c,Canvas& puppy,Canvas& faces,const Adoption& game,const home::Menu& menu)
{
    const int t=menu.elapsed();
    const auto m=sample(menu,game.puppy.eyeFrame());
    const auto r=m.rig();
    const auto item=game.profile.accessory;
    clinic(c,m.bed);
    patient(c,puppy,faces,m,r,item);
    int choice=int(menu.vetAction());
    if (menu.phase()==home::Phase::Menu)
    {
        naming::text(c,64,8,"VET",0x195950,true,2);
        naming::text(c,64,115,labels[choice],food::brown,true);
        for(int i=0;i<4;++i)
        {
            int x=4+31*i;
            naming::pill(c,x,126,27,30,i==choice?0xE99839:0xEDBC89);
            naming::pill(c,x,126,27,28,i==choice?food::yellow:food::cream);
            c.sprite(icons[i],x+1,128);
        }
        if (menu.held()) c.fill(14,157,100*menu.held()/home::Menu::holdMs,2,0x1A756B);
    }
    else if (menu.phase()==home::Phase::Animation)
    {
        instruments(c,menu,m,r);
        naming::text(c,64,130,menu.refused()?menu.care().message:labels[choice],food::brown,!menu.refused());
    }
    else
    {
        if (menu.vetAction()==Action::Treatment) m.paw(r).draw(c,patch,-6,-4);
        food::hearts(faces,t);
        naming::text(c,64,117,menu.care().message,food::brown,true);
        food::button(c,37,"OK",true);
    }
}
}
