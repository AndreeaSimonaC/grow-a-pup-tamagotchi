#pragma once
#include "TrainingMotion.h"

namespace slumber
{
using food::ease;
constexpr unsigned approachMs=3100;
inline bool approaching(const home::Menu& menu)
{
    return menu.resting() && menu.elapsed()<approachMs;
}

// Registration matches the standing, pivot and walk cells in Training.
struct Approach
{
    training::Pose front;
    walk::Motion gait;
    int x=37, turn=0;
    bool walking=false;
};

inline Approach approach(int t,bool night,int blink)
{
    Approach a;
    auto& p=a.front;
    p.face.eyes=blink;
    p.face.wag=t;
    p.stand=ease(t,{{0,0},{360,0},{940,6},{2740,6},{3100,0}});
    p.face.tilt=ease(t,{{0,0},{410,8},{930,0}});
    if(night && t>280 && t<900)
    {
        p.face.eyes=t<390 || t>800?1:2;
        p.face.mouth=t<410 || t>760?food::Mouth::Closed:food::Mouth::Bite;
    }
    const int distance=ease(t,{{1350,0},{2240,39}});
    a.x=37+distance-ease(t,{{2250,0},{2760,13}});
    if(t>=940 && t<2760)
    {
        a.turn=ease(t,{{940,4},{1380,0},{2220,0},{2760,4}});
        a.walking=a.turn==0;
        p.face.down=ease(t,{{940,0},{1310,5},{2320,5},{2760,0}});
        auto& m=a.gait;
        m.hop=14;
        m.x=a.x-49;
        // Registration follows the camera as the bedside comes into view.
        m.frame=(distance+ease(t,{{1350,0},{2240,18}}))%walk::stride;
        m.face.eyes=blink;
        m.ear=m.frame%12>=5 && m.frame%12<=8;
        m.wag=ease(t%790,{{0,0},{390,4},{790,0}});
    }
    return a;
}

struct SleepPose
{
    vet::Motion body;
    int twitch=0, quilt=0, stretch=0;
};

inline SleepPose sample(const home::Menu& menu,int blink)
{
    SleepPose s;
    auto& m=s.body;
    auto& p=m.p;
    const int t=menu.elapsed();
    const bool bedtime=menu.sleepAction()==Action::Bedtime;
    m.bed=true;
    p.bounce=-6; // Vet's registration is six pixels above the cushion.
    p.mouth=food::Mouth::Closed;
    p.eyes=blink;
    if(menu.waking())
    {
        s.twitch=ease(t,{{0,0},{190,2},{420,0}});
        p.eyes=ease(t,{{430,2},{1120,0},{1240,0},{1350,2},{1580,0},
                       {2900,0},{3130,2},{3550,2},{3840,0}});
        m.frame=ease(t,{{0,14},{960,14},{1480,8},{2330,8},{2760,2},{2840,2},{3060,0}});
        if(t>=1480 && t<1640) m.frame=15;
        s.stretch=ease(t,{{1680,0},{1930,3},{2070,3},{2330,0}});
        if(t>=2760 && t<2840) m.frame=17;
        if(t>3140 && t<3560) p.mouth=food::Mouth::Bite;
        if(t>=3730) p.mouth=food::Mouth::Smile;
        p.wag=t<2900?0:(t-2900)*6/5;
        if(bedtime) s.quilt=ease(t,{{0,14},{920,14},{1720,0}});
    }
    else
    {
        m.frame=ease(t,{{3200,0},{4580,12},{5030,14}});
        if(t>=3800) p.eyes=ease(t,{{3800,0},{4430,1},{4770,2}});
        if(t<3500) p.mouth=food::Mouth::Smile;
        if(bedtime) s.quilt=ease(t,{{4580,0},{5530,14}});
        if(t>=5030)
        {
            const int cycle=(t-5030)%2810;
            m.frame=ease(cycle,{{0,14},{1100,12},{1350,12},{2600,14}});
            const int twitch=(t-5030)%11240;
            s.twitch=ease(twitch,{{2670,0},{2800,2},{3060,0}});
        }
    }
    return s;
}
}
