#pragma once
#include "SpriteRegion.h"
#include <cstdint>
#include <initializer_list>

class StartScreen
{
public:
    enum class Action { None, NewGame, Continue, NoSave };
    enum class Eyes { Open, Half, Closed };

    Action update(std::uint32_t elapsed, bool left, bool right, bool ok, bool hasSave)
    {
        time_ += elapsed;
        feedback_ = elapsed >= feedback_ ? 0 : feedback_ - elapsed;
        if (notice_ > elapsed)
        {
            notice_ -= elapsed;
            return Action::None;
        }
        notice_ = 0;
        if (left != right) continue_ = !continue_;
        if (!ok) return Action::None;
        if (!continue_) { feedback_ = 550; return Action::NewGame; }
        if (hasSave) return Action::Continue;
        notice_ = 1200;
        return Action::NoSave;
    }

    bool continueSelected() const { return continue_; }
    Eyes eyes() const
    {
        // Vary the pause between blinks, including an occasional double blink.
        const unsigned t = time_ % 14600;
        for (unsigned onset : {2100u, 5900u, 9100u, 9500u, 13300u})
        {
            const unsigned dt = t - onset;
            if (dt < 170) return dt < 45 || dt >= 115 ? Eyes::Half : Eyes::Closed;
        }
        return Eyes::Open;
    }

    template<class Canvas>
    void draw(Canvas& c) const
    {
        c.clear(0x55CFEA);
        auto cloud = [&](int x, int y, int speed) {
            int pos = int((time_ / speed + x + 36) % 164) - 36;
            c.sprite({206,0,36,16}, pos, y);
        };
        cloud(1,6,320);
        cloud(95,0,320);
        cloud(-14,36,180);
        cloud(89,34,180);
        c.sprite({0,60,128,96},0,64);
        c.sprite({0,0,92,42},18,2);
        c.sprite({190,0,16,20},97,51 - int(feedback_ / 80));
        auto button = [&](int y, bool selected, int label) {
            c.sprite({128,selected ? 60 : 85,104,25},12,y);
            c.sprite({128,label,76,14},26,y+5);
        };
        button(101,!continue_,110);
        button(128,continue_,124);
        c.sprite({92,0,68,60},30,46);
        c.sprite({160,16*int(eyes()),30,16},49,63);
        if (notice_) c.sprite({128,138,104,25},12,128);
    }

private:
    std::uint64_t time_ = 0;
    unsigned feedback_ = 0;
    unsigned notice_ = 0;
    bool continue_ = false;
};
