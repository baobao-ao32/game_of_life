#ifndef LIFE_UI_MAIN_WINDOW_HPP
#define LIFE_UI_MAIN_WINDOW_HPP

#pragma once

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
        [[nodiscard]] ImGuiWindowFlags window_flags() const noexcept override;

        void draw_menu_bar();
        void draw_controller_bar();
        void draw_board_area();
        void draw_board();
        void draw_board_grid(const ImVec2& image_min, const ImVec2& image_max, float cell_pixels);
        void draw_status();

    private:
        int board_zoom_ = 4;

        main_window_state& state_;
        life_simulation& simulation_;

        life_board_texture board_texture_;
    };
}

#endif  /* LIFE_UI_MAIN_WINDOW_HPP */
