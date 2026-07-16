#ifndef LIFE_UI_MAIN_WINDOW_HPP
#define LIFE_UI_MAIN_WINDOW_HPP

#pragma once

#include <array>
#include <cstddef>
#include <optional>
#include <string>

#include "ui/gui_window.hpp"
#include "simulation/life_simulation.hpp"
#include "render/life_board_texture.hpp"

namespace life
{
    struct main_window_state
    {
        bool simulation_running = false;
        bool step_requested = false;
        bool quit_requested = false;
        bool simulation_controls_locked = false;

        float steps_per_second = 10.0F;
        bool show_grid = true;
    };

    class main_window final : public gui_window
    {
    public:
        explicit main_window(main_window_state& state, life_simulation& simu);

        bool initialize();
        void finalize() noexcept;

        virtual void draw() override;

    private:
        enum class board_tool
        {
            edit_cells,
            select_template,
            place_pattern
        };

        enum class file_dialog_action
        {
            none,
            save_map,
            load_map,
            save_template,
            load_pattern
        };

        struct board_cell
        {
            std::size_t x = 0;
            std::size_t y = 0;
        };

    private:
        [[nodiscard]] ImGuiWindowFlags window_flags() const noexcept override;

        void draw_menu_bar();
        void draw_controller_bar();
        void draw_board_area();
        void draw_board();
        void draw_board_grid(const ImVec2& image_min, const ImVec2& image_max, float cell_pixels);
        void draw_selection_overlay(const ImVec2& image_min, float cell_pixels) const;
        void draw_pattern_preview(
            const ImVec2& image_min,
            const ImVec2& image_max,
            float cell_pixels,
            board_cell origin,
            bool fits) const;
        void draw_status();
        void draw_file_dialog();

        [[nodiscard]] std::optional<board_cell> mouse_cell(
            const ImVec2& image_min,
            const ImVec2& image_max,
            float cell_pixels,
            bool clamp_to_board) const;

        void begin_template_selection();
        void cancel_board_tool();
        void open_file_dialog(file_dialog_action action, const char* default_path);
        void execute_file_dialog_action();
        void set_status(std::string message, bool error = false);

    private:
        static constexpr const char* file_dialog_popup_id_ = "RLE file##RleFileDialog";

        int board_zoom_ = 4;

        main_window_state& state_;
        life_simulation& simulation_;

        life_board_texture board_texture_;

        board_tool board_tool_ = board_tool::edit_cells;

        bool selection_dragging_ = false;
        board_cell selection_anchor_ {};
        board_cell selection_cursor_ {};
        std::optional<life_pattern> pending_template_;
        std::optional<life_pattern> loaded_pattern_;

        file_dialog_action file_dialog_action_ = file_dialog_action::none;
        bool file_dialog_open_requested_ = false;
        std::array<char, 1024> file_path_ {};
        std::string file_dialog_error_;

        std::string status_message_;
        bool status_is_error_ = false;
    };
}

#endif  /* LIFE_UI_MAIN_WINDOW_HPP */
