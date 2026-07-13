#include "render/life_board_texture.hpp"
#include "simulation/life_simulation.hpp"

#include <stdexcept>

namespace life
{
    life_board_texture::~life_board_texture()
    {
        finalize();
    }

    bool life_board_texture::initialize(std::size_t width, std::size_t height)
    {
        finalize();

        if (width == 0 || height == 0) return false;

        constexpr auto gl_size_max = static_cast<std::size_t>(std::numeric_limits<GLsizei>::max());
        if (width > gl_size_max || height > gl_size_max) {
            return false;
        }

        width_ = width;
        height_ = height;

        pixels_.resize(width_ * height_);

        GLint previous_texture = 0;
        GLint previous_unpack_alignment = 0;

        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous_texture);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);

        glGenTextures(1, &texture_id_);

        if (texture_id_ == 0) {
            width_ = 0;
            height_ = 0;
            pixels_.clear();

            return false;
        }

        glBindTexture(GL_TEXTURE_2D, texture_id_);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

        constexpr GLint swizzle[] = {
            GL_RED, GL_RED, GL_RED, GL_ONE
        };
        glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_SWIZZLE_RGBA, swizzle);

        // 1ピクセル=1バイトとしたいので、行の4バイト境界制約を無効化する
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexImage2D(
            GL_TEXTURE_2D,
            0,
            GL_R8,
            static_cast<GLsizei>(width_),
            static_cast<GLsizei>(height_),
            0,
            GL_RED,
            GL_UNSIGNED_BYTE,
            nullptr
        );

        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
        glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);

        uploaded_revision_ = std::numeric_limits<std::uint64_t>::max();

        return true;
    }

     void life_board_texture::finalize() noexcept
    {
        if (texture_id_ != 0) {
            glDeleteTextures(1, &texture_id_);
            texture_id_ = 0;
        }

        width_ = 0;
        height_ = 0;
        pixels_.clear();

        uploaded_revision_ = std::numeric_limits<std::uint64_t>::max();
    }

    void life_board_texture::synchronize(const life_simulation& simulation) {
        if (texture_id_ == 0) {
            throw std::logic_error("Board texture is not initialized");
        }

        if (simulation.width() != width_ || simulation.height() != height_) {
            throw std::invalid_argument("Simulation and texture sizes differ");
        }

        if (uploaded_revision_ == simulation.revision()) return;

        simulation.write_texture_pixels(pixels_);

        GLint previous_texture = 0;
        GLint previous_unpack_alignment = 0;

        glGetIntegerv(GL_TEXTURE_BINDING_2D, &previous_texture);
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &previous_unpack_alignment);

        glBindTexture(GL_TEXTURE_2D, texture_id_);

        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        glTexSubImage2D(
            GL_TEXTURE_2D,
            0, 0, 0,
            static_cast<GLsizei>(width_),
            static_cast<GLsizei>(height_),
            GL_RED,
            GL_UNSIGNED_BYTE,
            pixels_.data()
        );

        glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previous_texture));
        glPixelStorei(GL_UNPACK_ALIGNMENT, previous_unpack_alignment);

        uploaded_revision_ = simulation.revision();
    }
}
