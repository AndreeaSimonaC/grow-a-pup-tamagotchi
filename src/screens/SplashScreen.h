#pragma once
#include <cstdint>

#include "SpriteRegion.h"

class SplashScreen
{
public:
    static constexpr std::uint32_t durationMs = 2000;

    // Completion is latched so a skipped splash cannot restart on release.
    bool update(std::uint32_t elapsedMs, bool ok)
    {
        if (ok || elapsedMs >= durationMs - age_)
            age_ = durationMs;
        else
            age_ += elapsedMs;
        return age_ == durationMs;
    }

    template<class Canvas>
    void draw(Canvas& canvas) const
    {
        constexpr SpriteRegion logo{0, 0, 110, 110};
        constexpr SpriteRegion bone{110, 0, 20, 20};
        constexpr SpriteRegion paw{110, 20, 20, 20};
        canvas.clear(0x29BDAE);
        canvas.sprite(bone, 5, 3);
        canvas.sprite(bone, 103, 3);
        canvas.sprite(bone, 5, 135);
        canvas.sprite(bone, 103, 135);
        canvas.sprite(logo, 9, 15);

        const int active = age_ * 4 / durationMs;
        for (int i = 0; i < 4; ++i)
        {
            const int x = 40 + i * 16;
            if (i == active)
                canvas.sprite(paw, x - 10, 130);
            else
                canvas.dot(x, 140, i < active ? 0xFFF3D9 : 0x1A756B);
        }
    }

private:
    std::uint32_t age_ = 0;
};
