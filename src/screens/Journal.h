#pragma once
#include "Life.h"
#include "Games.h"
#include <array>
#include <limits>
#include <string_view>

namespace journal
{
enum class Section { Needs, Profile, Tricks, Journal };
enum class Event { Meal, Treat, Drink, Bath, Walk, Training, Nap, Bedtime, Checkup, Count };
constexpr int pages=5;
using life::day;
using life::youngDays;
using life::adultDays;
static_assert(youngDays<adultDays);

struct History : life::World
{
    std::array<std::uint32_t,int(Event::Count)> totals{};
    std::array<std::uint32_t,3> destinations{};
    bool migrated=false;
    games::Records arcade;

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
