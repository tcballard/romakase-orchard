// configgen.cpp preloads this library into a b2d game. It does the work of love_window.cpp for SDL 3: the frame
// rate, the countdown, the power button and the loading screen.
//
// Full screen: a b2d game opens a window unless it asks for more. The console has no other windows, so the library
// makes it fill the screen.
//
// Button labels: b2d names the face buttons by their place, as on an Xbox controller. The launcher, the emulators
// and LÖVE name them by their label. So on a controller with other labels, such as a Switch Pro Controller, the
// library reports the button with the label A as A.

#include <SDL3/SDL.h>
#include <SDL3/SDL_opengles2.h>
#include <dlfcn.h>

#include "game_window.hpp"
#ifdef RK_NATIVE_TOUCH
#include "native_touch.hpp"
#endif

namespace {

void game_window_size(SDL_Window* window, int* width, int* height) {
    static auto real = reinterpret_cast<decltype(&SDL_GetWindowSizeInPixels)>(dlsym(RTLD_NEXT, "SDL_GetWindowSizeInPixels"));
    real(window, width, height);
}

bool transparent = false;
bool has_picture = false;

bool is_press(const SDL_Event& event) {
    return event.type == SDL_EVENT_JOYSTICK_BUTTON_DOWN || event.type == SDL_EVENT_GAMEPAD_BUTTON_DOWN ||
        event.type == SDL_EVENT_KEY_DOWN ||
        (event.type == SDL_EVENT_JOYSTICK_HAT_MOTION && event.jhat.value != SDL_HAT_CENTERED);
}

void use_label(SDL_GamepadButtonEvent& event) {
    const auto button = static_cast<SDL_GamepadButton>(event.button);
    switch (SDL_GetGamepadButtonLabel(SDL_GetGamepadFromID(event.which), button)) {
        case SDL_GAMEPAD_BUTTON_LABEL_A: event.button = SDL_GAMEPAD_BUTTON_SOUTH; break;
        case SDL_GAMEPAD_BUTTON_LABEL_B: event.button = SDL_GAMEPAD_BUTTON_EAST; break;
        case SDL_GAMEPAD_BUTTON_LABEL_X: event.button = SDL_GAMEPAD_BUTTON_WEST; break;
        case SDL_GAMEPAD_BUTTON_LABEL_Y: event.button = SDL_GAMEPAD_BUTTON_NORTH; break;
        default: break;
    }
}

} // namespace

bool SDL_PollEvent(SDL_Event* event) {
    static const auto next = reinterpret_cast<decltype(&SDL_PollEvent)>(dlsym(RTLD_NEXT, "SDL_PollEvent"));
#ifdef RK_NATIVE_TOUCH
    rk::native::pump();
#endif
    while (next(event)) {
#ifdef RK_NATIVE_TOUCH
        if (event) rk::native::event(*event);
#endif
        if (continued && event && is_press(*event)) continue;
        if (event && (event->type == SDL_EVENT_GAMEPAD_BUTTON_DOWN || event->type == SDL_EVENT_GAMEPAD_BUTTON_UP)) {
            use_label(event->gbutton);
        }
        return true;
    }
    continued = 0;
    return false;
}

SDL_Window* SDL_CreateWindow(const char* title, int w, int h, SDL_WindowFlags flags) {
    static const auto next = reinterpret_cast<decltype(&SDL_CreateWindow)>(dlsym(RTLD_NEXT, "SDL_CreateWindow"));
    if (std::getenv("ROMAKASE_DISPLAY") || std::getenv("ROMAKASE_OMARCHY_A")) flags |= SDL_WINDOW_FULLSCREEN;
#ifdef RK_NATIVE_TOUCH
    // SDL emulates this mode with the Wayland viewport. The physical
    // output and the compositor scale remain unchanged.
    if (rk::native::compact() && (flags & SDL_WINDOW_FULLSCREEN) && !(flags & SDL_WINDOW_HIDDEN)) {
        SDL_DisplayMode mode{};
        if (SDL_GetClosestFullscreenDisplayMode(SDL_GetPrimaryDisplay(),640,480,0,false,&mode)
            && mode.w==640 && mode.h==480) {
            auto* win = next(title,640,480,(flags & ~(SDL_WINDOW_HIGH_PIXEL_DENSITY |
                            SDL_WINDOW_FULLSCREEN)) | SDL_WINDOW_HIDDEN);
            if (!win) return nullptr;
            SDL_SetWindowFullscreenMode(win,&mode);
            SDL_SetWindowFullscreen(win,true);
            SDL_ShowWindow(win);
            SDL_SyncWindow(win);
            return win;
        }
    }
#endif
    if (has_picture || flags & SDL_WINDOW_HIDDEN || !under_gamescope()) return next(title, w, h, flags);
    SDL_Window* window = next(title, w, h, flags | SDL_WINDOW_HIDDEN);
    if (window) {
        SDL_SetWindowOpacity(window, 0);
        SDL_ShowWindow(window);
        transparent = true;
    }
    return window;
}

bool SDL_GL_SwapWindow(SDL_Window* window) {
    static const auto next = reinterpret_cast<decltype(&SDL_GL_SwapWindow)>(dlsym(RTLD_NEXT, "SDL_GL_SwapWindow"));
#ifdef RK_NATIVE_TOUCH
    rk::native::present(window);
#endif
    draw_over_game(window);
    const bool shown = next(window);
    if (transparent) SDL_SetWindowOpacity(window, 1);
    transparent = false;
    has_picture = true;
    return shown;
}

#ifdef RK_NATIVE_TOUCH
bool SDL_GetWindowSizeInPixels(SDL_Window* w, int* x, int* y) {
    static auto next = reinterpret_cast<decltype(&SDL_GetWindowSizeInPixels)>(dlsym(RTLD_NEXT, "SDL_GetWindowSizeInPixels"));
    if (!next(w,x,y)) return false;
    rk::native::pixels(x,y);
    return true;
}
#endif
