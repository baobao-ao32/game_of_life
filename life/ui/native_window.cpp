#include <iostream>

#include "ui/native_window.hpp"

namespace life
{
    native_window::native_window() noexcept :
        window_(nullptr),
        gl_context_(nullptr)
    {
    }

    native_window::~native_window()
    {
        finalize();
    }

    bool native_window::initialize(
        const std::string& title,
        int width,
        int height) 
    {
        if (window_ != nullptr) return true;

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);

        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);
        SDL_GL_SetAttribute(SDL_GL_DEPTH_SIZE, 24);
        SDL_GL_SetAttribute(SDL_GL_STENCIL_SIZE, 8);

        window_ = SDL_CreateWindow(
            title.c_str(),
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            width,
            height,
            SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE | SDL_WINDOW_ALLOW_HIGHDPI
        );
        if (window_ == nullptr) {
            std::cerr << "SDL_CreateWindow failed: "
                      << SDL_GetError()
                      << std::endl;
            return false;
        }

        gl_context_ = SDL_GL_CreateContext(window_);
        if (gl_context_ == nullptr) {
            std::cerr << "SDL_GL_CreateContext failed: "
                      << SDL_GetError()
                      << std::endl;
            finalize();
            return false;
        }

        if (SDL_GL_MakeCurrent(window_, gl_context_) != 0) {
            std::cerr << "SDL_GL_MakeCurrent failed: "
                      << SDL_GetError()
                      << std::endl;
            finalize();
            return false;
        }

        if (SDL_GL_SetSwapInterval(1) != 0) {
            std::cerr << "Warning: VSync could not be enabled: "
                      << SDL_GetError()
                      << std::endl;
        }

        return true;
    }

    void native_window::finalize() noexcept
    {
        if (gl_context_ != nullptr) {
            SDL_GL_DeleteContext(gl_context_);
            gl_context_ = nullptr;
        }

        if (window_ != nullptr) {
            SDL_DestroyWindow(window_);
            window_ = nullptr;
        }
    }

    void native_window::swap_buffers() const noexcept
    {
        if (window_ != nullptr) {
            SDL_GL_SwapWindow(window_);
        }
    }

    void native_window::get_drawable_size(int& width, int& height) const noexcept
    {
        if (window_ == nullptr) {
            width = 0;
            height = 0;
            return;
        }

        SDL_GL_GetDrawableSize(window_, &width, &height);
    }
}
