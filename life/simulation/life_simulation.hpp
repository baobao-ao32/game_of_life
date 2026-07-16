#ifndef LIFE_LIFE_SIMULATION_HPP
#define LIFE_LIFE_SIMULATION_HPP

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>
#include <span>

#include "pattern/life_pattern.hpp"

namespace life
{
    class life_simulation
    {
    public:
        life_simulation();
        explicit life_simulation(std::size_t width, std::size_t height);

        life_simulation(const life_simulation&) = default;
        life_simulation(life_simulation&&) = default;

        ~life_simulation() {}

        life_simulation& operator=(const life_simulation&) = default;
        life_simulation& operator=(life_simulation&&) = default;

    public:
        void update() noexcept;
        void clear() noexcept;

        void toggle_cell(std::size_t x, std::size_t y);
        bool is_alive(std::size_t x, std::size_t y) const;

        [[nodiscard]] life_pattern snapshot() const;
        [[nodiscard]] life_pattern extract_pattern(
            std::size_t x,
            std::size_t y,
            std::size_t width,
            std::size_t height) const;

        void replace_map(const life_pattern& pattern);
        void place_pattern(
            const life_pattern& pattern,
            std::size_t destination_x,
            std::size_t destination_y);

        void write_texture_pixels(std::span<std::uint8_t> destination) const;
        
        std::size_t width() const noexcept
        {
            return width_;
        }

        std::size_t height() const noexcept
        {
            return height_;
        }

        std::uint64_t generation() const noexcept
        {
            return generation_;
        }

        std::uint64_t revision() const noexcept
        {
            return revision_;
        }

    private:
        std::size_t index(std::size_t x, std::size_t y) const noexcept
        {
            return y * stride_ + x;
        }

        unsigned int count_neighbors(std::size_t index) const noexcept;

    private:
        std::size_t width_, height_;
        std::size_t stride_;    // 番兵を含めた1行当たりの要素数

        std::vector<std::uint8_t> curmap_;
        std::vector<std::uint8_t> nextmap_;

        std::uint64_t generation_;

        std::uint64_t revision_;
    };
}

#endif  /* LIFE_LIFE_SIMULATION_HPP */
