#pragma once
#include <algorithm>
#include <cstdint>

namespace slumber
{
enum class Action { Nap, Bedtime, Wake };
enum class State { Awake, Sleeping, Waking };
using Seconds=std::uint32_t;
struct Plan { Seconds seconds; int energy,happiness,health; };
constexpr Plan nap{5*60,25,3,0}, bedtime{8*3600,100,5,4};
constexpr unsigned settleMs=5600, wakeMs=4660, awakeMs=1760;

// UTC seconds (2000 through 2099). Zero denotes an unset RTC.
constexpr Seconds timestamp(std::int64_t raw)
{
    return raw>=946684800 && raw<4102444800LL ? Seconds(raw):0;
}

struct Rest
{
    Action type=Action::Nap;
    State state=State::Awake;
    Seconds started=0,last=0,credited=0;
    Plan plan() const { return type==Action::Bedtime?bedtime:nap; }
    void start(Action kind,Seconds now)
    {
        type=kind;
        state=State::Sleeping;
        started=last=timestamp(now);
        credited=0;
    }

    // Pay only the difference between two cumulative targets. Fractional
    // progress survives frequent ticks, shutdowns and repeated loads.
    template<class Needs>
    void credit(Needs& needs,Seconds now,Seconds delta)
    {
        if(state!=State::Sleeping) return;
        now=timestamp(now);
        const auto p=plan();
        if(now && !last) started=last=now;
        last=std::max(now,last);
        const Seconds next=credited+delta;
        auto increment=[&](int amount){
            return int(next*amount/p.seconds)-int(credited*amount/p.seconds);
        };
        needs.energy=needs.energy.get()+increment(p.energy);
        needs.happiness=needs.happiness.get()+increment(p.happiness);
        needs.health=needs.health.get()+increment(p.health);
        credited=next;
        if(credited==p.seconds) state=State::Waking;
    }
};
}
