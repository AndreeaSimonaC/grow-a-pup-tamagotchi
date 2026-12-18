#pragma once
#include "VetCare.h"
#include "Training.h"
#include "Journal.h"
#include "SleepState.h"
#include "WalkState.h"
#include <algorithm>
#include <string_view>

namespace home
{
struct Percent
{
    constexpr Percent(int n) : value(std::clamp(n,0,100)) {}
    constexpr int get() const { return value; }
private:
    int value;
};

struct Time
{
    int hour = 0, minute = 0;
    bool daylight() const { return hour >= 6 && hour < 18; }
};

struct Clock
{
    virtual ~Clock() = default;
    virtual Time localTime() const = 0;
    virtual slumber::Seconds utcSeconds() const = 0;
};

enum class FoodItem { Kibble, Treat, Water };
enum class Phase { Menu, Animation, Result, Reading };
using FoodPhase = Phase;
enum class BathAction { Wash, Brush, Dry };
struct Treatment
{
    unsigned durationMs;
    int hygiene, happiness;
    std::string_view label, message;
};
inline constexpr Treatment treatments[] = {
    {5600,35,5,"WASH","Squeaky clean!"},
    {4200,10,8,"BRUSH","So fluffy!"},
    {4400,0,4,"DRY","All dry!"}
};
inline constexpr unsigned alreadyDryMs=1800, groomingMs=30000;

struct Serving
{
    unsigned durationMs;
    int satiety, happiness, hydration;
    std::string_view message, refusal;
};

inline constexpr Serving servings[] = {
    {4000,  35,  5,  0, "Yummy!", "Not hungry!"},
    {3000,   5, 15,  0, "Happy pup!", "No more treats!"},
    {3800,   0,  3, 40, "All refreshed!", "Not thirsty!"}
};

struct Appetite
{
    static constexpr int full = 90, snackSatisfied = 75, hydrated = 85;
    static constexpr unsigned snackWindowMs = 60000;
    static constexpr int snackLimit = 2;
    static constexpr unsigned refusalMs = 2400;

    // Age the last successful snacks even when the player is back in Home.
    unsigned ages[snackLimit]{};
    int count = 0;
    void tick(unsigned dt)
    {
        int kept=0;
        for (int i=0;i<count;++i)
            if (dt < snackWindowMs-ages[i]) ages[kept++]=ages[i]+dt;
        count=kept;
    }

    void recordSnack()
    {
        if (count==snackLimit)
        {
            for (int i=1;i<count;++i) ages[i-1]=ages[i];
            --count;
        }
        ages[count++]=0;
    }

    template<class Needs>
    bool refuses(FoodItem item, const Needs& needs) const
    {
        switch (item)
        {
        case FoodItem::Kibble: return needs.satiety.get()>=full;
        case FoodItem::Treat: return count>=snackLimit && needs.satiety.get()>=snackSatisfied;
        case FoodItem::Water: return needs.hydration.get()>=hydrated;
        }
        return false;
    }
};
struct Needs
{
    Percent satiety{65};
    Percent happiness{85};
    Percent energy{70};
    Percent hygiene{90};
    Percent health{100};
    Percent hydration{50};
    vet::Condition condition=vet::Condition::Healthy;
    bool wet=false;
    unsigned groomedMs=0;
    slumber::Rest rest;
    journal::History history;
    std::array<Percent,4> mastery{{0,0,0,0}};

    Appetite appetite;
    void advance(slumber::Seconds now,unsigned dt=0)
    {
        const auto previous=history.last;
        const bool running=history.origin!=life::day || previous || rest.state==slumber::State::Sleeping;
        const auto elapsed=history.advanceClock(now,running?dt:0);
        // Short cosmetic and snack timers use real milliseconds.
        const unsigned realMs=previous && !dt && history.last>previous?
            std::min(history.last-previous,60u)*1000:dt;
        appetite.tick(realMs);
        groomedMs-=std::min(realMs,groomedMs);
        if(!elapsed) return;
        const auto asleep=rest.state==slumber::State::Sleeping?
            unsigned(std::min<life::Seconds>(elapsed,rest.plan().seconds-rest.credited)):0;
        rest.credit(*this,history.last,asleep);
        const auto awake=elapsed-asleep;
        auto consume=[&](int i,Percent& value,life::Drain rate,life::Seconds seconds)
        {
            auto units=history.fractions[i]+seconds*rate.perDay;
            history.fractions[i]=unsigned(units%life::day);
            auto available=std::max(0,value.get()-rate.floor);
            value=value.get()-int(std::min<life::Seconds>(available,units/life::day));
        };
        consume(0,satiety,life::food,elapsed);
        consume(1,hydration,life::water,elapsed);
        consume(2,happiness,life::joy,awake);
        consume(3,hygiene,life::cleanliness,elapsed);
        consume(4,energy,life::stamina,awake);
    }
};

enum class Activity { Food, Bath, Games, Walk, Vet, Training, Sleep, Status };
inline constexpr std::string_view titles[] = {
    "FOOD","BATH","GAMES","WALK","VET","TRAINING","SLEEP","STATUS"
};

class Menu
{
public:
    static constexpr unsigned holdMs = 700;
    Activity selected() const { return Activity(index_); }
    int page() const { return index_ / 4; }
    bool inside() const { return inside_; }
    unsigned held() const { return held_; }

    unsigned idle() const { return idle_; }
    bool thirsty() const { return thirsty_; }
    bool settings() const { return settings_; }
    life::Speed choice(const Needs& n) const { return life::Speed((int(n.history.speed)+offset_)%3); }
    bool inFood() const { return inside_ && selected()==Activity::Food; }
    bool inBath() const { return inside_ && selected()==Activity::Bath; }
    bool inVet() const { return inside_ && selected()==Activity::Vet; }
    bool inGames() const { return inside_ && selected()==Activity::Games; }
    const games::Session& play() const { return play_; }
    bool inStatus() const { return inside_ && selected()==Activity::Status; }
    const journal::Browser& browser() const { return browser_; }
    bool inSleep() const { return inside_ && selected()==Activity::Sleep; }
    slumber::Action sleepAction() const { return sleepAction_; }
    bool resting() const { return inSleep() && phase_==Phase::Animation && !refused_ && !waking_; }
    bool waking() const { return inSleep() && phase_==Phase::Animation && waking_; }
    bool settled() const { return resting() && elapsed_>=slumber::settleMs; }
    void resumeSleep(Needs& needs,slumber::Seconds now)
    {
        needs.advance(now);
        if(needs.rest.state==slumber::State::Awake) return;
        index_=int(Activity::Sleep);
        inside_=true;
        refused_=false;
        cancelPress();
        sleepAction_=needs.rest.type;
        waking_=needs.rest.state==slumber::State::Waking;
        enter(Phase::Animation);
        if(!waking_) elapsed_=slumber::settleMs;
    }
    bool inTraining() const { return inside_ && selected()==Activity::Training; }
    const training::Lesson& lesson() const { return lesson_; }
    bool inWalk() const { return inside_ && selected()==Activity::Walk; }
    const walk::Outing& outing() const { return outing_; }
    bool interactive() const { return inGames() || inStatus() || inSleep() || inTraining() || inWalk() || inFood() || inBath() || inVet(); }
    vet::Action vetAction() const { return vet_; }
    const vet::Care& care() const { return care_; }
    BathAction bathAction() const { return bath_; }
    const Treatment& treatment() const { return treatments[int(bath_)]; }
    FoodItem foodItem() const { return food_; }
    Phase phase() const { return phase_; }
    const Serving& serving() const { return servings[int(food_)]; }
    bool refused() const { return refused_; }
    unsigned duration() const
    {
        if (inSleep()) return refused_?slumber::awakeMs:waking_?slumber::wakeMs:slumber::settleMs;
        if (inGames()) return refused_?games::sleepyMs:~0u;
        if (inTraining()) return lesson_.duration();
        if (inWalk()) return refused_?walk::sleepyMs:walk::lengthMs;
        if (inVet()) return care_.duration;
        if (inBath()) return refused_ ? alreadyDryMs : treatment().durationMs;
        return refused_ ? Appetite::refusalMs : serving().durationMs;
    }
    unsigned elapsed() const { return elapsed_; }

    void move(int direction)
    {
        if(settings_) { if(!holding_) offset_=(offset_+direction+3)%3; return; }
        if(settled() && !holding_) { settings_=true; return; }
        if (!inside_) index_ = (index_ + direction + 8) % 8;
        else if (inGames() && !holding_)
        {
            if(phase_==Phase::Menu) play_.select(direction);
            else if(phase_==Phase::Animation && !refused_) play_.move(direction);
        }
        else if (inStatus() && !holding_) browser_.move(direction,phase_==Phase::Reading);
        else if (inSleep() && !holding_ && phase_==Phase::Menu)
            sleepAction_=slumber::Action((int(sleepAction_)+direction+3)%3);
        else if (inTraining() && !holding_ && phase_==Phase::Menu) lesson_.select(direction);
        else if (inWalk() && !holding_)
        {
            if (phase_==Phase::Menu) outing_.select(direction);
            else if (phase_==Phase::Animation && !refused_) outing_.steer(direction);
        }
        else if (inVet() && !holding_ && phase_==Phase::Menu)
            vet_=vet::Action((int(vet_)+direction+4)%4);
        else if (inBath() && !holding_ && phase_==Phase::Menu)
            bath_=BathAction((int(bath_)+direction+3)%3);
        else if (inFood() && !holding_)
        {
            if (phase_ == Phase::Menu)
                food_ = FoodItem((int(food_) + direction + 3) % 3);
        }
    }

    void press()
    {
        if (!inside_)
        {
            inside_ = true;
            food_ = FoodItem::Kibble;
            enter(Phase::Menu);
        }
        else if(inGames() && !holding_)
        {
            // A press begun during a flip or shuffle cannot confirm a later choice.
            gameEdge_=phase_==Phase::Animation && !refused_ && play_.ready();
            holding_=true;
        }
        else if (phase_ != Phase::Animation || settled() || inTraining() || (inWalk() && !refused_)) holding_ = true;
    }

    void cancelPress() { holding_ = false; held_ = 0; }

    void back()
    {
        cancelPress();
        if(settings_) { settings_=false; offset_=0; return; }
        if (interactive() && phase_ != Phase::Menu)
        {
            if (inGames() || inTraining() || phase_ != Phase::Animation) enter(Phase::Menu);
        }
        else inside_ = false;
    }

    void release(Needs& needs,slumber::Seconds now=0)
    {
        if (!holding_) return;
        cancelPress();
        if (!interactive()) return;
        needs.advance(now);
        if(settings_)
        {
            needs.history.speed=choice(needs);
            settings_=false;
            offset_=0;
            return;
        }
        if(inGames())
        {
            if(phase_==Phase::Result) enter(Phase::Menu);
            else if(phase_==Phase::Menu)
            {
                refused_=needs.energy.get()<games::minEnergy;
                if(!refused_)
                {
                    if(!seeded_)
                    {
                        play_.random.seed=1u | (0x75b13du+unsigned(needs.history.arcade.total())*2654435761u);
                        seeded_=true;
                    }
                    play_.begin();
                }
                enter(Phase::Animation);
            }
            else if(gameEdge_) play_.ok();
            return;
        }
        if (inStatus())
        {
            if(phase_==Phase::Menu)
            {
                browser_.page=0;
                enter(Phase::Reading);
            }
            else if(browser_.section==journal::Section::Profile) settings_=true;
            return;
        }
        if (inSleep() && phase_!=Phase::Result)
        {
            if(settled())
            {
                needs.rest.state=slumber::State::Waking;
                waking_=true;
            }
            else if(phase_==Phase::Menu)
            {
                waking_=false;
                refused_=sleepAction_==slumber::Action::Wake;
                if(!refused_) needs.rest.start(sleepAction_,needs.history.last);
            }
            enter(Phase::Animation);
            return;
        }
        if (inTraining() && phase_==Phase::Animation)
        {
            if (lesson_.cue(elapsed_)) elapsed_=0;
            return;
        }
        if (inWalk() && phase_==Phase::Animation) outing_.react(elapsed_);
        if (phase_ == Phase::Menu)
        {
            if (inTraining())
            {
                lesson_.begin(needs.energy.get(),needs.mastery[int(lesson_.trick)].get());
                refused_=lesson_.step==training::Step::Sleepy;
            }
            else if (inWalk())
            {
                outing_.begin();
                thirsty_=needs.hydration.get()<=life::thirsty;
                refused_=thirsty_ || needs.energy.get()<walk::minimumEnergy;
            }
            else if (inVet())
            {
                care_=vet::plan(vet_,needs.condition,needs.energy.get());
                refused_=!care_.needed;
            }
            else refused_ = inBath() ? bath_==BathAction::Dry && !needs.wet : needs.appetite.refuses(food_,needs);
            enter(Phase::Animation);
        }
        else if (phase_ == Phase::Result) enter(Phase::Menu);
    }

    void tick(unsigned dt, Needs& needs,slumber::Seconds now=0)
    {
        needs.advance(now,dt);
        if(!inside_) idle_+=dt;
        if (holding_ && (held_ += dt) >= holdMs)
        {
            back();
            return;
        }
        if (!interactive()) return;
        if (inWalk() && phase_==Phase::Animation) outing_.tick(dt,elapsed_);
        if (resting())
        {
            elapsed_=std::min(elapsed_+dt,3600000000u);
            if(needs.rest.state==slumber::State::Waking)
            {
                cancelPress();
                settings_=false;
                offset_=0;
                waking_=true;
                enter(Phase::Animation);
            }
            return;
        }
        elapsed_ += dt;
        if(inGames() && phase_==Phase::Animation)
        {
            if(refused_)
            {
                if(elapsed_>=games::sleepyMs) { cancelPress(); enter(Phase::Menu); }
                return;
            }
            play_.tick(dt);
            // Defer finalization while an exit hold is being resolved.
            if(!play_.done || holding_) return;
            auto result=play_.kind==games::Kind::Memory?play_.cards.attempts:unsigned(play_.score);
            needs.history.arcade.complete(play_.kind,result);
            needs.happiness=needs.happiness.get()+games::joy;
            needs.energy=needs.energy.get()-games::cost;
            return enter(Phase::Result);
        }
        if (phase_ != Phase::Animation || elapsed_ < duration()) return;

        if (inSleep())
        {
            if(refused_) return enter(Phase::Menu);
            if(needs.rest.credited==needs.rest.plan().seconds)
                needs.history.record(needs.rest.type==slumber::Action::Nap?
                                     journal::Event::Nap:journal::Event::Bedtime);
            needs.rest={};
        }
        else if (inTraining())
        {
            cancelPress();
            if (refused_) return enter(Phase::Menu);
            lesson_.reward(needs);
            if(!lesson_.practice) needs.history.record(journal::Event::Training);
        }
        else if (inWalk())
        {
            cancelPress();
            if (refused_) return enter(Phase::Menu);
            needs.history.record(journal::Event::Walk);
            auto& visits=needs.history.destinations[int(outing_.place)];
            if(visits<UINT32_MAX) ++visits;
            const auto& delta=outing_.trip();
            needs.happiness=needs.happiness.get()+delta.happiness;
            needs.energy=needs.energy.get()+delta.energy;
            needs.health=needs.health.get()+delta.health;
            needs.hygiene=needs.hygiene.get()+delta.hygiene;
        }
        else if (inVet())
        {
            if (refused_) return enter(Phase::Menu);
            if(vet_==vet::Action::Checkup) needs.history.record(journal::Event::Checkup);
            needs.condition=care_.after;
            needs.health=needs.health.get()+care_.health;
            needs.energy=needs.energy.get()+care_.energy;
            needs.happiness=needs.happiness.get()+care_.happiness;
        }
        else if (inBath())
        {
            if (refused_) return enter(Phase::Menu);
            if(bath_==BathAction::Wash) needs.history.record(journal::Event::Bath);
            needs.hygiene=needs.hygiene.get()+treatment().hygiene;
            needs.happiness=needs.happiness.get()+treatment().happiness;
            if (bath_==BathAction::Brush) needs.groomedMs=groomingMs;
            else
            {
                needs.wet=bath_==BathAction::Wash;
                needs.groomedMs=0;
            }
        }
        else if (!refused_)
        {
            constexpr journal::Event served[]={journal::Event::Meal,journal::Event::Treat,journal::Event::Drink};
            needs.history.record(served[int(food_)]);
            const auto& delta = serving();
            needs.satiety = needs.satiety.get() + delta.satiety;
            needs.happiness = needs.happiness.get() + delta.happiness;
            needs.hydration = needs.hydration.get() + delta.hydration;
            if (food_==FoodItem::Treat) needs.appetite.recordSnack();
        }
        enter(Phase::Result);
    }
private:
    void enter(Phase phase)
    {
        if (phase == Phase::Menu) refused_ = false;
        phase_ = phase;
        elapsed_ = 0;
    }

    games::Session play_;
    bool gameEdge_=false, seeded_=false;
    journal::Browser browser_;
    FoodItem food_ = FoodItem::Kibble;
    slumber::Action sleepAction_=slumber::Action::Nap;
    bool waking_=false;
    training::Lesson lesson_;
    walk::Outing outing_;
    vet::Action vet_=vet::Action::Checkup;
    vet::Care care_{};
    BathAction bath_=BathAction::Wash;
    Phase phase_ = Phase::Menu;
    bool settings_=false, thirsty_=false;
    int offset_=0;
    unsigned idle_=0;
    bool refused_ = false;
    unsigned elapsed_ = 0;
    int index_ = 0;
    bool inside_ = false, holding_ = false;
    unsigned held_ = 0;
};
}
