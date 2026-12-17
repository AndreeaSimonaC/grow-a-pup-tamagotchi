#pragma once
#include <algorithm>
#include <cmath>

namespace pup
{
// One signed displacement in native pixels. Negative values compress the
// shoulders over grounded feet. Positive values move the entire puppy.
constexpr int flightStart=190, touchdown=550, settled=820;
inline int spring(int t,int height)
{
    if (t<=0 || t>=settled) return 0;
    auto ramp=[](float u){return u*u*(3-2*u);};
    const int depth=height>=6?3:2;
    if (t<flightStart)
        return -int(std::lround(depth*ramp(t<130?t/130.f:(flightStart-t)/60.f)));
    if (t<touchdown)
    {
        float u=float(t-flightStart)/(touchdown-flightStart);
        return int(std::lround(4*height*u*(1-u)));
    }
    return -int(std::lround(depth*ramp(t<635?(t-touchdown)/85.f:(settled-t)/185.f)));
}
}
