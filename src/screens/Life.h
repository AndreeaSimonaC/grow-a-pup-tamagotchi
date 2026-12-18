#pragma once
#include "SleepState.h"
#include <array>

namespace life
{
using Seconds=std::uint64_t;
constexpr unsigned day=86400, seasonDays=14, youngDays=14, adultDays=42;
constexpr int thirsty=20, waterHint=30, tired=25, hungry=30, dirty=35, lonely=50;
struct Drain { unsigned perDay; int floor; };
constexpr Drain food{25,20}, water{30,18}, joy{12,45}, cleanliness{15,22}, stamina{36,18};
enum class Speed { Real, Cozy, Fast };
enum class Period { Morning, Day, Evening, Night };
enum class Season { Spring, Summer, Autumn, Winter };
constexpr unsigned factors[]={1,6,24};
constexpr Period period(unsigned hour)
{
    return hour<6 || hour>=22?Period::Night:hour<12?Period::Morning:hour<18?Period::Day:Period::Evening;
}

struct World
{
    Speed speed=Speed::Cozy;
    slumber::Seconds since=0,last=0;
    Seconds age=0;
    unsigned origin=day; // Unset until adoption or first launch after migration.
    std::array<unsigned,5> fractions{};
    unsigned liveMs=0;
    unsigned days() const { return unsigned(age/day); }
    unsigned time() const { return unsigned((origin+age)%day); }
    Period light() const { return period(time()/3600); }
    Season season() const { return Season(days()/seasonDays%4); }
    void initialize(unsigned localSeconds,slumber::Seconds now)
    {
        if(origin!=day) return;
        auto offline=last && now>last?now-last:0;
        origin=unsigned((localSeconds+day-(age+Seconds(offline)*factors[int(speed)])%day)%day);
    }

    // One high-water mark for both online and offline processing.
    Seconds advanceClock(slumber::Seconds now,unsigned dt)
    {
        now=slumber::timestamp(now);
        unsigned elapsed=0;
        if(now)
        {
            if(!since) since=last=now;
            elapsed=std::max(now,last)-last;
            last+=elapsed;
            liveMs=0;
        }
        else
        {
            auto ms=Seconds(liveMs)+dt;
            elapsed=unsigned(ms/1000);
            liveMs=unsigned(ms%1000);
            if(last) last=unsigned(std::min<Seconds>(4102444799u,Seconds(last)+elapsed));
        }
        Seconds delta=Seconds(elapsed)*factors[int(speed)];
        age+=delta;
        return delta;
    }
};
}
