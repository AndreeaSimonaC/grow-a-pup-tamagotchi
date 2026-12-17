#pragma once
#include "WalkMotion.h"
#include "VetMotion.h"

namespace training
{
using food::ease;
struct Fetch
{
    walk::Motion gait;
    int ballX=14,ballY=119,turn=0;
    bool carrying=false;
};

// The ball and the jaw share the head hinge throughout pickup, pivot and return.
inline Fetch fetch(int t,int pause,int blink)
{
    Fetch f;
    auto& m=f.gait;
    const int u=t-1800;
    const int v=u-pause;
    const int back=ease(v,{{1420,0},{2500,42}});
    const int out=ease(t,{{570,0},{1800,42}});
    f.turn=ease(v,{{700,0},{1420,8}});
    const bool left=f.turn>=5;
    m.facing=left?walk::Facing::Left:walk::Facing::Right;
    const int centre=46+out-ease(v,{{620,0},{1420,13}})-back;
    m.hop=14;
    m.x=centre-(left?19:49);
    m.frame=(left?back:out)%walk::stride;
    m.wag=ease(std::max(t,0)%560,{{0,0},{280,4},{560,0}});
    m.ear=ease(t,{{0,0},{280,3},{740,0}});
    if(m.frame%12>=5 && m.frame%12<=8) m.ear=std::max(1,m.ear);
    m.face.eyes=blink;
    m.face.tilt=ease(t,{{0,0},{330,-8},{760,0}});
    if(u>=0 && v<0)
    {
        m.face.tilt=ease(u,{{0,0},{350,10},{pause,0}});
        m.face.down=ease(u,{{0,0},{360,12},{620,9},{pause,0}});
    }
    else if(v>=0)
        m.face.down=ease(v,{{0,0},{330,22},{420,22},{740,0},{2510,0},{2750,13},{3080,0}});
    m.face.x=m.face.down/3;
    f.carrying=v>=340 && v<2750;
    if(f.carrying || m.face.down>10) m.face.mouth=food::Mouth::Closed;
    if(f.carrying)
    {
        const auto jaw=m.rig().head.child(0,3);
        f.ballX=int(std::lround(jaw.x));
        f.ballY=int(std::lround(jaw.y));
    }
    else if(v>=2750)
    {
        f.ballX=ease(v,{{2750,29},{3400,12}});
        f.ballY=ease(v,{{2750,87},{2950,119},{3060,114},{3180,119}});
    }
    else
    {
        f.ballX=ease(t,{{0,14},{1060,105},{1730,95}});
        f.ballY=ease(t,{{0,119},{440,31},{1030,100},{1270,84},{1520,96}});
    }
    return f;
}

struct Pose
{
    food::Pose face;
    int stand=0,down=0;
    pup::Rig rig(int x=63) const
    {
        auto r=pup::Rig::seated({float(x-32),34},face.x,face.down-stand,face.tilt);
        r.neck=r.neck.child(0,-stand*.5f);
        r.tail=r.tail.child(-stand*.6f,-stand*.7f);
        return r;
    }
};

inline Pose pose(const Lesson& lesson,int t,int blink,bool acting,bool sleepy)
{
    Pose p;
    auto& a=p.face;
    a.eyes=blink;
    a.wag=t;
    if(sleepy)
    {
        a.down=ease(t,{{0,0},{700,6},{1510,5},{1840,0}});
        a.eyes=t>420 && t<1470?2:blink;
        a.mouth=t>550 && t<1300?food::Mouth::Bite:food::Mouth::Closed;
        return p;
    }
    if(lesson.trick==Trick::Sit) p.stand=6;
    if(!acting)
    {
        a.tilt=ease(t%3200,{{0,0},{620,7},{1440,0}});
        a.perk=t>320 && t<870;
        return p;
    }
    int u=t-int(lesson.delay());
    if(u<0)
    {
        a.tilt=ease(t,{{0,0},{340,-11},{700,6},{900,0}});
        a.x=-a.tilt/3;
        a.mouth=food::Mouth::Closed;
        return p;
    }
    if(lesson.trick==Trick::Sit)
    {
        p.stand=ease(u,{{200,6},{970,0}});
        a.down=ease(u,{{0,0},{590,3},{1100,0}});
        a.tilt=ease(u,{{0,0},{360,5},{870,0}});
        a.perk=u>1040 && u<1480;
    }
    if(lesson.trick==Trick::Down)
    {
        p.down=ease(u,{{170,0},{1200,14},{2240,14},{3100,0}});
        if(u>1410 && u<1550) a.eyes=2;
    }
    if(lesson.trick==Trick::Stay)
    {
        if(lesson.step==Step::Hold && lesson.unsure)
        {
            a.x=ease(u,{{360,0},{1290,5},{2600,0}});
            a.tilt=2*a.x;
        }
        a.perk=u>350 && u<820;
    }
    return p;
}
}
