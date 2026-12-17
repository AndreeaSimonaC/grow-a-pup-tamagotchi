#pragma once
#include "StatusView.h"
#include "VetView.h"
#include "WalkView.h"

namespace games
{
using naming::text;
using naming::pill;
using food::brown;
using food::cream;
using food::yellow;
using food::ease;
using journal::number;
constexpr SpriteRegion ballIcon{0,0,24,24}, boneIcon{24,0,24,24};
constexpr SpriteRegion symbols[]={ballIcon,boneIcon,{96,0,24,24},{120,0,24,24}};

template<class Canvas>
void lawn(Canvas& c,int scroll=0)
{
    c.clear(0x84E0F5);
    c.fill(0,39,128,40,0xBBF1ED);
    for(int x=-43-scroll/9%94;x<128;x+=94) c.sprite({220,28,35,18},x,23);
    for(int x=-scroll/4%92;x<128;x+=92) c.sprite({164,0,92,24},x,46);
    c.fill(0,70,128,90,0xB6E678);
    c.fill(0,70,128,4,0x91CE65);
    for(int x=87-scroll/2%146;x<128;x+=146) c.sprite({177,24,42,23},x,57);
    for(int x=3-scroll%108;x<128;x+=108)
    {
        c.sprite({155,27,21,18},x,76);
        c.fill(x+13,117,6,2,0x8DCF5A);
        c.fill(x+86,104,4,2,0x8DCF5A);
        c.sprite({155,27,21,18},x+92,138);
    }
}

template<class Canvas>
void counter(Canvas& c,int right,int y,int score,int goal)
{
    number(c,right-13,y,score);
    for(int i=0;i<7;i++) c.fill(right-8-i/2,y+i,1,1,brown);
    number(c,right,y,goal);
}

template<class Canvas>
void hud(Canvas& c,const Session& s,std::string_view prompt)
{
    if(s.kind==Kind::Run)
    {
        pill(c,85,3,40,17,cream);
        counter(c,114,8,s.score,targets[int(s.kind)]);
        journal::label(c,8,2,"Puppy Run",true);
    }
    else
    {
        pill(c,3,3,122,17,cream);
        journal::label(c,8,8,names[int(s.kind)],names[int(s.kind)].size()<=12);
        counter(c,120,8,s.score,targets[int(s.kind)]);
    }
    pill(c,6,141,116,16,cream);
    text(c,64,146,prompt,brown,true);
}

template<class Canvas>
void sitting(Canvas& dog,Canvas& faces,const Adoption& game,int y,int t,bool sleepy=false)
{
    food::Pose p;
    p.eyes=sleepy && t>330 && t<1470?2:game.puppy.eyeFrame();
    p.down=sleepy?ease(t,{{0,0},{690,5},{1280,5},{1740,0}}):0;
    p.wag=sleepy?0:t;
    p.perk=!sleepy && t<430;
    auto r=pup::Rig::seated({31,float(y)},0,p.down);
    food::drawPose(faces,dog,game,p,r);
    if(sleepy) r.head.draw(faces,t>580 && t<1200?SpriteRegion{0,134,26,18}:SpriteRegion{66,86,22,18},
                           t>580 && t<1200?-13:-11,-12);
}

template<class Canvas>
void menuView(Canvas& c,Canvas& dog,Canvas& faces,const Adoption& game,const home::Menu& menu)
{
    lawn(c);
    pill(c,20,5,88,22,0xFFDEBD);
    text(c,64,9,"GAMES",brown,false,2);
    for(int i:{4,108}) dog.sprite({184,72,16,16},i,9);
    dog.sprite({56,100,60,6},34,100);
    sitting(dog,faces,game,33,menu.elapsed());
    for(int i=0;i<4;i++)
    {
        const int x=4+31*i;
        const bool active=int(menu.play().kind)==i;
        pill(c,x,116,27,31,active?0xE99436:0xDBAD72);
        pill(c,x,115,27,29,active?yellow:cream);
        c.sprite({24*i,0,24,24},x+1,117);
    }
}

template<class Canvas>
void catchView(Canvas& c,Canvas& dog,Canvas& faces,const Adoption& game,const Session& s)
{
    const auto& b=s.ball;
    lawn(c);
    int lift=b.jump.lift();
    for(int i=0;i<3;i++)
    {
        int x=Catch::center(i);
        pill(c,x-11,130,22,8,i==b.target?yellow:0x87C962);
    }
    dog.sprite({56,100,60,6},b.x-29,128);
    // One root per complete step. Keep toes planted during compression.
    auto r=pup::Rig::seated({float(b.x-32),62.f-std::max(0,lift)},0,-6-std::min(0,lift),
                            b.direction*2);
    r.neck=r.neck.child(0,-3);
    r.tail=r.tail.child(-4,-4);
    r.drawTail(dog,CustomizeScreen::wagFrame(b.t*(b.caught?2:1)));
    const auto item=game.profile.accessory;
    int frame=b.direction?(8+b.direction*(b.distance/2%8))%8:0;
    if(lift>0) frame=5;
    r.root.draw(c,{64*(frame%4),48+40*(frame/4),64,40},0,32);
    if(item!=pup::Accessory::Cap) r.wear(dog,item);
    if(lift>8) r.head.draw(faces,{0,153,64,49},-32,-43);
    else r.head.draw(faces,{0,86,64,44},-32,-38);
    r.eyes(dog,game.puppy.eyeFrame());
    if(item==pup::Accessory::Cap) r.wear(dog,item);
    constexpr SpriteRegion ball{145,1,14,14};
    if(b.caught)
    {
        r.head.draw(faces,{66,86,22,18},-11,-12);
        r.head.draw(c,ball,-7,-4);
        faces.sprite({92,56,14,12},b.x+19,50-b.t%500/60);
    }
    else if(b.ballY()<137)
        c.sprite(ball,b.ballX()-7,b.ballY()-7);
    hud(c,s,b.caught?"Nice catch!":b.ballY()>=137?"Next ball!":
            b.lane!=b.target?"Line up!":b.t>=620 && b.t<=1340?"OK Jump!":"Watch the ball");
}

struct BoxPose { int x,y; };
inline BoxPose box(const Bone& b,int i)
{
    int x=6+42*i,y=102;
    if(b.phase==Bone::Phase::Shuffle && (i==b.pair || i==b.pair+1))
    {
        int sign=i==b.pair?1:-1;
        x+=sign*ease(b.t,{{60,0},{1060,42}});
        y-=sign*ease(b.t,{{60,0},{550,14},{1060,0}});
    }
    if(i==b.answer && b.phase==Bone::Phase::Reveal)
        y-=ease(b.t,{{0,0},{310,26},{1430,26},{1790,0}});
    if(b.phase==Bone::Phase::Inspect && (i==b.slot || i==b.answer))
    {
        if(i==b.slot) x+=ease(b.t,{{700,0},{1090,(1-i)*9},{1770,(1-i)*9},{1950,0}});
        y-=ease(b.t,{{i==b.slot?750:1260,0},{i==b.slot?1080:1550,26},{1930,26},{2290,0}});
    }
    return {x,y};
}

template<class Canvas>
void boneView(Canvas& c,Canvas& dog,Canvas& faces,const Adoption& game,const Session& s,int t)
{
    const auto& b=s.bone;
    const bool choose=b.phase==Bone::Phase::Choose,inspect=b.phase==Bone::Phase::Inspect;
    lawn(c);
    int x=64,down=0;
    vet::Motion m;
    if(inspect)
    {
        x+=ease(b.t,{{0,0},{510,(b.slot-1)*27},{1780,(b.slot-1)*27},{2300,0}});
        down=ease(b.t,{{280,0},{590,13},{760,10},{900,13},{1150,0}});
        m.lift=ease(b.t,{{750,0},{950,7},{1120,7},{1460,0}});
    }
    const int tilt=inspect && !b.correct()?ease(b.t,{{980,0},{1420,10},{2000,0}}):0;
    auto r=pup::Rig::seated({float(x-32),31},0,down,tilt);
    m.p.wag=inspect && b.correct()?2*b.t:t;
    vet::body(dog,m,r);
    auto item=game.profile.accessory;
    if(item!=pup::Accessory::Cap) r.wear(dog,item);
    r.head.draw(faces,{0,86,64,44},-32,-38);
    r.eyes(dog,game.puppy.eyeFrame());
    if(down) r.head.draw(faces,{66,86,22,18},-11,-12);
    if(item==pup::Accessory::Cap) r.wear(dog,item);
    if(inspect && b.correct() && b.t>1120) faces.sprite({92,56,14,12},x+21,28);
    // Draw the bone only when a lid is lifted, never between moving boxes.
    if(inspect || b.phase==Bone::Phase::Reveal) c.sprite(boneIcon,10+42*b.answer,102);
    for(int i=0;i<3;i++)
    {
        auto p=box(b,i);
        if((choose || inspect) && b.slot==i) pill(c,p.x-2,126,36,8,yellow);
        c.sprite({32*b.order[i],24,32,24},p.x,p.y);
    }
    hud(c,s,choose?"Pick a box":inspect?(b.t<1040?"Sniff sniff":b.correct()?"Found it!":"There it is!"):"Follow the bone");
}

inline int cardWidth(const Memory& m,int i)
{
    if(m.phase==Memory::Phase::Flip && m.slot==i)
        return ease(m.t,{{0,26},{140,2},{280,26}});
    if(m.phase==Memory::Phase::Close && (m.first==i || m.second==i))
        return ease(m.t,{{0,26},{140,2},{280,26}});
    return 26;
}

template<class Canvas>
void memoryView(Canvas& c,Canvas& dog,Canvas& faces,const Adoption& game,const Session& s,int t)
{
    lawn(c);
    auto& m=s.cards;
    sitting(dog,faces,game,27,t);
    bool checking=m.phase==Memory::Phase::Show;
    if(checking && m.pair()) food::hearts(faces,m.t);
    for(int i=0;i<4;i++)
    {
        int w=cardWidth(m,i),x=17+31*i-w/2;
        bool up=m.matched[i] || i==m.first || i==m.second;
        if(m.phase==Memory::Phase::Flip && m.slot==i && m.t<140) up=false;
        if(m.phase==Memory::Phase::Close && !m.matched[i] && m.t>=140) up=false;
        bool focus=m.slot==i;
        if(w<9){ c.fill(x,102,w,32,cream); continue; }
        pill(c,x,101,w,35,focus?0xE48728:0x73569A);
        pill(c,x,100,w,34,focus?yellow:cream);
        if(!up) pill(c,x+2,103,std::max(8,w-4),28,focus?0xFFAA42:0xB59AE6);
        if(w>=24)
        {
            if(up) c.sprite(symbols[m.deck[i]],x+1,105);
            else dog.sprite({184,72,16,16},x+5,109);
        }
        if(m.matched[i]) c.fill(x+5,129,16,3,0x29BDAE);
    }
    hud(c,s,checking?(m.pair()?"A match!":"Try again!"):"OK Flip");
}

template<class Canvas>
void runView(Canvas& c,Canvas& dog,Canvas& faces,Canvas& trail,const Adoption& game,const Session& s,int t)
{
    const auto& r=s.run;
    int distance=Run::distance(t);
    lawn(c,distance);
    for(int lane=0;lane<2;lane++)
    {
        int y=Run::y(lane);
        c.fill(0,y-18,128,25,0xEDAA64);
        c.fill(0,y-16,128,21,0xFFDB96);
        for(int x=-distance%39;x<128;x+=39)
        {
            c.fill(x,y-14,6,2,0xF5BD72);
            c.fill(x+17,y+2,4,1,0xCE884D);
        }
    }
    auto obstacle=[&]{
        bool log=r.index%2;
        c.sprite(log?SpriteRegion{125,26,26,18}:SpriteRegion{96,28,29,16},
                 r.obstacleX()-14,Run::y(r.obstacle)-(log?14:10));
    };
    if(r.obstacle==0 || r.ground>=118) obstacle();
    int lift=r.lift();
    if(r.stumble) lift=ease(r.stumble,{{0,0},{180,-1},{380,-3},{520,0}});
    walk::Motion m;
    m.x=7;
    m.hop=119-r.ground+std::max(0,lift);
    m.frame=lift<0?26-lift:lift>0?(lift<6?30:31):distance%walk::stride;
    m.face.eyes=r.stumble>220?2:game.puppy.eyeFrame();
    m.face.tilt=r.stumble?ease(r.stumble,{{0,0},{320,9},{520,0}}):lift>0?-4:0;
    m.wag=ease(t%630,{{0,0},{315,4},{630,0}});
    m.ear=lift>0?std::min(3,lift/5):m.frame%12>=5 && m.frame%12<=8;
    dog.sprite({56,100,60,6},16,r.ground-4);
    walk::character(trail,dog,faces,game,m);
    if(r.obstacle==1 && r.ground<118) obstacle();
    journal::bar(c,5,11,72,std::min(100,t/360),0x1A756B);
    bool near=r.t>=930 && r.t<=1850 && r.lane==r.obstacle;
    hud(c,s,r.stumble?"Oops!":r.index==8 && r.t>2500?"Almost there!":
        near?"OK Jump!":"L high  R low");
}

template<class Canvas>
void draw(Canvas& c,Canvas& dog,Canvas& faces,Canvas& trail,const Adoption& game,const home::Menu& menu)
{
    const auto& s=menu.play();
    const int t=menu.elapsed();
    if(menu.phase()==home::Phase::Menu) menuView(c,dog,faces,game,menu);
    else if(menu.refused() || menu.phase()==home::Phase::Result)
    {
        lawn(c);
        sitting(dog,faces,game,29,t,menu.refused());
        if(menu.refused()) text(c,64,116,"Too sleepy!",brown,true);
        else
        {
            food::hearts(faces,t);
            pill(c,11,5,106,17,cream);
            text(c,64,10,"Great play!",brown,true);
            constexpr std::string_view results[]={"Caught","Found","Pairs","Avoided"};
            journal::label(c,25,108,results[int(s.kind)],true);
            counter(c,100,108,s.score,targets[int(s.kind)]);
            if(s.kind==Kind::Memory)
            {
                journal::label(c,14,120,"Tries");
                number(c,113,120,s.cards.attempts);
            }
            food::button(c,37,"OK",true);
        }
    }
    else switch(s.kind)
    {
    case Kind::Catch: catchView(c,dog,faces,game,s); break;
    case Kind::Bone: boneView(c,dog,faces,game,s,t); break;
    case Kind::Memory: memoryView(c,dog,faces,game,s,t); break;
    case Kind::Run: runView(c,dog,faces,trail,game,s,t); break;
    }
    if(menu.held()) c.fill(14,158,100*menu.held()/home::Menu::holdMs,2,0x1A756B);
}
}
