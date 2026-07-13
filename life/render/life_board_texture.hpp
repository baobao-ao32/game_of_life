#ifndef LIFE_RENDER_LIFE_BOARD_TEXTURE_HPP
#define LIFE_RENDER_LIFE_BOARD_TEXTURE_HPP

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <limits>

#include <SDL2/SDL_opengl.h>

namespace life
{
    class life_simulation;

    class life_board_texture final
    {
    public:
        life_board_texture() = default;
        life_board_texture(const life_board_texture&) = delete;
        life_board_texture(life_board_texture&&) = delete;

        ~life_board_texture();

        life_board_texture& operator=(const life_board_texture&) = delete;
        life_board_texture& operator=(life_board_texture&&) = delete;

    public:
        bool initialize(std::size_t width, std::size_t height);
        void finalize() noexcept;

        void synchronize(const life_simulation& simulation);

        [[nodiscard]] GLuint id() const noexcept
        {
            return texture_id_;
        }

        [[nodiscard]] std::size_t width() const noexcept
        {
            return width_;
        }

        [[nodiscard]] std::size_t height() const noexcept
        {
            return height_;
        }

        [[nodiscard]] bool initialized() const noexcept
        {
            return texture_id_ != 0;
        }

    private:
        GLuint texture_id_;

        std::size_t width_, height_;

        std::vector<std::uint8_t> pixels_;

        std::uint64_t uploaded_revision_ = std::numeric_limits<std::uint64_t>::max();
    };
}

#endif  /* LIFE_RENDER_LIFE_BOARD_TEXTURE_HPP */
