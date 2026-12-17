#pragma once
#include "CustomizeScreen.h"
#include "HomeState.h"
#include <string>
#include <string_view>

struct PuppyProfile
{
    std::string name;
    home::Needs needs{};
    CustomizeScreen::Accessory accessory = CustomizeScreen::Accessory::Bandana;
};

class NameScreen
{
public:
    enum class Result { Editing, Back, Confirm };
    static constexpr unsigned limit = 12;
    static constexpr unsigned holdMs = 700;
    static constexpr std::string_view choices = "ABCDEFGHIJKLMNOPQRSTUVWXYZ-";
    static constexpr int space = choices.size(), erase = space+1, done = erase+1;

    bool selector = false;
    bool invalid = false;
    int index = 0;
    std::string draft;
    unsigned cursorMs = 0;

    void type(std::string_view text)
    {
        for (char c : text)
        {
            if (draft.size() == limit) break;
            if ((c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z') || c == '-' || c == ' ')
            {
                draft += c;
                invalid = false;
                cursorMs = 0;
            }
        }
    }

    void backspace()
    {
        if (!draft.empty()) draft.pop_back();
        invalid = false;
        cursorMs = 0;
    }

    void move(int direction)
    {
        index = (index + direction + done + 1) % (done + 1);
    }

    Result confirm()
    {
        auto first = draft.find_first_not_of(' ');
        if (first == std::string::npos)
        {
            draft.clear();
            invalid = true;
            return Result::Editing;
        }
        draft = draft.substr(first, draft.find_last_not_of(' ') - first + 1);
        return Result::Confirm;
    }

    void press() { held_ = true; duration_ = 0; }
    void cancelPress() { held_ = false; }

    Result tick(unsigned elapsed)
    {
        cursorMs = (cursorMs + elapsed) % 1000;
        if (held_ && (duration_ += elapsed) >= holdMs)
        {
            held_ = false;
            return Result::Back;
        }
        return Result::Editing;
    }

    Result release()
    {
        if (!held_) return Result::Editing;
        held_ = false;
        if (index == done) return confirm();
        if (index == erase) backspace();
        else type(index == space ? " " : choices.substr(index,1));
        return Result::Editing;
    }

    std::string_view label(int i) const
    {
        if (i == space) return "Space";
        if (i == erase) return "Del";
        if (i == done) return "Done";
        return choices.substr(i,1);
    }

private:
    bool held_ = false;
    unsigned duration_ = 0;
};

// Only confirmation publishes a new profile.
struct Adoption
{
    enum class Page { Customize, Name, Home };
    Page page = Page::Customize;
    CustomizeScreen puppy;
    NameScreen name;
    PuppyProfile profile;

    void update(unsigned dt, bool left=false, bool right=false, bool ok=false)
    {
        bool editing = page == Page::Customize;
        if (puppy.update(dt, editing && left, editing && right, editing && ok))
            page = Page::Name;
        else if (page == Page::Name)
            apply(name.tick(dt));
    }

    void resume(const PuppyProfile& saved)
    {
        profile=saved;
        puppy.restore(saved.accessory);
        page=Page::Home;
    }

    void apply(NameScreen::Result result)
    {
        if (page != Page::Name || result == NameScreen::Result::Editing) return;
        name.cancelPress();
        if (result == NameScreen::Result::Back) page = Page::Customize;
        else
        {
            profile.name = name.draft;
            profile.accessory = puppy.confirmed();
            page = Page::Home;
        }
    }
};
