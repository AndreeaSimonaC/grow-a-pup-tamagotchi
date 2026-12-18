#pragma once
#include "Life.h"

namespace life
{
// Apply before characters and UI so eyes, gear and meters keep their contrast.
template<class Canvas>
void ambience(Canvas& c,const World& world,unsigned ms,bool outdoors)
{
    if(world.origin==day) return;
    const auto season=int(world.season()), periodIndex=int(world.light());
    constexpr unsigned sky[]={0xFFDC94,0xFFF9CA,0xE55662,0x162365};
    constexpr unsigned light[]={36,0,66,136};
    constexpr unsigned leaves[]={0xFF92A0,0xFFE270,0xFF8733,0xEFFAFF};
    constexpr unsigned tint[]={0x84EA90,0xFFCE49,0xF47926,0xAEDFFF};
    constexpr int opacity[]={18,36,96,98};
    int left=outdoors?0:30, top=outdoors?0:31;
    int width=outdoors?128:32, height=outdoors?160:35;
    if(!outdoors)
        c.tint(0,20,128,106,sky[periodIndex],light[periodIndex]/2);
    // Keep the curtains and central window rail out of the outdoor tint.
    for(int i=0;i<(outdoors?1:2);++i)
    {
        int x=left+i*20,w=outdoors?128:(i?10:15);
        c.tint(x,top+height/2,w,height-height/2,tint[season],opacity[season]);
        c.tint(x,top,w,height,sky[periodIndex],light[periodIndex]);
    }
    if(!outdoors)
    {
        // A tiny seasonal sprig in the visible corner of the left pane.
        constexpr unsigned foliage[]={0x56B95C,0x269453,0xE97729,0xEDF9FF};
        const auto color=foliage[season];
        c.fill(31,60,3,6,0x83533A);
        c.fill(30,58,8,4,color);
        c.fill(31,56,5,3,color);
        c.fill(35,59,5,3,color);
        c.fill(31,58,2,2,leaves[season]);
        c.fill(34,56,2,1,leaves[season]);
        if(season==3) c.fill(31,64,10,2,0xC0EFFA);
        unsigned sun=periodIndex==3?0xFFF7D6:periodIndex==2?0xFFAE66:0xFFE782;
        c.fill(38,33,5,7,sun);
        c.fill(37,34,7,5,sun);
        if(periodIndex==3) c.fill(40,33,4,5,0x354783);
    }
    for(int i=0;i<(outdoors?9:6);++i)
    {
        unsigned t=ms/(season==2?93:148)+i*37;
        int x=left+(i*29+int(t/4))%(width-3);
        int y=top+int(t%(height-3));
        if(!outdoors && (x>42 || (y<42 && x>=35))) continue;
        c.fill(x,y,2,1,leaves[season]);
        if(season!=1) c.fill(x+1,y+1,season==2?2:1,1,leaves[season]);
    }
}
}
