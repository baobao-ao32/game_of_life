#ifndef LIFE_IO_RLE_CODEC_HPP
#define LIFE_IO_RLE_CODEC_HPP

#pragma once

#include <filesystem>
#include <string>
#include <string_view>

#include "pattern/life_pattern.hpp"

namespace life::rle
{
    [[nodiscard]] life_pattern decode(std::string_view source);
    [[nodiscard]] std::string encode(const life_pattern& pattern);

    [[nodiscard]] life_pattern load_file(const std::filesystem::path& path);
    void save_file(const std::filesystem::path& path, const life_pattern& pattern);
}

#endif  /* LIFE_IO_RLE_CODEC_HPP */
