#pragma once
#include "PuppyMotion.h"
#include <array>
#include <cstdint>
#include <limits>
#include <string_view>

namespace games
{
enum class Kind { Catch, Bone, Memory, Run };
constexpr std::string_view names[]={"Catch the Ball","Find the Bone","Memory Paws","Puppy Run"};
constexpr int targets[]={5,3,2,9};
constexpr int minEnergy=8, joy=8, cost=3;
constexpr unsigned sleepyMs=1850, stepMs=10;

struct Record
{
    std::uint32_t plays=0, best=0;
};
struct Records
{
    std::array<Record,4> games{};
    std::uint64_t total() const
    {
        std::uint64_t sum=0;
        for(auto g:games) sum+=g.plays;
        return sum;
    }
    void complete(Kind kind,std::uint32_t value)
    {
        auto& r=games[int(kind)];
        if(!r.plays || (kind==Kind::Memory?value<r.best:value>r.best)) r.best=value;
        if(r.plays<UINT32_MAX) ++r.plays;
    }
};

struct Random
{
    std::uint32_t seed=0x75b13d;
    int pick(int n)
    {
        seed^=seed<<13;
        seed^=seed>>17;
        seed^=seed<<5;
        return int(seed%unsigned(n));
    }
};

struct Jump
{
    int ms=1600;
    void start() { if(ms>=1100) ms=0; }
    void tick() { ms=std::min(ms+10,1600); }
    int lift() const { return pup::spring(ms*3/4,19); }
};

struct Catch
{
    static constexpr int interval=3000;
    int lane=1,x=64,target=0,ball=0,t=0;
    int direction=0,distance=0;
    bool caught=false;
    Jump jump;
    static int center(int lane) { return 37+27*lane; }
    int ballY() const { return 27+t*110/2600; }
    int ballX() const
    {
        // Curved approach from the side to keep the ball clear of the eyes.
        int offset=t<750?26*t/750:std::max(0,26*(1180-t)/430);
        return center(target)+(target==2?-offset:offset);
    }
    int mouthY() const { return 97-jump.lift(); }
    void move(int d) { lane=std::clamp(lane+d,0,2); }
    bool tick(Random& random,int& score)
    {
        t+=10;
        jump.tick();
        int dx=center(lane)-x;
        direction=(dx>0)-(dx<0);
        x+=direction;
        distance+=std::abs(direction);
        if(!caught && jump.lift()>=5 && std::abs(x-center(target))<=10 && std::abs(x-ballX())<=9 &&
           std::abs(ballY()-mouthY())<=9)
        {
            caught=true;
            ++score;
        }
        if(t<interval) return false;
        if(++ball==targets[0]) return true;
        t=0;
        caught=false;
        target=(target+1+random.pick(2))%3;
        return false;
    }
};

struct Bone
{
    enum class Phase { Reveal, Shuffle, Choose, Inspect };
    Phase phase=Phase::Reveal;
    std::array<int,3> order{{0,1,2}};
    int round=0,t=0,swaps=0,slot=1,answer=0,pair=0;
    static constexpr int swapMs=1120;
    bool correct() const { return slot==answer; }
    void move(int d) { if(phase==Phase::Choose) slot=(slot+d+3)%3; }
    void choose()
    {
        if(phase!=Phase::Choose) return;
        phase=Phase::Inspect;
        t=0;
    }
    bool tick(Random& random,int& score)
    {
        if(phase==Phase::Choose) return false;
        t+=10;
        if(phase==Phase::Reveal && t>=1800)
        {
            phase=Phase::Shuffle;
            pair=answer==1?random.pick(2):answer/2;
            t=0;
        }
        else if(phase==Phase::Shuffle && t>=swapMs)
        {
            std::swap(order[pair],order[pair+1]);
            if(answer==pair || answer==pair+1) answer=2*pair+1-answer;
            t=0;
            if(++swaps==2+round) phase=Phase::Choose;
            else pair=random.pick(2);
        }
        else if(phase==Phase::Inspect && t>=2300)
        {
            if(correct()) ++score;
            if(++round==targets[1]) return true;
            t=swaps=0;
            answer=random.pick(3);
            phase=Phase::Reveal;
        }
        return false;
    }
};

struct Memory
{
    enum class Phase { Pick, Flip, Show, Close };
    Phase phase=Phase::Pick;
    int slot=0,first=-1,second=-1,t=0;
    std::uint32_t attempts=0;
    std::array<int,4> deck{};
    std::array<bool,4> matched{};
    void deal(Random& random)
    {
        int a=random.pick(4),b=(a+1+random.pick(3))%4;
        deck={a,a,b,b};
        for(int i=3;i>0;i--) std::swap(deck[i],deck[random.pick(i+1)]);
    }
    bool pair() const { return second>=0 && deck[first]==deck[second]; }
    void move(int d) { if(phase==Phase::Pick) slot=(slot+4+d)%4; }
    void flip()
    {
        if(phase!=Phase::Pick || matched[slot] || slot==first) return;
        (first<0?first:second)=slot;
        phase=Phase::Flip;
        t=0;
    }
    bool tick(int& score)
    {
        if(phase==Phase::Pick) return false;
        t+=10;
        if(phase==Phase::Flip && t>=280)
        {
            t=0;
            phase=second<0?Phase::Pick:Phase::Show;
            if(second>=0 && attempts<UINT32_MAX) ++attempts;
        }
        else if(phase==Phase::Show && t>=920)
        {
            t=0;
            if(!pair()) phase=Phase::Close;
            else
            {
                matched[first]=matched[second]=true;
                first=second=-1;
                phase=Phase::Pick;
                return ++score==targets[2];
            }
        }
        else if(phase==Phase::Close && t>=280)
        {
            first=second=-1;
            phase=Phase::Pick;
            t=0;
        }
        return false;
    }
};

struct Run
{
    static constexpr int interval=4000, contact=2250;
    int lane=0,ground=107,t=0,index=0,obstacle=0,stumble=0;
    Jump jump;
    static int y(int lane) { return 107+28*lane; }
    static int distance(int ms) { return ms*3/50; }
    int obstacleX() const { return 43+distance(contact)-distance(t); }
    // Hold the tucked pose through a longer flight than a standing catch.
    // The center of the arc crosses the obstacle about 700 ms after OK.
    int lift() const
    {
        const int ms=jump.ms;
        const int poseTime=ms<190?ms:ms<1210?190+(ms-190)*360/1020:550+ms-1210;
        return pup::spring(poseTime,18);
    }
    void move(int d) { lane=d>0; }
    bool tick(Random& random,int& score)
    {
        t+=10;
        ground+=std::clamp(y(lane)-ground,-1,1);
        jump.tick();
        stumble=std::max(0,stumble-10);
        if(t==contact)
        {
            if(std::abs(ground-y(obstacle))>=14 || lift()>=7) ++score;
            else stumble=520;
        }
        if(t<interval) return false;
        t=0;
        obstacle=random.pick(2);
        return ++index==targets[3];
    }
};

struct Session
{
    Kind kind=Kind::Catch;
    Random random;
    Catch ball;
    Bone bone;
    Memory cards;
    Run run;
    int score=0;
    unsigned remainder=0;
    bool done=false;
    void select(int d) { kind=Kind((int(kind)+d+4)%4); }
    void begin()
    {
        score=0;
        remainder=0;
        done=false;
        ball={}; bone={}; cards={}; run={};
        ball.target=random.pick(3);
        bone.answer=random.pick(3);
        cards.deal(random);
        run.obstacle=random.pick(2);
    }
    void move(int d)
    {
        switch(kind)
        {
        case Kind::Catch: ball.move(d); break;
        case Kind::Bone: bone.move(d); break;
        case Kind::Memory: cards.move(d); break;
        case Kind::Run: run.move(d); break;
        }
    }
    bool ready() const
    {
        if(done) return false;
        switch(kind)
        {
        case Kind::Catch: return !ball.caught && ball.jump.ms>=1100;
        case Kind::Bone: return bone.phase==Bone::Phase::Choose;
        case Kind::Memory: return cards.phase==Memory::Phase::Pick;
        case Kind::Run: return run.jump.ms>=1480 && !run.stumble;
        }
        return false;
    }
    void ok()
    {
        if(!ready()) return;
        switch(kind)
        {
        case Kind::Catch: ball.jump.start(); break;
        case Kind::Bone: bone.choose(); break;
        case Kind::Memory: cards.flip(); break;
        case Kind::Run: run.jump.start(); break;
        }
    }
    void tick(unsigned dt)
    {
        remainder+=dt;
        while(!done && remainder>=stepMs)
        {
            remainder-=stepMs;
            switch(kind)
            {
            case Kind::Catch: done=ball.tick(random,score); break;
            case Kind::Bone: done=bone.tick(random,score); break;
            case Kind::Memory: done=cards.tick(score); break;
            case Kind::Run: done=run.tick(random,score); break;
            }
        }
    }
};
}
