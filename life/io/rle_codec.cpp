#include <algorithm>
#include <cctype>
#include <fstream>
#include <limits>
#include <sstream>
#include <stdexcept>
#include <utility>

#include "io/rle_codec.hpp"

namespace
{
    std::string_view trim(std::string_view text) noexcept
    {
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.front())) != 0) {
            text.remove_prefix(1);
        }
        while (!text.empty() && std::isspace(static_cast<unsigned char>(text.back())) != 0) {
            text.remove_suffix(1);
        }
        return text;
    }

    std::size_t parse_size(std::string_view text, std::string_view field_name)
    {
        text = trim(text);
        if (text.empty()) {
            throw std::runtime_error("RLE header field is empty: " + std::string(field_name));
        }

        std::size_t value = 0;
        for (const char character : text) {
            if (std::isdigit(static_cast<unsigned char>(character)) == 0) {
                throw std::runtime_error("RLE header field is not an unsigned integer: " + std::string(field_name));
            }

            const auto digit = static_cast<std::size_t>(character - '0');
            if (value > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
                throw std::overflow_error("RLE header field is too large: " + std::string(field_name));
            }
            value = value * 10 + digit;
        }

        if (value == 0) {
            throw std::runtime_error("RLE dimensions must be greater than zero");
        }

        return value;
    }

    struct parsed_header
    {
        std::size_t width = 0;
        std::size_t height = 0;
    };

    parsed_header parse_header(std::string_view line)
    {
        parsed_header result;
        bool has_width = false;
        bool has_height = false;

        while (!line.empty()) {
            const auto comma = line.find(',');
            const auto field = trim(line.substr(0, comma));

            const auto equal = field.find('=');
            if (equal == std::string_view::npos) {
                throw std::runtime_error("Invalid RLE header field");
            }

            const auto name = trim(field.substr(0, equal));
            const auto value = trim(field.substr(equal + 1));
            if (name == "x") {
                result.width = parse_size(value, "x");
                has_width = true;
            }
            else if (name == "y") {
                result.height = parse_size(value, "y");
                has_height = true;
            }
            // rule and unknown extension fields are intentionally ignored.

            if (comma == std::string_view::npos) break;
            line.remove_prefix(comma + 1);
        }

        if (!has_width || !has_height) {
            throw std::runtime_error("RLE header must contain x and y dimensions");
        }

        return result;
    }

    void append_run(std::string& destination, std::size_t count, char symbol)
    {
        if (count == 0) return;
        if (count > 1) destination += std::to_string(count);
        destination.push_back(symbol);
    }

    std::string wrap_body(std::string_view body, std::size_t maximum_line_length)
    {
        std::string result;
        std::size_t line_length = 0;

        for (const char character : body) {
            if (line_length >= maximum_line_length) {
                result.push_back('\n');
                line_length = 0;
            }

            result.push_back(character);
            ++line_length;
        }

        if (result.empty() || result.back() != '\n') {
            result.push_back('\n');
        }

        return result;
    }
}

namespace life::rle
{
    [[nodiscard]] life_pattern decode(std::string_view source)
    {
        parsed_header header;
        bool header_found = false;
        std::string body;

        while(!source.empty()) {
            const auto newline = source.find('\n');
            auto line = source.substr(0, newline);
            if(!line.empty() && line.back() == '\r') line.remove_suffix(1);

            const auto stripped = trim(line);
            if(!header_found) {
                if(!stripped.empty() && stripped.front() != '#') {
                    header = parse_header(stripped);
                    header_found = true;
                }
            }
            else if(!stripped.empty() && stripped.front() != '#') {
                body.append(stripped);
            }

            if(newline == std::string_view::npos) break;
            source.remove_prefix(newline + 1);
        }

        if (!header_found) {
            throw std::runtime_error("RLE header was not found");
        }

        life_pattern pattern(header.width, header.height);
        std::size_t x = 0;
        std::size_t y = 0;
        std::size_t run_count = 0;
        bool terminated = false;

        const auto consume_count = [&run_count]() {
            const std::size_t count = run_count == 0 ? 1 : run_count;
            run_count = 0;
            return count;
        };

        for (const char character : body) {
            if (std::isspace(static_cast<unsigned char>(character)) != 0) continue;

            if (std::isdigit(static_cast<unsigned char>(character)) != 0) {
                const auto digit = static_cast<std::size_t>(character - '0');
                if (run_count > (std::numeric_limits<std::size_t>::max() - digit) / 10) {
                    throw std::overflow_error("RLE run length is too large");
                }
                run_count = run_count * 10 + digit;
                continue;
            }

            switch (character) {
            case 'b':
            case 'o': { // active / inactive cell
                const std::size_t count = consume_count();
                if (y >= header.height || count > header.width - x) {
                    throw std::runtime_error("RLE cell run exceeds declared dimensions");
                }

                if (character == 'o') {
                    for (std::size_t i = 0; i < count; ++i) {
                        pattern.set_alive(x + i, y);
                    }
                }
                x += count;
                break;
            }

            case '$': { // next line
                const std::size_t count = consume_count();
                if (count > header.height - y) {
                    throw std::runtime_error("RLE row run exceeds declared height");
                }
                y += count;
                x = 0;
                break;
            }

            case '!': // end of pattern
                if (run_count != 0) {
                    throw std::runtime_error("RLE run length is not followed by a symbol");
                }
                terminated = true;
                break;

            default:
                throw std::runtime_error(std::string("Invalid character in RLE body: ") + character);
            }

            if (terminated) break;
        }

        if (!terminated) {
            throw std::runtime_error("RLE body is missing the terminating '!' character");
        }

        return pattern;
    }

    [[nodiscard]] std::string encode(const life_pattern& pattern)
    {
        if (pattern.width() == 0 || pattern.height() == 0) {
            throw std::invalid_argument("Cannot encode an empty life pattern");
        }

        std::string body;

        std::size_t last_nonempty_row = pattern.height();
        while (last_nonempty_row > 0) {
            const std::size_t y = last_nonempty_row - 1;
            bool row_has_live_cell = false;
            for (std::size_t x = 0; x < pattern.width(); ++x) {
                if (pattern.is_alive(x, y)) {
                    row_has_live_cell = true;
                    break;
                }
            }

            if (row_has_live_cell) break;
            --last_nonempty_row;
        }

        std::size_t pending_row_breaks = 0;

        for (std::size_t y = 0; y < last_nonempty_row; ++y) {
            if (y != 0) ++pending_row_breaks;

            std::size_t last_live_column = pattern.width();
            while (last_live_column > 0 && !pattern.is_alive(last_live_column - 1, y)) {
                --last_live_column;
            }

            if (last_live_column == 0) continue;

            append_run(body, pending_row_breaks, '$');
            pending_row_breaks = 0;

            bool current_alive = pattern.is_alive(0, y);
            std::size_t run_length = 1;

            for (std::size_t x = 1; x < last_live_column; ++x) {
                const bool alive = pattern.is_alive(x, y);
                if (alive == current_alive) {
                    ++run_length;
                }
                else {
                    append_run(body, run_length, current_alive ? 'o' : 'b');
                    current_alive = alive;
                    run_length = 1;
                }
            }
            append_run(body, run_length, current_alive ? 'o' : 'b');
        }

        body.push_back('!');

        std::string result;
        result += "x = " + std::to_string(pattern.width());
        result += ", y = " + std::to_string(pattern.height());
        result += ", rule = B3/S23\n";
        result += wrap_body(body, 70);
        return result;
    }

    [[nodiscard]] life_pattern load_file(const std::filesystem::path& path)
    {
        std::ifstream input(path, std::ios::binary);
        if (!input) {
            throw std::runtime_error("Failed to open RLE file for reading: " + path.string());
        }

        std::ostringstream buffer;
        buffer << input.rdbuf();
        if (!input.good() && !input.eof()) {
            throw std::runtime_error("Failed to read RLE file: " + path.string());
        }

        return decode(buffer.str());
    }

    void save_file(const std::filesystem::path& path, const life_pattern& pattern)
    {
        std::ofstream output(path, std::ios::binary | std::ios::trunc);
        if (!output) {
            throw std::runtime_error("Failed to open RLE file for writing: " + path.string());
        }

        output << encode(pattern);
        if (!output) {
            throw std::runtime_error("Failed to write RLE file: " + path.string());
        }
    }
}
