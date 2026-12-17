#include "DesktopRenderer.h"
#include "DesktopCanvas.h"
#include "GameInput.h"
#include <string>
#include "StartScreen.h"
#include "HomeView.h"
#include <ctime>
#include "ProfileSlot.h"

class DesktopClock final : public home::Clock
{
public:
    slumber::Seconds utcSeconds() const override
    {
        return slumber::timestamp(std::time(nullptr));
    }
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

    char* dir=SDL_GetPrefPath("With Knowledge","Grow-A-Pup");
    if (!dir) return false;
    ProfileSlot slot(std::string(dir)+"puppy.sav");
    SDL_free(dir);
    bool replacing=false, yes=false, published=false;
    DesktopCanvas gamesArt(renderer.GetRenderer());
    bool gamesLoaded=false;
    DesktopCanvas bedroom(renderer.GetRenderer());
    bool sleepLoaded=false;
    DesktopCanvas trainingArt(renderer.GetRenderer());
    bool trainingLoaded=false;
    DesktopCanvas room(renderer.GetRenderer());
    bool roomLoaded = false;
    DesktopCanvas foodArt(renderer.GetRenderer());
    DesktopCanvas activityArt(renderer.GetRenderer());
    bool foodLoaded = false;
    auto loadedActivity=home::Activity::Food;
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
        if (game.page == Adoption::Page::Home)
        {
            const auto prior=menu.phase();
            const auto utc=clock.utcSeconds();
            game.profile.needs.history.observe(utc);
            menu.tick(dt,game.profile.needs,utc);
            const auto& rest=game.profile.needs.rest;
            const auto& saved=slot.saved.needs.rest;
            if ((prior!=menu.phase() || rest.state!=saved.state || rest.credited/60!=saved.credited/60)
                && !slot.write(game.profile)) return false;
        }
        auto finish=[&]{ return game.page!=Adoption::Page::Home || slot.write(game.profile); };
        SDL_Event event;
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT) return finish();
            if (game.page == Adoption::Page::Home)
            {
                if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST) menu.cancelPress();
                if (event.type != SDL_EVENT_KEY_DOWN && event.type != SDL_EVENT_KEY_UP) continue;
                if (event.key.repeat) continue;
                auto key = event.key.key;
                if (key == SDLK_RETURN || key == SDLK_KP_ENTER || key == SDLK_SPACE)
                {
                    if (event.type == SDL_EVENT_KEY_DOWN) menu.press();
                    else
                    {
                        menu.release(game.profile.needs,clock.utcSeconds());
                        if(menu.inSleep() && !slot.write(game.profile)) return false;
                    }
                }
                else if (event.type == SDL_EVENT_KEY_DOWN)
                {
                    if (key == SDLK_ESCAPE)
                    {
                        if (!menu.interactive()) return finish();
                        menu.back();
                    }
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
            case SDLK_ESCAPE:
                if (replacing) { replacing=false; break; }
                return true;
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
            auto action=StartScreen::Action::None;
            if (replacing)
            {
                if (left!=right) yes=!yes;
                if (ok)
                {
                    replacing=false;
                    if (yes) action=StartScreen::Action::NewGame;
                }
            }
            else
            {
                action=start.update(dt,left,right,ok,slot.valid);
                if (action==StartScreen::Action::NewGame && slot.exists)
                {
                    replacing=true;
                    yes=false;
                    action=StartScreen::Action::None;
                }
            }
            if (action==StartScreen::Action::Continue)
            {
                game.resume(slot.saved);
                menu.resumeSleep(game.profile.needs,clock.utcSeconds());
            }
            if (action==StartScreen::Action::NewGame || action==StartScreen::Action::Continue)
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
        else if (page == Page::Start)
        {
            start.draw(canvas);
            if (replacing)
            {
                naming::pill(canvas,4,94,120,64,food::cream);
                naming::text(canvas,64,106,"Replace save?",food::brown,true);
                for (int i=0;i<2;++i)
                {
                    naming::pill(canvas,11+55*i,123,51,24,yes==(i==0)?food::yellow:0xFFE0AE);
                    naming::text(canvas,37+55*i,131,i?"NO":"YES",food::brown,true);
                }
            }
        }
        else if (game.page == Adoption::Page::Customize) game.puppy.draw(canvas);
        else if (game.page == Adoption::Page::Name) naming::draw(canvas,game);
        else
        {
            if (!published)
            {
                game.profile.needs.history.observe(clock.utcSeconds());
                if (!slot.write(game.profile)) return false;
                published=true;
            }
            if (menu.inGames() && !gamesLoaded)
            {
                if (!gamesArt.load((std::string(base)+"assets/sprites/games.png").c_str())) return false;
                gamesLoaded=true;
            }
            if (menu.inSleep() && !sleepLoaded)
            {
                if (!bedroom.load((std::string(base)+"assets/sprites/sleep.png").c_str())) return false;
                sleepLoaded=true;
            }
            if ((menu.inTraining() || menu.inSleep() || menu.inStatus()) && !trainingLoaded)
            {
                if (!trainingArt.load((std::string(base)+"assets/sprites/training.png").c_str())) return false;
                trainingLoaded=true;
            }
            if (!roomLoaded)
            {
                if (!room.load((std::string(base) + "assets/sprites/home.png").c_str())) return false;
                roomLoaded = true;
            }
            if (menu.interactive() && !menu.inStatus() && !foodLoaded)
            {
                if (!foodArt.load((std::string(base) + "assets/sprites/food.png").c_str())) return false;
                foodLoaded = true;
            }
            // Down and Fetch reuse the original pose atlases, one at a time.
            auto atlas=menu.inTraining() ?
                (menu.lesson().trick==training::Trick::Fetch?home::Activity::Walk:home::Activity::Vet)
                :menu.selected();
            if (menu.inGames()) atlas=home::Activity::Walk;
            if (menu.inSleep()) atlas=slumber::approaching(menu)?home::Activity::Walk:home::Activity::Vet;
            if ((menu.inGames() || menu.inBath() || menu.inVet() || menu.inWalk() || menu.inTraining() || menu.inSleep() || menu.inStatus()) && loadedActivity!=atlas)
            {
                const char* path=atlas==home::Activity::Status?"assets/sprites/status.png":
                                 atlas==home::Activity::Walk?"assets/sprites/walk.png":
                                 atlas==home::Activity::Vet?"assets/sprites/vet.png":"assets/sprites/bath.png";
                if (!activityArt.load((std::string(base)+path).c_str())) return false;
                loadedActivity=atlas;
            }
            auto& scene=menu.inTraining() || menu.inSleep() || menu.inStatus()?trainingArt:room;
            home::draw(menu.inGames()?gamesArt:scene,canvas,foodArt,
                       activityArt,game,menu,clock.localTime(),&bedroom);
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
