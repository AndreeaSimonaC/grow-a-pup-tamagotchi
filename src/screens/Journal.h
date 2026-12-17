#pragma once
#include "SleepState.h"
#include "Games.h"
#include <array>
#include <limits>
#include <string_view>

namespace journal
{
enum class Section { Needs, Profile, Tricks, Journal };
enum class Event { Meal, Treat, Drink, Bath, Walk, Training, Nap, Bedtime, Checkup, Count };
constexpr int pages=4;
constexpr unsigned day=86400, youngDays=14, adultDays=60;
static_assert(youngDays<adultDays);

struct History
{
    std::array<std::uint32_t,int(Event::Count)> totals{};
    slumber::Seconds since=0, last=0;
    bool migrated=false;
    games::Records arcade;

    void observe(slumber::Seconds now)
    {
        if(!slumber::timestamp(now)) return;
        if(!since) since=now;
        last=std::max(last,now);
    }
    unsigned days() const { return (last-since)/day; }
    std::string_view stage() const
    {
        return days()<youngDays?"Puppy":days()<adultDays?"Young Dog":"Adult";
    }
    void record(Event event)
    {
        auto& count=totals[int(event)];
        if(count<std::numeric_limits<std::uint32_t>::max()) ++count;
    }
};

struct Browser
{
    Section section=Section::Needs;
    int page=0;
    void move(int direction,bool reading)
    {
        if(!reading) section=Section((int(section)+4+direction)%4);
        else if(section==Section::Journal) page=(page+pages+direction)%pages;
    }
};
}
