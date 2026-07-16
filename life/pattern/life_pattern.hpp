#ifndef LIFE_PATTERN_LIFE_PATTERN_HPP
#define LIFE_PATTERN_LIFE_PATTERN_HPP

#pragma once

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <vector>

namespace life
{
    class life_pattern
    {
    public:
        life_pattern() = default;

        explicit life_pattern(std::size_t width, std::size_t height) :
            width_(width),
            height_(height),
            cells_(checked_area(width, height), std::uint8_t{0})
        {
            if (width == 0 || height == 0) {
                throw std::invalid_argument("Life pattern dimensions must be greater than zero");
            }
        }

    public:
        [[nodiscard]] std::size_t width() const noexcept
        {
            return width_;
        }

        [[nodiscard]] std::size_t height() const noexcept
        {
            return height_;
        }

        [[nodiscard]] bool is_alive(std::size_t x, std::size_t y) const
        {
            validate_coordinates(x, y);
            return cells_[index(x, y)] != 0;
        }

        void set_alive(std::size_t x, std::size_t y, bool alive = true)
        {
            validate_coordinates(x, y);
            cells_[index(x, y)] = static_cast<std::uint8_t>(alive);
        }

    private:
        static std::size_t checked_area(std::size_t width, std::size_t height)
        {
            if (height != 0 && width > static_cast<std::size_t>(-1) / height) {
                throw std::overflow_error("Life pattern dimensions are too large");
            }

            return width * height;
        }

        [[nodiscard]] std::size_t index(std::size_t x, std::size_t y) const noexcept
        {
            return y * width_ + x;
        }

        void validate_coordinates(std::size_t x, std::size_t y) const
        {
            if (x >= width_ || y >= height_) {
                throw std::out_of_range("Pattern cell coordinates are outside the pattern area");
            }
        }

    private:
        std::size_t width_ = 0;
        std::size_t height_ = 0;
        std::vector<std::uint8_t> cells_;
    };
}

#endif  /* LIFE_PATTERN_LIFE_PATTERN_HPP */
