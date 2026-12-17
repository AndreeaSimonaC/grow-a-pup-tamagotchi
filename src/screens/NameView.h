#pragma once
#include "NameScreen.h"

namespace naming
{
// Project-local 5 by 7 pixel lettering. Each byte describes a column, bit 0 at the top.
inline constexpr unsigned char glyphs[][5] = {
    {126,9,9,9,126},{127,73,73,73,54},{62,65,65,65,34},{127,65,65,34,28},
    {127,73,73,73,65},{127,9,9,9,1},{62,65,73,73,122},{127,8,8,8,127},
    {0,65,127,65,0},{32,64,65,63,1},{127,8,20,34,65},{127,64,64,64,64},
    {127,2,12,2,127},{127,4,8,16,127},{62,65,65,65,62},{127,9,9,9,6},
    {62,65,81,33,94},{127,9,25,41,70},{38,73,73,73,50},{1,1,127,1,1},
    {63,64,64,64,63},{31,32,64,32,31},{63,64,56,64,63},{99,20,8,20,99},
    {3,4,120,4,3},{97,81,73,69,67},
    {32,84,84,84,120},{127,72,68,68,56},{56,68,68,68,40},{56,68,68,72,127},
    {56,84,84,84,24},{8,126,9,1,2},{12,82,82,82,62},{127,8,4,4,120},
    {0,68,125,64,0},{32,64,68,61,0},{127,16,40,68,0},{0,65,127,64,0},
    {124,4,56,4,120},{124,8,4,4,120},{56,68,68,68,56},{126,18,18,18,12},
    {12,18,18,18,126},{124,8,4,4,8},{72,84,84,84,36},{4,63,68,64,32},
    {60,64,64,32,124},{28,32,64,32,28},{60,64,48,64,60},{68,40,16,40,68},
    {12,80,80,80,60},{68,100,84,76,68},{8,8,8,8,8},{0,0,0,0,0}
};

template<class Canvas>
void text(Canvas& c, int center, int y, std::string_view s, unsigned color, bool bold=false)
{
    int step = bold ? 7 : 6;
    int x = center - int(s.size())*step/2;
    for (char ch : s)
    {
        int i = ch>='A' && ch<='Z' ? ch-'A' : ch>='a' && ch<='z' ? ch-'a'+26 : ch=='-' ? 52 : 53;
        for (int col=0; col<5; ++col)
            for (int row=0; row<7; ++row)
                if (glyphs[i][col] & (1<<row)) c.fill(x+col,y+row,1+bold,1,color);
        x += step;
    }
}

template<class Canvas>
void pill(Canvas& c, int x, int y, int width, int height, unsigned color)
{
    c.fill(x+4,y,width-8,height,color);
    c.fill(x+2,y+1,width-4,height-2,color);
    c.fill(x+1,y+2,width-2,height-4,color);
    c.fill(x,y+4,width,height-8,color);
}

template<class Canvas>
void draw(Canvas& c, const Adoption& game)
{
    constexpr unsigned ink=0x47291D, cream=0xFFF2D6, pine=0x1A756B, yellow=0xFFCA50;
    bool home = game.page == Adoption::Page::Home;
    const auto& n = game.name;
    c.clear(cream);
    pill(c,11,5,106,17,0x114F49);
    pill(c,11,3,106,17,pine);
    text(c,64,8,home ? "HOME" : "NAME YOUR PUP",cream);
    c.sprite({184,72,16,16},8,54);
    c.sprite({184,72,16,16},104,54);
    c.sprite({200,72,14,14},92,28);
    game.puppy.drawPuppy(c,-7);
    if (home)
    {
        text(c,64,105,game.profile.name,ink,true);
        return;
    }
    pill(c,8,96,112,20,n.invalid ? 0xD35750 : 0xBC8959);
    pill(c,10,98,108,16,0xFFFCF1);
    if (n.invalid) text(c,64,102,"Enter a name",0xA23832);
    else
    {
        text(c,62,102,n.draft,ink,true);
        if (n.cursorMs<500) c.fill(63+(int(n.draft.size())*7+1)/2,101,2,10,pine);
    }
    if (n.selector)
    {
        c.sprite({160,72,12,16},4,119);
        c.sprite({172,72,12,16},112,119);
        text(c,29,123,n.label((n.index+NameScreen::done)%(NameScreen::done+1)),ink);
        text(c,99,123,n.label((n.index+1)%(NameScreen::done+1)),ink);
        pill(c,45,118,38,17,yellow);
        text(c,64,123,n.label(n.index),ink,true);
        text(c,64,137,"OK selects",ink);
        text(c,64,149,"Hold OK to go back",pine);
    }
    else
    {
        text(c,64,121,"Tab for picker",pine);
        pill(c,5,137,55,18,0xF5D7AB);
        pill(c,64,137,59,18,yellow);
        text(c,33,142,"Esc Back",ink);
        text(c,94,142,"Enter OK",ink);
    }
}
}
