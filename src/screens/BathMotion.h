#pragma once
#include "FoodMotion.h"
#include "PuppyRig.h"

namespace bath
{
using home::BathAction;
using home::Phase;
using food::ease;

struct Motion
{
    food::Pose pose;
    bool tub=false, wet=false, fluff=false;
    int shake=-1, foam=0;
    pup::Rig rig() const
    {
        auto r=pup::Rig::seatedReaction(tub?32:41,pose.bounce,pose.x,pose.down,pose.tilt);
        // Curl the tail up behind the rim, keeping its base below the water.
        if (tub) r.tail=r.tail.child(0,-9);
        return r;
    }
};

inline Motion sample(const home::Menu& menu,const home::Needs& needs,int blink)
{
    const int t=menu.elapsed();
    Motion m;
    auto& p=m.pose;
    p.eyes=blink;
    p.wag=t;
    m.wet=needs.wet;
    m.fluff=needs.groomedMs>0;
    m.tub=menu.phase()==Phase::Menu || menu.bathAction()==BathAction::Wash;
    if (menu.phase()!=Phase::Animation)
    {
        if (menu.phase()==Phase::Result)
        {
            p.bounce=pup::spring(t,2);
            p.perk=t<300;
            p.wag=t*2;
            m.fluff |= !m.wet && t<1300;
        }
        return m;
    }
    if (menu.refused())
    {
        p.tilt=ease(t,{{0,0},{390,12},{690,12},{940,-9},{1190,8},{1550,0}});
        p.x=ease(t,{{0,0},{420,4},{710,4},{950,-5},{1220,4},{1540,0}});
        if (t>800 && t<1250) p.eyes=2;
        return m;
    }
    if (menu.bathAction()==BathAction::Brush)
    {
        p.tilt=ease(t,{{0,0},{360,11},{670,5},{1150,-7},{1550,-3},{2030,7},
                       {2470,2},{2890,-6},{3390,3},{3820,0}});
        p.down=ease(t,{{0,0},{720,1},{1060,4},{1420,0},{1880,3},{2200,0},{2650,4},{2930,0}});
        p.x=ease(t,{{0,0},{990,-3},{1780,3},{2500,0},{3100,-3},{3600,0}});
        p.perk=t<540 || t>3360;
        if ((t>840 && t<1390) || (t>1700 && t<2700)) p.eyes=2;
        p.wag=t<750?0:(t-750)*2;
        m.fluff |= t>1000;
        return m;
    }
    if (menu.bathAction()==BathAction::Wash)
    {
        m.wet |= t>=600;
        m.fluff=false;
        m.foam=ease(t,{{1000,0},{1860,3},{2590,5},{3150,5},{3820,0}});
        p.tilt=ease(t,{{0,0},{540,-8},{950,3},{1520,-6},{1980,7},{2380,-7},{2800,4},{3300,0}});
        p.down=ease(t,{{0,0},{520,4},{910,0},{1510,3},{1850,0},{2200,4},{2500,0},{3350,6},{3940,0}});
        p.perk=(t>500 && t<1130);
        if ((t>1420 && t<1900) || (t>3080 && t<3860)) p.eyes=2;
        m.shake=t-3950;
    }
    else
    {
        p.tilt=ease(t,{{0,0},{490,6},{830,-8},{1180,6},{1630,-7},{2250,7},{2620,0}});
        p.down=ease(t,{{0,0},{510,2},{800,5},{1100,2},{1380,5},{1690,0},{2080,2},{2440,0}});
        if ((t>480 && t<1350) || (t>1880 && t<2390)) p.eyes=2;
        m.shake=t-2650;
        m.wet=m.shake<600;
        m.fluff=m.shake>680;
    }
    if (m.shake>=0)
    {
        int u=m.shake;
        p.x=ease(u,{{0,0},{125,-6},{295,7},{460,-7},{625,5},{795,-3},{950,0}});
        p.tilt=ease(u,{{0,0},{140,-13},{315,14},{480,-12},{640,10},{810,-6},{980,0}});
        p.bounce=u<830?ease(u,{{0,0},{165,-1},{380,0},{555,-2},{810,0}}):pup::spring(u-830,3);
        p.perk=(u>155 && u<375) || (u>515 && u<680) || u>965;
        if (u<840) p.eyes=2;
        p.wag=u*2;
    }
    return m;
}
}
