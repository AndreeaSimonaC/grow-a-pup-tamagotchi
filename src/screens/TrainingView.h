#pragma once
#include "TrainingMotion.h"
#include "VetView.h"
#include "WalkView.h"

namespace training
{
using food::cream;
using food::brown;
using food::yellow;
using naming::text;
using naming::pill;

template<class Canvas>
void yard(Canvas& c,bool fetching)
{
    c.clear(0x84E0EF);
    c.fill(0,31,128,26,0xA7ECED);
    c.sprite({110,0,34,18},-4,24);
    c.sprite({110,0,34,18},102,19);
    for(int x=-9;x<128;x+=40) c.sprite({145,0,41,24},x,42);
    c.fill(0,65,128,95,0xBCE481);
    c.fill(0,57,128,5,0xE9A66A);
    c.fill(0,69,128,5,0xE9A66A);
    for(int x=-3;x<128;x+=13)
    {
        pill(c,x,50,10,26,0xDD985F);
        pill(c,x,49,9,25,0xFFE0A8);
        c.fill(x+2,58,2,2,0xDFA56D);
    }
    for(int x:{2,13,102,115}) c.sprite({188+(x%2)*10,0,10,12},x,72+x%7);
    pill(c,4,91,120,31,0x76B96B);
    pill(c,4,89,120,31,0x228982);
    pill(c,4,88,120,29,0x52CABB);
    for(int x=10;x<120;x+=7) if(x<33 || x>92) c.fill(x,113,4,1,0xAFF2C4);
    c.sprite({210,2,25,13},5,86);
    if(!fetching) c.sprite({96,0,12,12},108,85);
}

template<class Canvas>
void front(Canvas& c,Canvas& dog,Canvas& face,const Pose& p,pup::Accessory item,int x=63,
           int turn=0,Canvas* walkArt=nullptr)
{
    auto r=p.rig(x);
    auto& a=p.face;
    if(turn && turn!=4 && walkArt)
    {
        const int phase=std::min(turn,8-turn);
        const bool left=turn>4;
        const int offset=56-6*phase;
        walkArt->sprite({272,26,28,26},x+(left?offset-28:-offset),56,left);
        c.sprite({64*(phase-1),104,64,40},x-(left?22:42),66,left);
    }
    else
    {
        if(!turn) r.drawTail(dog,CustomizeScreen::wagFrame(a.wag));
        r.root.draw(c,{64*(p.stand%4),24+40*(p.stand/4),64,40},0,32);
    }
    if(item!=pup::Accessory::Cap) r.wear(dog,item);
    if(a.perk) r.head.draw(face,{0,153,64,49},-32,-43);
    else r.head.draw(face,{0,86,64,44},-32,-38);
    r.eyes(dog,a.eyes);
    if(item==pup::Accessory::Cap) r.wear(dog,item);
    if(a.mouth==food::Mouth::Closed) r.head.draw(face,{66,86,22,18},-11,-12);
    if(a.mouth==food::Mouth::Bite) r.head.draw(face,{0,134,26,18},-13,-12);
}

template<class Canvas>
void retrieve(Canvas& c,Canvas& dog,Canvas& face,Canvas& walkArt,const Adoption& game,const Fetch& f)
{
    const auto& m=f.gait;
    if(f.turn>0 && f.turn<8)
    {
        Pose p;
        p.stand=6;
        p.face=m.face;
        p.face.down=5;
        const int x=int(m.rig().head.x);
        front(c,dog,face,p,game.profile.accessory,x,f.turn,&walkArt);
    }
    else
    {
        walk::character(walkArt,dog,face,game,m);
    }
    c.sprite({96,0,12,12},f.ballX-6,f.ballY-6);
}

template<class Canvas>
void draw(Canvas& c,Canvas& dog,Canvas& face,Canvas& poses,const Adoption& game,const home::Menu& menu)
{
    const auto& l=menu.lesson();
    const int i=int(l.trick), t=menu.elapsed(), blink=game.puppy.eyeFrame();
    const bool choosing=menu.phase()==home::Phase::Menu;
    const bool result=menu.phase()==home::Phase::Result;
    const bool active=!choosing && !result;
    const bool hold=active && l.step==Step::Hold;
    const bool perform=active && l.step==Step::Perform;
    const int skill=game.profile.needs.mastery[i].get();
    const bool fetching=!choosing && !menu.refused() && l.trick==Trick::Fetch;
    yard(c,fetching);
    std::string_view title=choosing?"TRAINING":result?(l.practice?"Nice try!":praise[i]):
               menu.refused()?"Too sleepy!":commands[i];
    const int scale=title.size()<=8?2:1;
    const int width=int(title.size())*6*scale+14;
    pill(c,64-width/2,6,width,21,0xEF9786);
    pill(c,64-width/2,4,width,21,0xFFE1D6);
    text(c,64,scale==2?7:11,title,brown,scale==1,scale);
    if(fetching)
    {
        auto f=fetch(result?int(l.duration()):perform?t:-1,l.delay(),blink);
        if(result)
        {
            f.gait.wag=ease(t%480,{{0,0},{240,4},{480,0}});
            f.gait.ear=ease(t,{{0,0},{260,3},{640,0}});
            f.gait.face.tilt=ease(t,{{0,0},{530,6},{1170,0}});
        }
        retrieve(c,dog,face,poses,game,f);
    }
    else
    {
        Pose p;
        if(active) p=pose(l,t,blink,perform||hold,menu.refused());
        else { p.face.eyes=blink; p.face.wag=result?2*t:t; p.face.perk=result && t<530; }
        if(p.down)
        {
            vet::Motion m;
            m.bed=true;
            m.frame=p.down;
            m.p=p.face;
            m.p.bounce=-6;
            vet::restingPuppy(poses,dog,m,m.rig(),game.profile.accessory);
        }
        else front(c,dog,face,p,game.profile.accessory);
        if(perform && t<int(l.delay())) text(c,106,38,"?",brown,false,2);
    }
    if(choosing)
    {
        text(c,64,108,names[i],0x143F39,true);
        for(int j=0;j<4;j++)
        {
            int x=4+j*31;
            pill(c,x,124,27,30,i==j?0xE8983C:0xDAAF75);
            pill(c,x,123,27,28,i==j?yellow:cream);
            c.sprite({24*j,0,24,24},x+1,125);
            int progress=game.profile.needs.mastery[j].get();
            c.fill(x+2,156,23,2,cream);
            if(progress) c.fill(x+2,156,(23*progress+99)/100,2,0x1A756B);
        }
        if(menu.held()) c.fill(14,119,100*menu.held()/home::Menu::holdMs,2,0x1A756B);
    }
    else if(result)
    {
        if(fetching)
        {
            face.sprite({92,56,14,12},80,46-(t/120)%5);
            face.sprite({108,56,9,8},93,39-(t/120)%5);
        }
        else food::hearts(face,t);
        if(l.earned)
        {
            text(c,53,110,names[i],brown,true);
            c.fill(74,113,5,1,brown);
            c.fill(76,111,1,5,brown);
            constexpr unsigned digits[][5]={{},{0,66,127,64,0},{98,81,73,73,70},
                {34,65,73,73,54},{24,20,18,127,16},{39,69,69,69,57}};
            static_assert(gain<=5,"Add digit artwork for larger rewards");
            for(int x=0;x<5;x++) for(int y=0;y<7;y++)
                if(digits[l.earned][x] & (1<<y)) c.fill(82+x,110+y,1,1,brown);
        }
        else text(c,64,110,"Mastered!",brown,true);
        c.fill(14,123,100,5,cream);
        if(skill) c.fill(14,123,skill,5,0x1A756B);
        food::button(c,37,"OK",true);
    }
    else if(hold)
    {
        c.fill(14,126,100,6,cream);
        c.fill(14+100*windowStart/windowEnd,126,100-100*windowStart/windowEnd,6,0x1A756B);
        c.fill(12+100*t/windowEnd,123,4,12,0xAE4238);
        text(c,64,142,t>=int(windowStart)?"Press OK!":"Wait...",brown,true);
    }
    else if(!menu.refused())
    {
        if(!perform) text(c,64,137,l.trick==Trick::Fetch?"OK to throw":"OK to teach",brown,true);
        else if(t+660>=int(l.duration())) food::hearts(face,t);
    }
}
}
