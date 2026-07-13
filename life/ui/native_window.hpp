#ifndef LIFE_UI_NATIVE_WINDOW_HPP
#define LIFE_UI_NATIVE_WINDOW_HPP

#pragma once

#include <string>

#include <SDL2/SDL.h>

namespace life
{
    class native_window final
    {
    public:
        native_window() noexcept;
        native_window(const native_window&) = delete;
        native_window(native_window&&) = default;

        ~native_window();

        native_window& operator=(const native_window&) = delete;
        native_window& operator=(native_window&&) = default;

    public:
        [[nodiscard]] SDL_Window* handle() const noexcept
        {
            return window_;
        }

        [[nodiscard]] SDL_GLContext gl_context() const noexcept
        {
            return gl_context_;
        }

        bool initialize(const std::string& title, int width, int height);
        void finalize() noexcept;
        void swap_buffers() const noexcept;
        void get_drawable_size(int& width, int& height) const noexcept;

    private:
        SDL_Window *window_;
        SDL_GLContext gl_context_;
    };
}

#endif  /* LIFE_UI_NATIVE_WINDOW_HPP */
