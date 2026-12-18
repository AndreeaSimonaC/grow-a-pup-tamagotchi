#pragma once
#include "NameView.h"

namespace journal
{
using naming::text;
using naming::pill;
constexpr unsigned pine=0x1A756B, ink=0x542B1D, pink=0xFF8095, honey=0xFFCA50;
constexpr std::string_view sections[]={"NEEDS","PROFILE","TRICKS","JOURNAL"};

template<class Canvas>
void label(Canvas& c,int x,int y,std::string_view s,bool bold=false,unsigned color=ink)
{
    text(c,x+int(s.size())*(bold?7:6)/2,y,s,color,bold);
}

// Right-aligned, including the full range of the lifetime counters.
template<class Canvas>
void number(Canvas& c,int right,int y,std::uint64_t value)
{
    constexpr unsigned digits[][5]={
        {62,65,65,65,62},{0,66,127,64,0},{98,81,73,73,70},{34,65,73,73,54},
        {24,20,18,127,16},{39,69,69,69,57},{62,73,73,73,50},{1,113,9,5,3},
        {54,73,73,73,54},{38,73,73,73,62}
    };
    do
    {
        for(int x=0;x<5;x++) for(int row=0;row<7;row++)
            if(digits[value%10][x] & (1<<row)) c.fill(right-5+x,y+row,1,1,ink);
        right-=6;
        value/=10;
    } while(value);
}

template<class Canvas>
void notebook(Canvas& c,std::string_view title)
{
    c.clear(pine);
    pill(c,5,4,121,155,0xEDBC80);
    pill(c,5,2,121,154,0xFFF9E6);
    c.fill(10,2,1,154,0xFFE2BE);
    for(int y=15;y<152;y+=27) c.sprite({112,0,13,7},0,y);
    text(c,68,9,title,pine,false,2);
    c.fill(17,28,102,1,0xF5C994);
    c.sprite({98,4,11,10},107,10);
}

template<class Canvas>
void menuPage(Canvas& c,int selected)
{
    notebook(c,"STATUS");
    for(int i=0;i<4;i++)
    {
        const int y=34+30*i;
        const bool active=i==selected;
        pill(c,17,y+2,102,25,active?0xE99436:0xF3D8AE);
        pill(c,17,y,102,25,active?honey:0xFFF0CC);
        c.sprite({i*24,0,24,24},22,y+1);
        label(c,51,y+9,sections[i],true);
        if(active) c.sprite({130,1,6,10},107,y+8);
    }
}

template<class Canvas>
void bar(Canvas& c,int x,int y,int width,int value,unsigned color)
{
    int progress=(value*width+50)/100;
    for(int row=0;row<5;row++)
    {
        const int inset=(row==0 || row==4);
        int n=std::clamp(progress-inset,0,width-2*inset);
        c.fill(x+inset,y+row,width-2*inset,1,0xEFDFC7);
        if(n) c.fill(x+inset,y+row,n,1,color);
    }
}

inline std::string_view mood(const home::Needs& n)
{
    if(n.condition==vet::Condition::Injured) return "A sore paw";
    if(n.condition==vet::Condition::Sick || n.energy.get()<life::tired) return "Ready for a nap";
    if(n.hydration.get()<life::waterHint) return "A little thirsty";
    if(n.satiety.get()<=life::hungry) return "A little hungry";
    if(n.health.get()<60 || n.condition==vet::Condition::Recovering) return "Time to rest";
    if(n.hygiene.get()<life::dirty) return "Bath time?";
    if(n.happiness.get()<life::lonely) return "Cuddle time?";
    return "Feeling good!";
}

template<class Canvas>
void needsPage(Canvas& c,const home::Needs& n)
{
    constexpr std::string_view names[]={"Satiety","Happiness","Energy","Hygiene","Health","Hydration"};
    constexpr unsigned colors[]={0xED8044,0xF66080,0xFFB222,0xBC82CE,0x29BDAE,0x2AA9BD};
    const int values[]={n.satiety.get(),n.happiness.get(),n.energy.get(),
                        n.hygiene.get(),n.health.get(),n.hydration.get()};
    for(int i=0;i<6;i++)
    {
        const int y=33+18*i;
        c.sprite({16*i,24,16,16},16,y);
        label(c,36,y,names[i]);
        number(c,117,y,values[i]);
        bar(c,36,y+10,81,values[i],colors[i]);
    }
    text(c,68,144,mood(n),pine,true);
}

template<class Canvas>
void profilePage(Canvas& c,Canvas& puppy,const Adoption& game)
{
    const auto& profile=game.profile;
    const auto& h=profile.needs.history;
    const auto r=pup::Rig::seated({35,32});
    r.root.draw(puppy,{56,100,60,6},3,65);
    r.drawTail(puppy,game.puppy.tailFrame());
    r.root.draw(puppy,{0,0,64,72},0,0);
    r.eyes(puppy,game.puppy.eyeFrame());
    r.wear(puppy,profile.accessory);
    c.sprite({98,4,11,10},20,50);
    text(c,28,69,"OK",pine,true);
    text(c,28,79,"Time",pine);
    text(c,68,106,profile.name,pine,true);
    label(c,18,119,h.migrated?"Tracked":"Age");
    if(h.since || h.origin!=life::day)
    {
        const auto days=h.days();
        const auto amount=days?days:unsigned(h.age/3600);
        number(c,days?88:82,119,amount);
        label(c,days?93:87,119,days?(amount==1?"day":"days"):(amount==1?"hour":"hours"));
    }
    else label(c,92,119,"-");
    label(c,18,131,"Stage");
    text(c,117-int(h.stage().size())*3,131,h.stage(),ink);
    constexpr std::string_view gear[]={"Bandana","Bow","Collar","Cap"};
    auto item=gear[int(profile.accessory)];
    label(c,18,143,"Wearing");
    text(c,117-int(item.size())*3,143,item,pine);
}

template<class Canvas>
void tricksPage(Canvas& c,Canvas& trainingArt,const home::Needs& n)
{
    for(int i=0;i<4;i++)
    {
        const int y=36+29*i, value=n.mastery[i].get();
        trainingArt.sprite({24*i,0,24,24},16,y);
        label(c,44,y+2,training::names[i],true);
        number(c,109,y+2,value);
        constexpr unsigned percent[]={67,35,16,8,4,98,97};
        for(int row=0;row<7;row++) for(int x=0;x<7;x++)
            if(percent[row] & (1<<x)) c.fill(111+x,y+row+2,1,1,ink);
        bar(c,44,y+15,73,value,value==100?0xFFA430:0x29BDAE);
    }
}

template<class Canvas>
void journalPage(Canvas& c,const History& h,int page)
{
    if(page==pages-2)
    {
        text(c,68,35,"Walks by place",pine,true);
        for(int i=0;i<3;i++)
        {
            int y=53+29*i;
            label(c,17,y,walk::trips[i].title);
            number(c,117,y,h.destinations[i]);
            c.fill(17,y+15,100,1,0xF3D9B3);
        }
    }
    else if(page==pages-1)
    {
        label(c,17,34,"Games",true,pine);
        number(c,118,34,h.arcade.total());
        constexpr std::string_view labels[]={"Catch","Bone","Memory","Run"};
        label(c,60,48,"Plays");
        label(c,95,48,"Best");
        for(int i=0;i<4;i++)
        {
            int y=61+i*16;
            auto record=h.arcade.games[i];
            label(c,17,y,labels[i],true);
            if(record.plays<10000 && record.best<10000)
            {
                number(c,87,y,record.plays);
                if(record.plays) number(c,117,y,record.best);
                else label(c,110,y,"-");
            }
            else
            {
                number(c,118,y,record.plays);
                number(c,118,y+8,record.best);
            }
        }
        text(c,68,127,"Fewest tries wins",pine);
    }
    else
    {
        constexpr std::string_view topics[]={"Food and drink","Daily fun","Rest and care"};
        constexpr std::string_view names[]={"Meals","Treats","Drinks","Baths","Walks","Training",
                                            "Naps","Bedtimes","Checkups"};
        text(c,68,35,topics[page],pine,true);
        for(int j=0;j<3;j++)
        {
            const int i=3*page+j,y=48+30*j;
            c.sprite({i*24,40,24,24},17,y);
            const bool wide=h.totals[i]>=1000;
            label(c,46,y+(wide?2:8),names[i]);
            number(c,117,y+(wide?14:8),h.totals[i]);
            c.fill(46,y+24,71,1,0xF3D9B3);
        }
    }
    c.sprite({130,1,6,10},33,140,true);
    c.sprite({130,1,6,10},96,140);
    for(int j=0;j<pages;j++) c.dot(46+11*j,145,j==page?0xF9AC2A:0xE9D1A8);
}

template<class Canvas>
void draw(Canvas& c,Canvas& puppy,Canvas& trainingArt,const Adoption& game,const home::Menu& menu)
{
    const auto& browser=menu.browser();
    const auto& n=game.profile.needs;
    if(menu.phase()==home::Phase::Menu) menuPage(c,int(browser.section));
    else
    {
        notebook(c,sections[int(browser.section)]);
        switch(browser.section)
        {
        case Section::Needs: needsPage(c,n); break;
        case Section::Profile: profilePage(c,puppy,game); break;
        case Section::Tricks: tricksPage(c,trainingArt,n); break;
        case Section::Journal: journalPage(c,n.history,browser.page); break;
        }
    }
    if(menu.held()) c.fill(17,154,100*menu.held()/home::Menu::holdMs,2,0xFF9860);
}
}
