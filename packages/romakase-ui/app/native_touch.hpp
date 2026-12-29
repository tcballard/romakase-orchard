#pragma once

// Loaded only in the external game, with the SDL version used by that game.
namespace rk::native {
bool compact();
void event(const SDL_Event& e);
void present(SDL_Window* window);
void pump();
void pixels(int* width, int* height);
}
