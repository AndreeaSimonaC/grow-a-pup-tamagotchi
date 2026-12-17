#pragma once
#include "HomeState.h"
#include "PuppyMotion.h"
#include <cmath>
#include <initializer_list>

namespace food
{
struct Key { int ms, value; };

inline int ease(int t, std::initializer_list<Key> keys)
{
    Key prev = *keys.begin();
    if (t <= prev.ms) return prev.value;
    for (Key k : keys)
    {
        if (t < k.ms)
        {
            float u = float(t-prev.ms)/(k.ms-prev.ms);
            return int(std::lround(prev.value+(k.value-prev.value)*u*u*(3-2*u)));
        }
        prev = k;
    }
    return prev.value;
}

enum class Mouth { Smile, Closed, Bite, Lip, Nose };
struct Pose
{
    int x=0, down=0, tilt=0, bounce=0, wag=0, eyes=0;
    int pieces=9, tongue=0, ripple=0;
    bool perk=false, hearts=false;
    Mouth mouth=Mouth::Smile;
};

inline void finish(Pose& p, int t)
{
    p.hearts=t>=250;
    if (t<0) return;
    if (t<110) p.mouth=Mouth::Lip;
    else if (t<270) p.mouth=Mouth::Nose;
    else if (t<350) p.mouth=Mouth::Lip;
    if (t>=70 && t<310) p.eyes=2;
    p.tilt=ease(t,{{0,0},{170,-6},{380,4},{620,0}});
    p.wag=t*2;
}

inline Pose sample(const home::Menu& menu, int blink)
{
    const int t=menu.elapsed();
    Pose p;
    p.eyes=blink;
    p.wag=t;
    if (menu.refused())
    {
        p.down=ease(t,{{0,0},{320,6},{620,6},{820,0}});
        p.x=ease(t,{{620,0},{890,-7},{1190,7},{1480,-7},{1770,6},{2090,0}});
        p.tilt=ease(t,{{0,0},{300,5},{650,5},{940,-12},{1220,11},{1510,-11},{1800,9},{2150,0}});
        if (t>430 && t<1940) p.mouth=Mouth::Closed;
        if (t>760 && t<1770) p.eyes=2;
        p.wag=t<1900 ? 0 : t-1900;
        return p;
    }
    if (menu.foodItem()==home::FoodItem::Treat)
    {
        p.perk=t>=190 && t<1120;
        p.tilt=ease(t,{{0,0},{240,10},{460,0},{760,-6},{1020,0},{1440,5},{1870,-4},{2150,0}});
        p.bounce=pup::spring(t-110,6);
        p.wag=(t*2)%2160;
        if (t>=900 && t<2100)
        {
            int chew=(t-900)%300;
            p.mouth=chew<130 ? Mouth::Bite : Mouth::Closed;
            p.down=ease(chew,{{0,0},{125,3},{300,0}});
            if (t>1470 && t<1720) p.eyes=2;
        }
        finish(p,t-2220);
        return p;
    }
    if (menu.foodItem()==home::FoodItem::Kibble)
    {
        p.down=ease(t,{{0,0},{230,3},{390,2},{800,19},{930,18},{1180,9},{1390,11},
                       {1640,20},{1770,18},{2040,3},{2320,3},{2670,19},{2820,18},{3260,0}});
        p.x=ease(t,{{0,0},{530,-3},{850,-2},{1270,0},{1650,3},{2090,0},{2650,-1},{3230,0}});
        p.tilt=ease(t,{{0,0},{250,-9},{820,-3},{1260,6},{1660,3},{2130,-7},{2700,1},{3190,0}});
        for (int bite : {820,1660,2690})
        {
            int dt=t-bite;
            if (dt>=0) p.pieces-=3;
            if (dt>=-110 && dt<100) p.eyes=2;
            if (dt>=-180 && dt<510)
                p.mouth=dt<0 || (dt>130 && dt<260) || (dt>350 && dt<435) ? Mouth::Bite : Mouth::Closed;
        }
        finish(p,t-3320);
        return p;
    }

    // Two groups of laps with a swallow and a glance up between them.
    p.down=ease(t,{{0,0},{260,3},{420,3},{760,16},{1480,16},{1740,8},{1950,8},
                   {2150,16},{2730,16},{3090,0}});
    p.tilt=ease(t,{{0,0},{245,7},{730,0},{1490,0},{1810,-6},{2120,0}});
    p.wag=t/2;
    if (t>480 && t<3090) p.mouth=Mouth::Closed;
    for (int lap : {720,990,1290,2110,2350,2610})
    {
        int dt=t-lap;
        if (dt<0 || dt>=240) continue;
        p.tongue=ease(dt,{{0,0},{95,3},{140,3},{230,0}});
        p.down+=ease(dt,{{0,0},{110,2},{240,0}});
        p.ripple=dt<90 ? 0 : dt<155 ? 1 : 2;
    }
    if ((t>940 && t<1260) || (t>2390 && t<2650)) p.eyes=2;
    finish(p,t-3120);
    return p;
}
}
