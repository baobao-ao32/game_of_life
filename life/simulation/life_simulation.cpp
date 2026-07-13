#include "simulation/life_simulation.hpp"

#include <algorithm>
#include <stdexcept>


namespace life
{
    life_simulation::life_simulation() :
        life_simulation(1, 1)
    {
    }

    life_simulation::life_simulation(std::size_t width, std::size_t height) :
        width_(width),
        height_(height),
        stride_(width + 2),
        curmap_((width + 2) * (height + 2), std::uint8_t{0}),
        nextmap_((width + 2) * (height + 2), std::uint8_t{0}),
        generation_(1),
        revision_(0)
    {
        if (width == 0 || height == 0) {
            throw std::invalid_argument("Life simulation dimensions must be greater than zero");
        }
    }

    void life_simulation::update() noexcept
    {
        for(std::size_t y = 1; y <= height_; ++y) {
            auto cell_index = index(1, y);

            for(std::size_t x = 1; x <= width_; ++x, ++cell_index) {
                auto neighbors = count_neighbors(cell_index);
                nextmap_[cell_index] = static_cast<std::uint8_t>(
                    (curmap_[cell_index] != 0) ?
                    (neighbors == 2) || (neighbors == 3) :
                    (neighbors == 3));
            }
        }

        std::swap(curmap_, nextmap_);
        generation_++;
        revision_++;
    }

    void life_simulation::clear() noexcept
    {
        std::fill(curmap_.begin(), curmap_.end(), std::uint8_t{0});
        std::fill(nextmap_.begin(), nextmap_.end(), std::uint8_t{0});
        generation_ = 1;
        revision_++;
    }
    
    void life_simulation::toggle_cell(std::size_t x, std::size_t y)
    {
        if(x >= width_ || y >= height_) {
            throw std::out_of_range("Cell coordinates are outside the simulation area");
        }

        const auto cell_index = index(x + 1, y + 1);
        curmap_[cell_index] = static_cast<std::uint8_t>(curmap_[cell_index] == 0);
    
        revision_++;
    }
    
    bool life_simulation::is_alive(std::size_t x, std::size_t y) const
    {
        if(x >= width_ || y >= height_) {
            throw std::out_of_range("Cell coordinates are outside the simulation area");
        }

        return curmap_[index(x + 1, y + 1)] != 0;
    }

    void life_simulation::write_texture_pixels(std::span<std::uint8_t> destination) const
    {
        const std::size_t required_size = width_ * height_;

        if (destination.size() < required_size) {
            throw std::invalid_argument("Texture pixel buffer is too small");
        }

        for (std::size_t y = 0; y < height_; ++y) {
            const std::size_t source_row = index(1, y + 1);
            const std::size_t destination_row = y * width_;

            for (std::size_t x = 0; x < width_; ++x) {
                destination[destination_row + x] =
                    curmap_[source_row + x] != 0 ? std::uint8_t{255} : std::uint8_t{0};
            }
        }
    }

    unsigned int life_simulation::count_neighbors(std::size_t index) const noexcept
    {
        return curmap_[index - stride_ - 1] + curmap_[index - stride_] + curmap_[index - stride_ + 1] +
               curmap_[index - 1]           +                          + curmap_[index + 1] +
               curmap_[index + stride_ - 1] + curmap_[index + stride_] + curmap_[index + stride_ + 1];
    }
}
