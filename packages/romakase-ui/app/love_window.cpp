// configgen.cpp preloads this library into LÖVE. It adds the frame rate, the countdown and the power button of
// game_window.hpp to a game, and the loading screen.
//
// Loading screen: LÖVE opens its window before the game loads. X11 shows the empty window at once, as a
// black screen. Under gamescope, which uses X11 windows, the window stays transparent until its first
// picture. gamescope shows no transparent window, so the loading screen of the launcher stays visible.

#include <SDL.h>
#include <SDL_opengles2.h>
#include <dlfcn.h>

#include "game_window.hpp"
#ifdef RK_NATIVE_TOUCH
#include "native_touch.hpp"
#endif

namespace {

void game_window_size(SDL_Window* window, int* width, int* height) {
    static auto real = reinterpret_cast<decltype(&SDL_GL_GetDrawableSize)>(dlsym(RTLD_NEXT, "SDL_GL_GetDrawableSize"));
    real(window, width, height);
}

bool transparent = false;
bool has_picture = false;

bool is_press(const SDL_Event& event) {
    return event.type == SDL_JOYBUTTONDOWN || event.type == SDL_CONTROLLERBUTTONDOWN || event.type == SDL_KEYDOWN ||
        (event.type == SDL_JOYHATMOTION && event.jhat.value != SDL_HAT_CENTERED);
}

} // namespace

int SDL_PollEvent(SDL_Event* event) {
    static const auto next = reinterpret_cast<decltype(&SDL_PollEvent)>(dlsym(RTLD_NEXT, "SDL_PollEvent"));
#ifdef RK_NATIVE_TOUCH
    rk::native::pump();
#endif
    while (next(event)) {
#ifdef RK_NATIVE_TOUCH
        if (event) rk::native::event(*event);
#endif
        if (!continued || !event || !is_press(*event)) return 1;
    }
    continued = 0;
    return 0;
}

#ifdef RK_NATIVE_TOUCH
// LÖVE can request desktop fullscreen again after creating the window.
int SDL_SetWindowFullscreen(SDL_Window* window, Uint32 flags) {
    static auto next = reinterpret_cast<decltype(&SDL_SetWindowFullscreen)>(dlsym(RTLD_NEXT,"SDL_SetWindowFullscreen"));
    if (flags && rk::native::compact()) {
        SDL_DisplayMode mode{};
        mode.w=640;
        mode.h=480;
        if (SDL_SetWindowDisplayMode(window,&mode)==0) flags=SDL_WINDOW_FULLSCREEN;
    }
    return next(window,flags);
}
#endif

SDL_Window* SDL_CreateWindow(const char* title, int x, int y, int w, int h, Uint32 flags) {
    static const auto next = reinterpret_cast<decltype(&SDL_CreateWindow)>(dlsym(RTLD_NEXT, "SDL_CreateWindow"));
#ifdef RK_NATIVE_TOUCH
    if (rk::native::compact()) {
        auto* win=next(title,x,y,640,480,flags & ~(SDL_WINDOW_ALLOW_HIGHDPI | SDL_WINDOW_FULLSCREEN_DESKTOP));
        if (win && (flags & SDL_WINDOW_FULLSCREEN)) SDL_SetWindowFullscreen(win,flags & SDL_WINDOW_FULLSCREEN_DESKTOP);
        return win;
    }
#endif
    if (has_picture || flags & SDL_WINDOW_HIDDEN || !under_gamescope()) return next(title, x, y, w, h, flags);
    SDL_Window* window = next(title, x, y, w, h, flags | SDL_WINDOW_HIDDEN);
    if (window) {
        SDL_SetWindowOpacity(window, 0);
        SDL_ShowWindow(window);
        transparent = true;
    }
    return window;
}

void SDL_GL_SwapWindow(SDL_Window* window) {
    static const auto next = reinterpret_cast<decltype(&SDL_GL_SwapWindow)>(dlsym(RTLD_NEXT, "SDL_GL_SwapWindow"));
#ifdef RK_NATIVE_TOUCH
    rk::native::present(window);
#endif
    draw_over_game(window);
    next(window);
    if (transparent) SDL_SetWindowOpacity(window, 1);
    transparent = false;
    has_picture = true;
}

#ifdef RK_NATIVE_TOUCH
void SDL_GL_GetDrawableSize(SDL_Window* w, int* x, int* y) {
    game_window_size(w,x,y);
    rk::native::pixels(x,y);
}
#endif
