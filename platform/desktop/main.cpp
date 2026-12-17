#include "DesktopRenderer.h"
#include "DesktopCanvas.h"
#include "GameInput.h"
#include <string>
#include "StartScreen.h"
#include "HomeView.h"
#include <ctime>

class DesktopClock final : public home::Clock
{
public:
    home::Time localTime() const override
    {
        const auto now = std::time(nullptr);
        const auto* local = std::localtime(&now);
        return local ? home::Time{local->tm_hour,local->tm_min} : home::Time{};
    }
};

static bool runMenu(DesktopRenderer& renderer)
{
    DesktopCanvas canvas(renderer.GetRenderer());
    const char* base = SDL_GetBasePath();
    if (!base || !canvas.load((std::string(base) + "assets/branding/splash.png").c_str()))
        return false;

    DesktopCanvas room(renderer.GetRenderer());
    bool roomLoaded = false;
    SplashScreen splash;
    GameInput input;
    StartScreen start;
    Adoption game;
    home::Menu menu;
    DesktopClock clock;
    enum class Page { Splash, Start, Adoption };
    Page page = Page::Splash;
    auto previous = SDL_GetTicks();
    for (;;)
    {
        const auto now = SDL_GetTicks();
        const auto dt = static_cast<unsigned>(now - previous);
        previous = now;
        auto namingActive = [&] {
            return page == Page::Adoption && game.page == Adoption::Page::Name;
        };
        if (namingActive()) game.update(dt);
        if (game.page == Adoption::Page::Home) menu.tick(dt);
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT) return true;
            if (game.page == Adoption::Page::Home)
            {
                if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) menu.release();
                if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) continue;
                if (event.key.repeat) continue;
                auto key = event.key.key;
                if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE)
                {
                    if (event.type == SDL_EVENT_KEY_DOWN) menu.press();
                    else menu.release();
                }
                else if (event.type == SDL_EVENT_KEY_DOWN)
                {
                    if (key == SDLK_ESCAPE) return true;
                    if (key == SDLK_LEFT || key == SDLK_A || key == SDLK_UP) menu.move(-1);
                    if (key == SDLK_RIGHT || key == SDLK_D || key == SDLK_DOWN) menu.move(1);
                }
                continue;
            }
            if (namingActive())
            {
                auto& n = game.name;
                if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) n.cancelPress();
                if (event.type == SDL_EVENT_TEXT_INPUT && !n.selector)
                    n.type(event.text.text);
                if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) continue;
                auto key = event.key.key;
                bool okKey = key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE;
                if (event.type == SDL_EVENT_KEY_UP)
                {
                    if (n.selector && okKey) game.apply(n.release());
                    continue;
                }
                if (event.key.repeat && key != SDLK_BACKSPACE && key != SDLK_LEFT && key != SDLK_RIGHT)
                    continue;
                if (key == SDLK_ESCAPE) game.apply(NameScreen::Result::Back);
                else if (key == SDLK_TAB)
                {
                    n.cancelPress();
                    n.selector = !n.selector;
                }
                else if (n.selector)
                {
                    if (key == SDLK_LEFT || key == SDLK_A) n.move(-1);
                    if (key == SDLK_RIGHT || key == SDLK_D) n.move(1);
                    if (okKey) n.press();
                }
                else if (key == SDLK_BACKSPACE) n.backspace();
                else if (key == SDLK_RETURN || key == SDLK_KP_ENTER) game.apply(n.confirm());
                continue;
            }
            if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat) continue;
            switch (event.key.key)
            {
            case SDLK_UP: case SDLK_A: case SDLK_LEFT: input.Press(GameButton::Left); break;
            case SDLK_DOWN: case SDLK_D: case SDLK_RIGHT: input.Press(GameButton::Right); break;
            case SDLK_RETURN: case SDLK_SPACE: input.Press(GameButton::OK); break;
            case SDLK_ESCAPE: return true;
            default: break;
            }
        }

        const bool ok = input.Consume(GameButton::OK);
        const bool left = input.Consume(GameButton::Left);
        const bool right = input.Consume(GameButton::Right);
        if (page == Page::Splash)
        {
            if (splash.update(dt, ok))
            {
                if (!canvas.load((std::string(base) + "assets/sprites/start.png").c_str()))
                    return false;
                page = Page::Start;
            }
        }
        else if (page == Page::Start)
        {
            // This session leaves persistent profiles untouched.
            const auto action = start.update(dt, left, right, ok, false);
            if (action == StartScreen::Action::NewGame)
            {
                if (!canvas.load((std::string(base) + "assets/sprites/customize.png").c_str()))
                    return false;
                page = Page::Adoption;
            }
        }
        else if (!namingActive()) game.update(dt, left, right, ok);

        const bool typing = namingActive() && !game.name.selector;
        auto* window = renderer.GetWindow();
        if (typing && !SDL_TextInputActive(window) && !SDL_StartTextInput(window)) return false;
        if (!typing && SDL_TextInputActive(window)) SDL_StopTextInput(window);

        if (page == Page::Splash) splash.draw(canvas);
        else if (page == Page::Start) start.draw(canvas);
        else if (game.page == Adoption::Page::Customize) game.puppy.draw(canvas);
        else if (game.page == Adoption::Page::Name) naming::draw(canvas,game);
        else
        {
            if (!roomLoaded)
            {
                if (!room.load((std::string(base) + "assets/sprites/home.png").c_str())) return false;
                roomLoaded = true;
            }
            home::draw(room,canvas,game,menu,clock.localTime());
        }
        renderer.Present();
        SDL_Delay(16);
    }
}

int main()
{
    DesktopRenderer renderer;
    if (!renderer.Initialize() || !runMenu(renderer))
    {
        SDL_Log("Menu failed: %s", SDL_GetError());
        renderer.Shutdown();
        return 1;
    }
    renderer.Shutdown();
    return 0;
}
