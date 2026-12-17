#pragma once
#include <algorithm>
#include <array>
#include <string_view>

namespace training
{
enum class Trick { Sit, Down, Stay, Fetch };
enum class Step { Ready, Hold, Perform, Sleepy };
constexpr std::string_view names[]={"SIT","DOWN","STAY","FETCH"};
constexpr std::string_view commands[]={"SIT!","DOWN!","STAY!","FETCH!"};
constexpr std::string_view praise[]={"Good sit!","Good down!","Good stay!","Great fetch!"};
constexpr int minEnergy=8, cost=2, joy=3, gain=5;
constexpr unsigned windowStart=1400, windowEnd=3600, hesitation=900;
constexpr unsigned length[]={2120,3280,1200,5300};

struct Lesson
{
    Trick trick=Trick::Sit;
    Step step=Step::Ready;
    bool unsure=false, practice=false;
    int earned=0;

    void select(int d) { trick=Trick((int(trick)+4+d)%4); }
    void begin(int energy,int skill)
    {
        step=energy<minEnergy?Step::Sleepy:Step::Ready;
        // A predictable mix of quick responses and curious pauses.
        const int round=skill/gain;
        unsure=skill<35 ? round%2==0 : skill<75 && round%5==0;
        practice=false;
        earned=0;
    }
    bool cue(unsigned t)
    {
        if (step==Step::Ready)
            step=trick==Trick::Stay?Step::Hold:Step::Perform;
        else if (step==Step::Hold && t>=windowStart && t<=windowEnd)
            step=Step::Perform;
        else return false;
        return true;
    }
    unsigned delay() const { return unsure && trick!=Trick::Stay ? hesitation:0; }
    unsigned duration() const
    {
        if (step==Step::Sleepy) return 1850;
        if (step==Step::Ready) return ~0u;
        if (step==Step::Hold) return windowEnd+1;
        return length[int(trick)]+delay();
    }
    template<class Needs>
    void reward(Needs& needs)
    {
        practice=step==Step::Hold;
        auto& skill=needs.mastery[int(trick)];
        earned=std::min(practice?2:gain,100-skill.get());
        skill=skill.get()+earned;
        needs.happiness=needs.happiness.get()+joy;
        if (!practice) needs.energy=needs.energy.get()-cost;
    }
};
}
