#pragma once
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

struct Needs
{
    Percent hunger{35}; // Higher means hungrier.
    Percent happiness{85};
    Percent energy{70};
    Percent hygiene{90};
    Percent health{100};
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

    void move(int direction)
    {
        if (!inside_) index_ = (index_ + direction + 8) % 8;
    }

    void press()
    {
        if (!inside_) inside_ = true;
        else holding_ = true;
    }

    void release() { holding_ = false; held_ = 0; }

    void tick(unsigned dt)
    {
        if (holding_ && (held_ += dt) >= holdMs)
        {
            inside_ = false;
            release();
        }
    }

private:
    int index_ = 0;
    bool inside_ = false, holding_ = false;
    unsigned held_ = 0;
};
}
