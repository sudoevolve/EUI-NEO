#pragma once

#include <SDL.h>

namespace core::detail {

inline bool sdlFileDropHasGlobalPosition(const char* driver) {
    // SDL falls back to its focus-relative mouse cache when a video driver
    // cannot query global coordinates. In particular, Wayland DnD motion does
    // not update that cache, so it must not be used to select a drop target.
    return driver != nullptr &&
        (SDL_strcmp(driver, "windows") == 0 || SDL_strcmp(driver, "x11") == 0 ||
         SDL_strcmp(driver, "cocoa") == 0);
}

inline bool sdlFileDropPosition(SDL_Window* window, double& x, double& y) {
    x = y = 0.0;
    if (window == nullptr || !sdlFileDropHasGlobalPosition(SDL_GetCurrentVideoDriver())) {
        return false;
    }
    int mouseX = 0, mouseY = 0, windowX = 0, windowY = 0;
    SDL_GetGlobalMouseState(&mouseX, &mouseY);
    SDL_GetWindowPosition(window, &windowX, &windowY);
    x = static_cast<double>(mouseX) - windowX;
    y = static_cast<double>(mouseY) - windowY;
    return true;
}

} // namespace core::detail
