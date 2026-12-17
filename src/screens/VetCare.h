#pragma once
#include <string_view>

namespace vet
{
enum class Condition { Healthy, Sick, Injured, Recovering };
enum class Action { Checkup, Medicine, Treatment, Recovery };
constexpr std::string_view labels[]={"CHECKUP","MEDICINE","TREATMENT","RECOVERY"};

struct Care
{
    unsigned duration;
    std::string_view message;
    bool needed;
    Condition after;
    int health=0, energy=0, happiness=0;
};

// Snapshot a single visit on release. Only an explicit condition enables care.
inline Care plan(Action action, Condition state, int energy)
{
    using C=Condition;
    switch (action)
    {
    case Action::Checkup:
    {
        constexpr std::string_view findings[]={"Looking great!","Needs some rest!","A sore paw!","On the mend!"};
        return {5200,findings[int(state)],true,state,0,0,2};
    }
    case Action::Medicine:
        if (state!=C::Sick) return {1850,"No medicine needed!",false,state};
        return {4100,"Feeling better!",true,C::Recovering,12};
    case Action::Treatment:
        if (state!=C::Injured) return {1850,"No boo-boos!",false,state};
        return {4500,"All patched up!",true,C::Recovering,10};
    case Action::Recovery:
        // A single healing bonus after care. Ordinary naps only restore energy.
        if (state==C::Recovering) return {6900,"Feeling stronger!",true,C::Healthy,5,12,2};
        if (energy>=100) return {1850,state==C::Healthy?"Feeling great!":"Well rested!",false,state};
        return {6900,"Rested and happy!",true,state,0,12,2};
    }
    return {};
}
}
