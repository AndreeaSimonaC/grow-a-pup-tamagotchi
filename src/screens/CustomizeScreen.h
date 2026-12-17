#pragma once
#include "PuppyRig.h"
#include <cstdint>
#include <initializer_list>

class CustomizeScreen
{
public:
    using Accessory = pup::Accessory;
    Accessory selection() const { return static_cast<Accessory>(index_); }
    Accessory confirmed() const { return confirmed_; }
    bool hasConfirmation() const { return saved_; }

    // OK activates the checkmark directly. The caller can later route this event to Name.
    bool update(std::uint32_t elapsed, bool left, bool right, bool ok)
    {
        time_ += elapsed;
        pressed_ = elapsed >= pressed_ ? 0 : pressed_ - elapsed;
        if (left != right)
        {
            index_ = (index_ + (right ? 1 : 3)) % 4;
            pressed_ = 0;
        }
        if (ok)
        {
            confirmed_ = selection();
            saved_ = true;
            pressed_ = 320;
        }
        return ok;
    }

    void restore(Accessory item)
    {
        index_=int(item);
        confirmed_=item;
        saved_=true;
    }

    int eyeFrame() const
    {
        const unsigned t = time_ % 13700;
        for (unsigned onset : {1250u, 4830u, 8120u, 8540u, 11900u})
        {
            unsigned dt = t - onset;
            if (dt < 185) return dt < 50 || dt >= 130 ? 1 : 2;
        }
        return 0;
    }

    int tailFrame() const { return wagFrame(time_); }

    static int wagFrame(std::uint64_t time)
    {
        // The root stays behind the right haunch. Rest between bursts.
        unsigned t = time % 5100;
        if (t >= 2160 && t < 3000) return 0;
        if (t >= 3000) t = (t-3000)*6/5;
        if (t >= 2160) return 0;
        t %= 540;
        if (t < 85 || t >= 455) return 0;
        return t < 190 || t >= 350 ? 1 : 2;
    }

    template<class Canvas>
    void draw(Canvas& c) const
    {
        c.clear(0xFFF2D6);
        c.sprite({0,72,104,28},12,4);
        c.sprite({160,72,12,16},11,60);
        c.sprite({172,72,12,16},105,60);
        c.sprite({200,72,14,14},92,32);
        drawPuppy(c, 0);

        constexpr SpriteRegion icons[] = {{136,36,22,18},{120,0,22,14},{180,36,20,18},{158,36,22,15}};
        for (int i=0; i<4; ++i)
        {
            int left = 5+i*30;
            c.sprite({i==index_ ? 0 : 28,100,28,28},left,103);
            c.sprite(icons[i],left+(28-icons[i].width)/2,103+(28-icons[i].height)/2);
        }
        c.sprite({184,72,16,16},12,137);
        c.sprite({184,72,16,16},100,137);
        c.sprite({104,72,56,24},36,pressed_ ? 135 : 133);
        if (pressed_) c.sprite({200,72,14,14},89,129);
    }

    template<class Canvas>
    void drawPuppy(Canvas& c, int dy) const
    {
        const auto rig=pup::Rig::seated({31,float(30+dy)});
        rig.root.draw(c,{56,100,60,6},3,65);
        rig.drawTail(c,tailFrame());
        rig.root.draw(c,{0,0,64,72},0,0);
        rig.eyes(c,eyeFrame());
        rig.wear(c,selection());
    }
private:
    std::uint64_t time_ = 0;
    unsigned pressed_ = 0;
    int index_ = 0;
    Accessory confirmed_ = Accessory::Bandana;
    bool saved_ = false;
};
