#pragma once
#include "ProfileSave.h"
#include <SDL3/SDL.h>

struct ProfileSlot
{
    std::string path;
    bool exists=false, valid=false;
    PuppyProfile saved;

    explicit ProfileSlot(std::string file):path(file)
    {
        SDL_PathInfo info{};
        exists=SDL_GetPathInfo(path.c_str(),&info);
        profile::Record data{};
        if(!exists || (info.size!=data.size() && info.size!=profile::legacySize && info.size!=profile::sleepSize && info.size!=profile::journalSize)) return;
        auto* stream=SDL_IOFromFile(path.c_str(),"rb");
        if(!stream) return;
        valid=SDL_ReadIO(stream,data.data(),info.size)==info.size && profile::decode(data,saved,info.size);
        SDL_CloseIO(stream);
    }
    bool write(const PuppyProfile& p)
    {
        auto bytes=profile::encode(p);
        if(valid && bytes==profile::encode(saved)) return true;
        auto tmp=path+".tmp";
        if(!SDL_SaveFile(tmp.c_str(),bytes.data(),bytes.size()) ||
           !SDL_RenamePath(tmp.c_str(),path.c_str())) return false;
        saved=p;
        valid=exists=true;
        return true;
    }
};
