#pragma once
#include "NameScreen.h"
#include <cstdint>

namespace profile
{
// Fixed-width little-endian wire format. No compiler padding or SDL types.
constexpr int legacySize=37, sleepSize=51;
constexpr int totalsAt=56, journalSize=96, gamesAt=journalSize-4, hashAt=gamesAt+32;
static_assert(totalsAt+4*int(journal::Event::Count)==gamesAt);
using Record=std::array<std::uint8_t,hashAt+4>;
inline void put(Record& b,int at,std::uint32_t value)
{
    for(int i=0;i<4;i++) b[at+i]=value>>(8*i);
}
inline std::uint32_t get(const Record& b,int at)
{
    std::uint32_t v=0;
    for(int i=3;i>=0;i--) v=(v<<8)|b[at+i];
    return v;
}
inline std::uint32_t checksum(const Record& b,int count=hashAt)
{
    std::uint32_t sum=2166136261u;
    for(int i=0;i<count;i++) sum=(sum^b[i])*16777619u;
    return sum;
}
inline Record encode(const PuppyProfile& p)
{
    Record b{'G','A','P',4};
    const auto& n=p.needs;
    p.name.copy(reinterpret_cast<char*>(b.data()+4),NameScreen::limit);
    b[16]=int(p.accessory);
    b[17]=n.hunger.get(); b[18]=n.happiness.get(); b[19]=n.energy.get();
    b[20]=n.hygiene.get(); b[21]=n.health.get(); b[22]=n.hydration.get();
    b[23]=int(n.condition); b[24]=n.wet;
    put(b,25,n.groomedMs);
    for(int i=0;i<4;i++) b[29+i]=n.mastery[i].get();
    b[33]=int(n.rest.type);
    b[34]=int(n.rest.state);
    put(b,35,n.rest.started);
    put(b,39,n.rest.last);
    put(b,43,n.rest.credited);
    put(b,47,n.history.since);
    put(b,51,n.history.last);
    b[55]=n.history.migrated;
    for(unsigned i=0;i<n.history.totals.size();i++)
        put(b,totalsAt+4*i,n.history.totals[i]);
    for(int i=0;i<4;i++)
    {
        const auto& g=n.history.arcade.games[i];
        put(b,gamesAt+i*8,g.plays);
        put(b,gamesAt+i*8+4,g.best);
    }
    put(b,hashAt,checksum(b));
    return b;
}
inline bool decode(Record b,PuppyProfile& out,unsigned size=Record{}.size())
{
    if((size==legacySize && b[3]==1) || (size==sleepSize && b[3]==2) || (size==journalSize && b[3]==3))
    {
        // Verify the old bytes before adding fields. No history can be
        // inferred from a pet's current stats, mastery or sleep timestamps.
        if(get(b,size-4)!=checksum(b,size-4)) return false;
        b[3]=4;
        std::fill(b.begin()+size-4,b.end(),0);
        if(size<journalSize) b[55]=1;
        put(b,hashAt,checksum(b));
    }
    else if(size!=b.size() || get(b,hashAt)!=checksum(b)) return false;
    if(b[16]>3 || b[23]>3 || b[33]>1 || b[34]>2) return false;
    PuppyProfile p;
    NameScreen name;
    name.type({reinterpret_cast<const char*>(b.data()+4),NameScreen::limit});
    if(name.confirm()!=NameScreen::Result::Confirm) return false;
    p.name=name.draft;
    p.accessory=pup::Accessory(b[16]);
    auto& n=p.needs;
    n.hunger=b[17]; n.happiness=b[18]; n.energy=b[19];
    n.hygiene=b[20]; n.health=b[21]; n.hydration=b[22];
    n.condition=vet::Condition(b[23]); n.wet=b[24]!=0;
    n.groomedMs=get(b,25);
    for(int i=0;i<4;i++) n.mastery[i]=b[29+i];
    n.rest={slumber::Action(b[33]),slumber::State(b[34]),get(b,35),get(b,39),get(b,43)};
    if(n.rest.credited>n.rest.plan().seconds || n.rest.started>n.rest.last ||
       slumber::timestamp(n.rest.started)!=n.rest.started || slumber::timestamp(n.rest.last)!=n.rest.last)
        return false;
    auto& history=n.history;
    history.since=get(b,47);
    history.last=get(b,51);
    history.migrated=b[55]!=0;
    if(history.since>history.last || (!history.since && history.last) ||
       slumber::timestamp(history.since)!=history.since ||
       slumber::timestamp(history.last)!=history.last) return false;
    for(unsigned i=0;i<history.totals.size();i++)
        history.totals[i]=get(b,totalsAt+4*i);
    for(int i=0;i<4;i++)
    {
        auto& g=history.arcade.games[i];
        g.plays=get(b,gamesAt+i*8);
        g.best=get(b,gamesAt+i*8+4);
        if(!g.plays && g.best) return false;
        if(i==int(games::Kind::Memory)?(g.plays && g.best<2):g.best>unsigned(games::targets[i])) return false;
    }
    if(encode(p)!=b) return false;
    out=p;
    return true;
}
}
