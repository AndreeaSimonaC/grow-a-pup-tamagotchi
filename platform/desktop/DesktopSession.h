#pragma once
#include "DesktopRenderer.h"
#include "ProfileSlot.h"

// Optional deterministic driver for exercising the real SDL loop offscreen.
struct SessionDriver
{
    virtual unsigned input()=0;
    virtual void rendered(SDL_Renderer*,const Adoption&,const home::Menu&)=0;
    virtual ~SessionDriver()=default;
};
bool runMenu(DesktopRenderer&,home::Clock&,ProfileSlot&,SessionDriver* driver=nullptr);
