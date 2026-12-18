#pragma once
#include "FoodMotion.h"
#include "PuppyRig.h"

namespace vet
{
using food::ease;
// Local landmarks on the complete drawings in PackVet.ps1. The ground
// registration stays fixed even during the breath and waking glances.
struct RestPose
{
    int drop, neck, glance=0;
};
constexpr RestPose poses[]={
    {0,43},{2,45},{4,47},{6,49},{8,51},{10,53},{12,55},{14,56},
    {16,57},{18,58},{20,58},{22,58},{24,58},{25,58},{26,58},
    {16,57,-1},{16,57,1},{4,47}
};

// Whole seated bodies and contact points in root-local pixels (PackVet).
struct TreatmentPose { int x,y,padX,padY,shift; };
constexpr TreatmentPose treatmentPoses[]={
    {0,0,25,65,0}, {180,1,25,65,1}, {228,1,24,64,2},
    {180,35,23,63,2}, {228,35,22,62,2}, {180,69,21,60,2},
    {228,69,20,59,2}, {132,69,20,58,2}
};

struct Motion
{
    food::Pose p;
    int lift=0, frame=0;
    int posture=0;
    bool bed=false;
    pup::Rig rig() const
    {
        auto r=pup::Rig::seatedReaction(28,p.bounce,p.x,p.down,p.tilt);
        if (posture)
        {
            auto shift=treatmentPoses[posture].shift;
            r.neck=r.root.child(32+shift,43+p.down/2,p.tilt*0.25f);
            r.tail=r.root.child(47,45);
        }
        if (bed)
        {
            const auto pose=poses[frame];
            r.head=r.root.child(32+pose.glance,38+pose.drop);
            r.neck=r.root.child(32,pose.neck);
        }
        return r;
    }

    pup::Transform restAnchor(const pup::Rig& r,pup::Accessory item) const
    {
        // The chin bow comes to rest against the bib as the chin lowers.
        if (item==pup::Accessory::Bow) return r.neck.child(0,8);
        return r.anchor(item);
    }
    pup::Transform paw(const pup::Rig& r) const
    {
        // Find the Bone still uses its original reaching gesture.
        if(lift) return r.paws.child(25-lift*0.48f,6-lift,-lift*1.6f);
        const auto& pose=treatmentPoses[posture];
        return r.paws.child(pose.padX,pose.padY-59);
    }
};

inline void rest(Motion& m,int t)
{
    auto& p=m.p;
    m.bed=true;
    // Sit, sink onto the forepaws, breathe twice, look around and rise.
    m.frame=ease(t,{{0,0},{520,0},{1610,12},{1890,14},{4520,14},
                    {5040,8},{5580,8},{6240,0},{6450,2},{6680,0}});
    if (t>=1890 && t<4520)
        m.frame=ease((t-1890)%1315,{{0,14},{510,12},{730,12},{1315,14}});
    // A one-pixel glance each way with a centre hold before rising.
    if (t>=5080 && t<5240) m.frame=15;
    if (t>=5360 && t<5520) m.frame=16;
    if (t>=6240 && m.frame==2) m.frame=17;

    // Own the eyelids until the waking blink finishes. An idle blink
    // starting mid-wake must not close the eyes again during the glance.
    if (t>=1120 && t<5910)
        p.eyes=ease(t,{{1120,0},{1480,2},{4470,2},{4850,0},
                       {5580,0},{5680,2},{5740,2},{5870,0}});
    if (t>=850 && t<5800) p.mouth=food::Mouth::Closed;
    p.wag=t<520?t:(t<5580?0:(t-5580)*5/4);
}

inline Motion sample(const home::Menu& menu,int blink)
{
    Motion m;
    auto& p=m.p;
    const int t=menu.elapsed();
    p.eyes=blink;
    p.wag=t;
    if (menu.phase()!=home::Phase::Animation)
    {
        if (menu.phase()==home::Phase::Result)
        {
            p.perk=t<480;
            p.bounce=pup::spring(t,2);
            p.wag=2*t;
        }
        return m;
    }
    if (menu.refused())
    {
        p.x=ease(t,{{0,0},{490,4},{890,-4},{1250,3},{1630,0}});
        p.tilt=ease(t,{{0,0},{500,12},{930,-8},{1260,6},{1620,0}});
        if (t>750 && t<1140) p.eyes=2;
        p.perk=t>1300;
        return m;
    }
    switch(menu.vetAction())
    {
    case Action::Checkup:
        p.tilt=ease(t,{{0,0},{530,-11},{1040,-4},{1530,6},{2000,11},{2450,0},
                       {2860,-10},{3380,0},{3950,8},{4390,0},{4720,-6},{5050,0}});
        p.x=ease(t,{{0,0},{620,-4},{1550,0},{2110,3},{2870,-3},{3580,3},{4400,0}});
        p.down=ease(t,{{0,0},{620,4},{1300,0},{3950,0},{4150,3},{4400,0}});
        p.perk=(t>1460 && t<2410) || t>4450;
        if ((t>1070 && t<1250) || (t>2690 && t<2890)) p.eyes=2;
        if (t>3400 && t<4420) p.mouth=food::Mouth::Closed;
        break;
    case Action::Medicine:
        p.down=ease(t,{{0,5},{550,5},{1120,1},{1590,3},{1990,0},{2180,5},{2450,1},{2780,0}});
        p.tilt=ease(t,{{0,-5},{720,10},{1330,0},{2200,0},{2620,-7},{3090,5},{3500,0}});
        if (t<680) p.eyes=1;
        if (t>1660 && t<2360) p.eyes=2;
        p.mouth=t<1320?food::Mouth::Closed:t<1840?food::Mouth::Bite:
                t<2280?food::Mouth::Closed:t<2520?food::Mouth::Lip:food::Mouth::Smile;
        p.perk=t>2670;
        p.bounce=pup::spring(t-2540,3);
        p.wag=t<2360?0:(t-2360)*2;
        break;
    case Action::Treatment:
        // Attention, weight transfer, fold, a steady hold, then unload.
        m.posture=ease(t,{{0,0},{430,0},{710,1},{1260,7},{3030,7},{3670,1},{3960,0}});
        p.x=ease(t,{{0,0},{390,-2},{950,1},{1930,2},{2570,1},{3660,1},{4060,0}});
        p.tilt=ease(t,{{0,0},{520,-7},{1210,-4},{1670,2},{2450,-6},{3300,-4},{3950,0}});
        p.down=ease(t,{{0,0},{440,3},{1130,1},{1650,0},{2380,2},{3320,2},{3950,0}});
        p.perk=t>3890;
        if ((t>1580 && t<2130) || (t>3510 && t<3920))
            p.eyes=ease(t,{{1580,0},{1700,2},{1940,2},{2130,0},{3510,0},{3640,2},{3750,2},{3920,0}});
        if(t>240 && t<2950) p.mouth=food::Mouth::Closed;
        p.wag=t<3200?0:t-3200;
        break;
    case Action::Recovery: rest(m,t); break;
    }
    return m;
}
}
