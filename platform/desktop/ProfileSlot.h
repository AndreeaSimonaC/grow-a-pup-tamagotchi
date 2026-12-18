#pragma once
#include "ProfileSave.h"
#include <SDL3/SDL.h>

struct ProfileSlot
{
    std::string path;
    bool exists=false, valid=false, repair=false;
    PuppyProfile saved;

    explicit ProfileSlot(std::string file):path(file)
    {
        valid=read(path);
        if(!valid) repair=valid=read(path+".bak");
    }
    bool read(const std::string& file)
    {
        SDL_PathInfo info{};
        if(!SDL_GetPathInfo(file.c_str(),&info)) return false;
        exists=true;
        profile::Record data{};
        if(info.size!=data.size() && info.size!=profile::legacySize && info.size!=profile::sleepSize &&
           info.size!=profile::journalSize && info.size!=profile::arcadeSize) return false;
        auto* stream=SDL_IOFromFile(file.c_str(),"rb");
        if(!stream) return false;
        bool ok=SDL_ReadIO(stream,data.data(),info.size)==info.size && profile::decode(data,saved,info.size);
        SDL_CloseIO(stream);
        return ok;
    }
    bool write(const PuppyProfile& p)
    {
        auto bytes=profile::encode(p);
        if(valid && !repair && bytes==profile::encode(saved)) return true;
        auto tmp=path+".tmp";
        if(valid)
        {
            auto backup=profile::encode(saved);
            if(!SDL_SaveFile(tmp.c_str(),backup.data(),backup.size()) ||
               !SDL_RenamePath(tmp.c_str(),(path+".bak").c_str())) return false;
        }
        if(!SDL_SaveFile(tmp.c_str(),bytes.data(),bytes.size()) ||
           !SDL_RenamePath(tmp.c_str(),path.c_str())) return false;
        repair=false;
        saved=p;
        valid=exists=true;
        return true;
    }
};
