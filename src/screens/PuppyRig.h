#pragma once
#include "SpriteRegion.h"
#include <cmath>

namespace pup
{
enum class Accessory { Bandana, Bow, Collar, Cap };

struct Transform
{
    float x, y, angle=0, scale=1;

    Transform child(float dx, float dy, float turn=0, float zoom=1) const
    {
        const float radians=angle*0.01745329252f;
        const float c=std::cos(radians)*scale, s=std::sin(radians)*scale;
        return {x+c*dx-s*dy,y+s*dx+c*dy,angle+turn,scale*zoom};
    }

    // Sprite origin relative to this joint, in unscaled atlas pixels.
    template<class Canvas>
    void draw(Canvas& canvas, SpriteRegion region, int dx, int dy) const
    {
        const int px=int(std::lround(x)), py=int(std::lround(y));
        canvas.rotated(region,px+dx,py+dy,px,py,angle,scale);
    }
};

enum class Joint { Neck, Head };
struct Mount
{
    SpriteRegion region;
    Joint joint;
    int x,y,pivotX,pivotY;
};

// Seated atlas registration. The bow sits just under the chin.
inline constexpr Mount mounts[] = {
    {{90,0,30,20},Joint::Neck,0,0,14,4},
    {{120,0,22,14},Joint::Head,0,12,11,7},
    {{184,0,30,20},Joint::Neck,0,0,14,2},
    {{143,0,38,21},Joint::Head,0,-30,17,10}
};

struct Rig
{
    Transform root, body, neck, head, tail, paws;

    static Rig seated(Transform root, float turnX=0, float down=0, float tilt=0)
    {
        // Head hinge at (32,38). The shoulders take part of the movement,
        // with a softer bend from the chest up to the base of the chin.
        const float sway=turnX/3, lean=down/5;
        auto body=root.child(32+sway,38+lean);
        auto neck=body.child((turnX-sway)*0.3f,5+(down-lean)*0.5f,tilt*0.4f);
        return {root,body,neck,root.child(32+turnX,38+down,tilt),
                body.child(15,7-lean/2),body.child(-32-sway,21-lean)};
    }

    static Rig seatedReaction(float y,int bounce,float turnX,float down,float tilt)
    {
        auto r=seated({31,y-bounce},turnX,down,tilt);
        if (bounce<0) r.paws=r.paws.child(0,float(bounce));
        return r;
    }

    Transform anchor(Accessory item) const
    {
        const Mount& m=mounts[int(item)];
        return (m.joint==Joint::Head ? head : neck).child(m.x,m.y);
    }

    template<class Canvas>
    void wear(Canvas& c, Accessory item) const
    {
        const Mount& m=mounts[int(item)];
        anchor(item).draw(c,m.region,-m.pivotX,-m.pivotY);
    }

    template<class Canvas>
    void drawTail(Canvas& c, int frame) const
    {
        tail.draw(c,{64+24*frame,36,24,24},0,0);
    }

    template<class Canvas>
    void eyes(Canvas& c, int frame) const
    {
        head.draw(c,{64,12*frame,26,12},-11,-21);
    }
};
}
