#pragma once
#include "NameView.h"
#include "FoodMotion.h"

namespace food
{
template<class Canvas>
void menuView(Canvas& art, Canvas& decorations, const home::Menu& menu)
{
    constexpr SpriteRegion icons[] = {{0,32,27,21},{32,32,28,24},{60,32,19,24}};
    constexpr std::string_view labels[] = {"Kibble","Treat","Water"};
    constexpr unsigned ink=0x47291D;
    art.clear(0xFFF2D6);
    art.sprite({0,0,108,32},10,4);
    for (int i=0; i<3; ++i)
    {
        const bool selected = i == int(menu.foodItem());
        const int offset = selected && menu.held() > 0 ? 2 : 0;
        const int y = 39 + i*34 + offset;
        naming::pill(art,6,y,116,31-offset,ink);
        naming::pill(art,8,y+2,112,27-offset,selected ? 0xEE962F : 0xE5C49B);
        naming::pill(art,8,y+2,112,25,selected ? 0xFFCA50 : 0xFFF9E9);
        art.sprite(icons[i],26-icons[i].width/2,y+15-icons[i].height/2);
        naming::text(art,81,y+8,labels[i],ink,false,2);
    }
    decorations.sprite({184,72,16,16},11,141);
    decorations.sprite({184,72,16,16},101,141);
    if (menu.held()) art.fill(34,150,60*menu.held()/home::Menu::holdMs,3,0x1A756B);
}

using home::FoodItem;
using home::FoodPhase;
inline constexpr unsigned brown=0x47291D, cream=0xFFF2D6, yellow=0xFFCA50;

template<class Canvas>
void button(Canvas& c, int x, std::string_view label, bool active)
{
    naming::pill(c,x,132,54,24,brown);
    naming::pill(c,x+2,134,50,19,active ? yellow : cream);
    naming::text(c,x+27,137,label,brown,false,2);
}

template<class Canvas>
void hearts(Canvas& art, unsigned ms)
{
    int rise = (ms/120)%5;
    art.sprite({92,56,14,12},94,46-rise);
    art.sprite({108,56,9,8},107,39-rise);
    art.sprite({108,56,9,8},20,56-rise);
}

inline pup::Rig rigFor(const Pose& p)
{
    return pup::Rig::seatedReaction(44,p.bounce,p.x,p.down,p.tilt);
}

// Shared split puppy atlas for actions with independent head and shoulder motion.
template<class Canvas>
void drawPose(Canvas& art, Canvas& puppy, const Adoption& game, const Pose& p, const pup::Rig& rig)
{
    const auto item=game.profile.accessory;
    const bool cap=item==pup::Accessory::Cap;
    rig.drawTail(puppy,CustomizeScreen::wagFrame(p.wag));
    rig.body.draw(puppy,{0,38,64,22},-32,0);
    rig.paws.draw(puppy,{0,59,64,13},0,0);
    if (!cap) rig.wear(puppy,item);

    if (p.perk) rig.head.draw(art,{0,153,64,49},-32,-43);
    else rig.head.draw(art,{0,86,64,44},-32,-38);
    rig.eyes(puppy,p.eyes);
    if (cap) rig.wear(puppy,item);
}

template<class Canvas>
void action(Canvas& art, Canvas& puppy, const Adoption& game, const home::Menu& menu)
{
    const int t=menu.elapsed();
    const Pose p=sample(menu,game.puppy.eyeFrame());
    const auto rig=rigFor(p);
    puppy.sprite({56,100,60,6},34,109);
    drawPose(art,puppy,game,p,rig);
    const bool treat=menu.foodItem()==FoodItem::Treat;
    const bool water=menu.foodItem()==FoodItem::Water;
    const int bowl=water ? 46 : 0;
    // Keep the front of the dish separate so the muzzle can reach inside.
    if (!treat)
    {
        if (water || p.pieces==9) art.sprite({bowl,56,46,27},41,97);
        else
        {
            art.sprite({80,150,46,27},41,97);
            constexpr int xs[]={53,62,70,57,66,74};
            for (int i=0;i<p.pieces;++i) art.sprite({80,134,6,6},xs[i],i<3?102:100);
        }
        if (p.ripple==1) art.sprite({80,142,14,4},56,103);
        if (p.ripple==2) art.sprite({96,142,24,6},51,102);
    }
    switch (p.mouth)
    {
    case Mouth::Smile: break;
    case Mouth::Closed: rig.head.draw(art,{66,86,22,18},-11,-12); break;
    case Mouth::Bite: rig.head.draw(art,{0,134,26,18},-13,-12); break;
    case Mouth::Lip: rig.head.draw(art,{26,134,26,18},-13,-12); break;
    case Mouth::Nose: rig.head.draw(art,{52,134,26,18},-13,-12); break;
    }
    if (p.tongue)
    {
        constexpr SpriteRegion tongues[]={{116,86,10,5},{106,86,10,8},{90,86,10,12}};
        rig.head.draw(art,tongues[p.tongue-1],-5,-3);
    }
    if (!treat)
    {
        if (!water && p.pieces<9) art.sprite({80,163,46,14},41,110);
        else art.sprite({bowl,69,46,14},41,110);
    }
    else if (menu.refused() || t<1700)
    {
        const int approach=menu.refused()?100:ease(t,{{0,100},{320,100},{610,45},{910,0}});
        SpriteRegion bone=menu.refused() || t<1030 ? SpriteRegion{32,32,28,24} :
            t<1340 ? SpriteRegion{66,106,19,16} : SpriteRegion{87,106,10,9};
        int x=63+approach*29/100;
        int y=menu.refused()?105:int(rig.head.y)+1+approach*22/100;
        art.rotated(bone,x-bone.width/2,y-bone.height/2,x,y,approach/5);
    }
    if (p.hearts) hearts(art,t);
    auto label=menu.refused() ? menu.serving().refusal :
        std::string_view(treat ? "Nibble!" : water ? "Sip sip!" : "Munch!");
    int width=std::max(82,12+7*int(label.size()));
    naming::pill(art,64-width/2,135,width,17,cream);
    naming::text(art,64,140,label,brown,true);
}

template<class Canvas>
void draw(Canvas& art, Canvas& puppy, const Adoption& game, const home::Menu& menu)
{
    switch (menu.phase())
    {
    case FoodPhase::Menu: menuView(art,puppy,menu); break;
    case FoodPhase::Animation: action(art,puppy,game,menu); break;
    case FoodPhase::Result:
        game.puppy.drawPuppy(puppy,4);
        if (!menu.refused()) hearts(art,menu.elapsed());
        naming::pill(art,6,107,116,21,cream);
        naming::text(art,64,114,menu.refused()?menu.serving().refusal:menu.serving().message,brown,true);
        button(art,37,"OK",true);
        break;
    }
}
}
