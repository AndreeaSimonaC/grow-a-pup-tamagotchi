#pragma once
#include "TrainingView.h"
#include "SleepMotion.h"

namespace slumber
{
inline unsigned blend(unsigned from,unsigned to,int dim)
{
    unsigned result=0;
    for(int shift:{0,8,16})
        result|=((((from>>shift)&255)*(100-dim)+((to>>shift)&255)*dim)/100)<<shift;
    return result;
}

template<class Canvas>
void bedroom(Canvas& c,int dim,bool night,int pan)
{
    auto shade=[&](unsigned a,unsigned b){return blend(a,b,dim);};
    c.clear(shade(0xFFD8AA,0x514774));
    const int wall=pan/2;
    for(int x=wall-12;x<128;x+=12) c.fill(x,0,2,80,shade(0xFFC997,0x48416B));
    c.fill(0,77,128,83,shade(0xF5BA86,0x504670));
    for(int y=78;y<160;y+=14)
    {
        c.fill(0,y,128,1,shade(0xCC855A,0x423764));
        c.fill(0,y+1,128,1,shade(0xFFD09D,0x615280));
        c.fill(y%47+pan,y+1,1,13,shade(0xECA372,0x483D6A));
    }
    const unsigned wood=shade(0xAD5A3D,0x452E58), trim=shade(0xFFB36B,0x96607A);
    naming::pill(c,wall+15,2,98,63,wood);
    c.fill(wall+18,5,92,55,night?0x24316A:0x74DDF3);
    c.fill(wall+18,44,92,16,night?0x394989:0xB1F1E9);
    if(night)
    {
        c.sprite({74,0,19,21},wall+73,10);
        for(int x:{39,50,73,91}) c.sprite({96,2,6,6},wall+x,11+x%21);
    }
    else
    {
        c.sprite({106,1,15,16},wall+74,10);
        c.sprite({230,11,26,12},wall+32,18);
        c.sprite({230,11,26,12},wall+74,33);
    }
    c.fill(wall+62,5,4,55,wood);
    c.fill(wall+63,5,2,55,trim);
    c.fill(wall+14,59,100,4,trim);
    for(int i=0;i<2;++i) c.sprite({dim>=52?150:126,0,24,55},wall+(i?91:13),4,i!=0);
    naming::pill(c,wall+8,1,112,5,wood);
    c.fill(wall+10,2,108,2,trim);
    // Lamp and bedside table
    c.fill(0,59,26,31,wood);
    c.fill(0,62,23,11,trim);
    c.fill(0,57,28,4,shade(0xE28754,0x92617C));
    c.fill(9,66,5,3,wood);
    c.sprite({dim>=52?201:175,0,26,32},0,26);
    c.fill(116,6,1,45,trim);
    c.sprite({74,0,19,21},107,51);
    c.sprite({96,2,6,6},113,40);
    c.sprite({0,26,106,44},11+pan,72);
}

template<class Canvas>
void onCushion(Canvas& c,Canvas& dog,Canvas& face,Canvas& vetArt,const Adoption& game,
               const SleepPose& s)
{
    const auto& m=s.body;
    const auto r=m.rig();
    const auto item=game.profile.accessory;
    if(s.stretch)
    {
        r.drawTail(dog,0);
        r.root.draw(c,{68*(s.stretch-1),210,66,79},-1,0);
        vet::restDetails(vetArt,dog,m,r,item);
    }
    else if(m.frame>=12 && m.frame<=14)
    {
        r.drawTail(dog,0);
        const SpriteRegion key=s.twitch ? SpriteRegion{116+68*(s.twitch-1),58,66,76}
                                        : SpriteRegion{68*(m.frame-12),134,66,76};
        r.root.draw(c,key,-1,0);
        vet::restDetails(vetArt,dog,m,r,item);
    }
    else vet::restingPuppy(vetArt,dog,m,r,item);
    if(m.p.mouth==food::Mouth::Closed) r.head.draw(face,{66,86,22,18},-11,-12);
    if(m.p.mouth==food::Mouth::Bite) r.head.draw(face,{0,134,26,18},-13,-12);
    if(s.quilt) c.sprite({0,96,84,s.quilt},22,109-s.quilt);
}

template<class Canvas>
void draw(Canvas& c,Canvas& dog,Canvas& face,Canvas& standing,Canvas& poses,
          const Adoption& game,const home::Menu& menu,home::Time time)
{
    using namespace naming;
    const int t=menu.elapsed(), blink=game.puppy.eyeFrame();
    const bool choose=menu.phase()==home::Phase::Menu;
    const bool result=menu.phase()==home::Phase::Result;
    const bool bedtime=menu.sleepAction()==Action::Bedtime;
    const int dim=!bedtime?0:menu.resting()?ease(t,{{0,0},{2240,100}}):
                  menu.waking()?ease(t,{{400,100},{3020,0}}):0;
    const unsigned ink=dim>45?food::cream:food::brown;
    const int pan=choose || menu.refused()?18:approaching(menu)?ease(t,{{1350,18},{2240,0}}):0;
    bedroom(c,dim,!time.daylight() || dim>=52,pan);
    // The puppy starts on the floor, then steps inside the bolster.
    bool overRim=pan>2;
    if(overRim) c.sprite({0,72,106,23},11+pan,99);
    if(approaching(menu))
    {
        auto a=approach(t,bedtime,blink);
        if(a.walking) walk::character(poses,dog,face,game,a.gait);
        else training::front(standing,dog,face,a.front,game.profile.accessory,a.x,a.turn,&poses);
    }
    else if(menu.resting() || menu.waking())
    {
        auto s=sample(menu,blink);
        overRim=s.stretch!=0;
        if(overRim) c.sprite({0,72,106,23},11,99);
        onCushion(c,dog,face,poses,game,s);
    }
    else
    {
        training::Pose p;
        p.face.eyes=blink;
        p.face.wag=t;
        if(menu.refused())
            p.face.tilt=ease(t,{{0,0},{510,11},{1100,-5},{1680,0}});
        training::front(standing,dog,face,p,game.profile.accessory,result?63:37);
        if(choose || menu.refused()) c.sprite({89,100,25,13},77+pan,93);
    }
    // The tips of the forepaws reach over the cushion lip in the stretch.
    if(!overRim)
        c.sprite({0,72,106,23},11+pan,99);
    if(choose)
    {
        constexpr std::string_view labels[]={"NAP","BEDTIME","WAKE UP"};
        const int selected=int(menu.sleepAction());
        text(c,64,123,labels[selected],food::brown,true);
        for(int i=0;i<3;i++)
        {
            const int x=12+36*i;
            pill(c,x,133,32,26,i==selected?0xEB8F34:0xD4936B);
            pill(c,x,132,32,25,i==selected?food::yellow:food::cream);
            c.sprite({24*i,0,24,24},x+4,132);
        }
        if(menu.held()) c.fill(14,158,100*menu.held()/home::Menu::holdMs,2,0x1A756B);
    }
    else if(result)
    {
        food::hearts(face,t);
        text(c,64,123,bedtime?"Good morning!":"Feeling rested!",ink,true);
        food::button(c,37,"OK",true);
    }
    else if(menu.refused())
    {
        text(c,100,37,"?",ink,true,2);
        text(c,64,136,"Already awake!",ink,true);
    }
    else if(menu.settled())
    {
        const int drift=(t-settleMs)%3200;
        if(drift<2600) text(c,87,56-drift/110,"Z",ink,true);
        if(drift>480 && drift<2600) text(c,96,53-drift/110,"z",ink);
        const int energy=game.profile.needs.energy.get();
        c.fill(14,124,100,3,food::cream);
        if(energy) c.fill(14,124,energy,3,0x29BDAE);
        text(c,64,149,"Left or Right - Time",ink);
        pill(c,25,129,78,17,food::yellow);
        text(c,64,134,"OK Wake up",food::brown,true);
    }
    else text(c,64,136,menu.waking()?"Waking up":bedtime?"Good night!":"Nap time",ink,true);
}
}
