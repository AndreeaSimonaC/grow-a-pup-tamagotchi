#pragma once
#include "FoodMotion.h"
#include "CustomizeScreen.h"

namespace walk
{
using food::ease;
enum class Facing { Right, Left };
struct Motion
{
    food::Pose face;
    int distance=0, scroll=0, x=0, hop=0, reach=0, frame=0, wag=0;
    int wave=0, sniff=0, ear=0;
    bool reacting=false;
    Facing facing=Facing::Right;
    SpriteRegion sprite() const
    {
        return {68*(frame%4),40*(frame/4)+(frame>=20?112:0),68,40};
    }
    pup::Rig rig() const
    {
        // Cell origin is on the back line, ground at row 39.
        pup::Transform root{float(x),float(80-hop)};
        int bob=frame>=27 && frame<30 ? frame-26 :
                (frame<stride && frame%12>=6 && frame%12<=9);
        // Reflect the body landmarks about the cell centre. The face and
        // clothing stay upright so their asymmetrical markings are preserved.
        const bool left=facing==Facing::Left;
        const int sign=left?-1:1;
        auto body=root.child(left?21:47,5+bob);
        auto neck=body.child(sign*(1+face.x*0.4f),5+face.down*0.48f,sign*face.tilt*0.35f);
        auto head=body.child(sign*(2+face.x),face.down,sign*face.tilt);
        return {root,body,neck,head,body.child(left?26:-54,-11),root.child(left?20:48,34)};
    }
};

inline Motion sample(const home::Menu& menu,int blink)
{
    const auto& trip=menu.outing();
    int t=menu.elapsed();
    Motion m;
    auto& p=m.face;
    p.eyes=blink;
    int d=route(trip.place,t);
    switch(trip.place)
    {
    case Place::Park:
        p.tilt=ease(t,{{2400,0},{3210,12},{3700,12},{4250,0},{6200,0},{6800,8},{7750,0}});
        p.x=ease(t,{{2550,0},{3300,4},{4450,0}});
        m.ear=ease(t,{{2960,0},{3220,3},{4160,3},{4420,0}});
        m.sniff=ease(t,{{6120,0},{6790,22},{7000,19},{7280,22},{7900,0}});
        break;
    case Place::Beach:
        m.wave=ease(t,{{1990,0},{3540,21},{3900,22},{4950,0}});
        p.tilt=ease(t,{{2630,0},{3310,9},{3850,-8},{4500,0},{6080,5},{7170,0}});
        m.ear=ease(t,{{3150,0},{3420,3},{4160,3},{4430,0}});
        m.sniff=ease(t,{{5780,0},{6350,22},{6590,20},{6760,22},{7170,0}});
        if (t>7820 && t<8050) p.eyes=2;
        break;
    case Place::Forest:
        m.sniff=ease(t,{{2960,0},{3500,20},{3780,18},{4030,21},{4600,0}});
        p.tilt=ease(t,{{4250,0},{4800,-8},{5470,12},{6050,3},{6650,-6},{7050,9},{7510,0}});
        p.x=ease(t,{{4350,0},{5380,5},{6300,3},{6770,-4},{7310,0}});
        m.ear=ease(t,{{4500,0},{4780,3},{5330,3},{5600,0}});
        m.reach=ease(t,{{5780,0},{6060,3},{6270,3},{6660,0}});
        break;
    }
    if (trip.reaction)
    {
        const int u=reactionMs-trip.reaction;
        m.reacting=true;
        const int strength=ease(u,{{0,0},{290,100},{490,100},{840,0}});
        if (trip.gesture==Gesture::Paw)
            m.reach=std::max(m.reach,3*strength/100);
        else if (trip.gesture==Gesture::Look)
        {
            m.ear=std::max(m.ear,3*strength/100);
            p.tilt+=strength/14;
        }
        else if (trip.gesture==Gesture::Sniff) m.sniff=std::max(m.sniff,strength/5);
    }
    p.down=m.sniff;
    p.x+=m.sniff/3;
    if (m.sniff>6) p.mouth=food::Mouth::Closed;
    if (m.sniff>=21) p.eyes=2;
    m.distance=d+trip.offset();
    // Ease the camera into tracking, keeping room for the trail behind
    // the puppy. Run the gait backwards while backing away from the wave.
    int lead=trip.place==Place::Beach?46:32;
    int entry=std::min(d,lead);
    if (std::abs(d-lead)<12)
    {
        float remaining=lead+12-d;
        entry=lead-int(std::lround(remaining*remaining/48));
    }
    if (trip.place==Place::Beach)
        entry+=travel(t,3560,4280,-16)+travel(t,4670,5850,16)
              -travel(t,8580,9750,14);
    m.scroll=d-entry;
    m.x=startX+m.distance-m.scroll;
    int lift=trip.jump(t);
    m.hop=std::max(0,lift);
    m.frame=(m.distance+stride)%stride;
    if (m.reach) m.frame=23+m.reach;
    else if (lift<0) m.frame=26-lift;
    else if (lift>0) m.frame=lift<5?30:31;

    // Keep the head almost level, with a delayed nod through each step.
    if (!m.reach && !m.sniff && m.frame<stride)
        p.tilt+=ease(m.frame,{{0,0},{6,1},{12,0},{18,-1},{24,0}});
    if (m.hop)
    {
        p.tilt-=m.hop/3;
        m.ear=std::min(3,(m.hop+1)/3);
    }
    else if (m.frame<stride && m.frame%12>=4 && m.frame%12<=8)
        m.ear=std::max(m.ear,1);
    m.wag=ease(t%760,{{0,0},{360,4},{760,0}});
    if (t>9500 && t<9780) p.eyes=2;
    p.hearts=t>9620;
    return m;
}
}
