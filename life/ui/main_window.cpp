#include "main_window.hpp"

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <cinttypes>
#include <algorithm>

namespace life
{
    main_window::main_window(main_window_state& state, life_simulation& simu) :
        gui_window("life_main", false),
        state_(state),
        simulation_(simu),
        board_texture_()
    {
    }

    bool main_window::initialize()
    {
        return board_texture_.initialize(simulation_.width(), simulation_.height());
    }

    void main_window::finalize() noexcept
    {
        board_texture_.finalize();
    }

    void main_window::draw()
    {
        const ImGuiViewport *viewport = ImGui::GetMainViewport();

        // SDLクライアント領域全体へ毎フレーム固定する
        ImGui::SetNextWindowPos(viewport->Pos, ImGuiCond_Always);
        ImGui::SetNextWindowSize(viewport->Size, ImGuiCond_Always);

        // SDLウィンドウの端とImGuiウィンドウの間に隙間や丸みができないようにする
        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0F);
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{0.0F, 0.0F});

        const bool visible = ImGui::Begin("##MainWindow", nullptr, window_flags());
        ImGui::PopStyleVar(3);

        if (visible) {
            draw_menu_bar();
            draw_controller_bar();
            draw_board_area();
            draw_status();
        }

        ImGui::End();
    }

    ImGuiWindowFlags main_window::window_flags() const noexcept
    {
        return ImGuiWindowFlags_MenuBar |
               ImGuiWindowFlags_NoTitleBar |
               ImGuiWindowFlags_NoResize |
               ImGuiWindowFlags_NoMove |
               ImGuiWindowFlags_NoCollapse |
               ImGuiWindowFlags_NoSavedSettings |
               ImGuiWindowFlags_NoBringToFrontOnFocus |
               ImGuiWindowFlags_NoNavFocus |
               ImGuiWindowFlags_NoScrollbar |
               ImGuiWindowFlags_NoScrollWithMouse;
    }

    void main_window::draw_menu_bar()
    {
        if (!ImGui::BeginMenuBar()) return;

        if (ImGui::BeginMenu("File")) {
            if (ImGui::MenuItem("Exit", "Alt+F4")) {
                state_.quit_requested = true;
            }

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Simulation")) {
            const char* run_label = state_.simulation_running ? "Pause" : "Run";
            if (ImGui::MenuItem(run_label, "Space")) {
                state_.simulation_running = !state_.simulation_running;
            }

            const bool can_step = !state_.simulation_running;
            if (ImGui::MenuItem("Step", "Enter", false,can_step)) {
                state_.step_requested = true;
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Clear")) {
                simulation_.clear();
            }

            //if (ImGui::MenuItem("Randomize")) {
            //    simulation_.randomize();
            //}

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View")) {
            ImGui::MenuItem("Grid", nullptr, &state_.show_grid);

            ImGui::EndMenu();
        }

        ImGui::EndMenuBar();
    }

    void main_window::draw_controller_bar()
    {
        const ImGuiStyle& style = ImGui::GetStyle();

        const float controller_height = 
            ImGui::GetFrameHeight() + style.WindowPadding.y * 2.0F;

        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{8.0F, 5.0F});
        ImGui::PushStyleColor(
            ImGuiCol_ChildBg,
            ImGui::GetStyleColorVec4(
                ImGuiCol_MenuBarBg
            )
        );

        const bool visible = ImGui::BeginChild(
            "##ControllerBar",
            ImVec2{0.0F, controller_height},
            ImGuiChildFlags_Borders,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
        );

        ImGui::PopStyleColor();
        ImGui::PopStyleVar();

        if (visible) {
            // Run / Pause button
            const char *run_label = state_.simulation_running ? "Pause##RunPause" : "Run##RunPause";
            if (ImGui::Button(run_label)) {
                state_.simulation_running = !state_.simulation_running;
            }

            ImGui::SameLine();

            // Step button
            ImGui::BeginDisabled(state_.simulation_running);
            if (ImGui::Button("Step")) {
                state_.step_requested = true;
            }
            ImGui::EndDisabled();

            ImGui::SameLine();

            // Clear button
            if (ImGui::Button("Clear")) {
                simulation_.clear();
            }

            ImGui::SameLine();

            // Random initialization button
            if (ImGui::Button("Randomize")) {
            //    simulation_.randomize();
            }

            ImGui::SameLine();
            ImGui::Spacing();
            ImGui::SameLine();

            // Speed adjustment slider
            ImGui::TextUnformatted("Speed");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(160.0F);
            ImGui::SliderFloat(
                "##StepsPerSecond",
                &state_.steps_per_second,
                1.0F,
                60.0F,
                "%.0f steps/s"
            );

            ImGui::SameLine();
            ImGui::Spacing();
            ImGui::SameLine();

            // Zoom slider
            ImGui::TextUnformatted("Zoom");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(120.0F);
            ImGui::SliderInt(
                "##BoardZoom",
                &board_zoom_,
                1,
                32,
                "%dx"
            );

            ImGui::SameLine();

            if (ImGui::Button("1:1")) {
                board_zoom_ = 1;
            }

            // Display generation
            ImGui::SameLine();
            ImGui::Spacing();
            ImGui::SameLine();
            ImGui::Text("Generation: %" PRIu64, simulation_.generation());
        }

        ImGui::EndChild();
    }

    void main_window::draw_board_area()
    {
        ImGui::PushStyleVar(
            ImGuiStyleVar_WindowPadding,
            ImVec2{0.0F, 0.0F}
        );

        const bool visible = ImGui::BeginChild(
            "##BoardArea",
            ImVec2{0.0F, 0.0F},
            ImGuiChildFlags_None,
            ImGuiWindowFlags_HorizontalScrollbar
        );

        ImGui::PopStyleVar();

        if (visible) draw_board();

        ImGui::EndChild();
    }

    void main_window::draw_board()
    {
        board_texture_.synchronize(simulation_);

        const float cell_pixels = static_cast<float>(board_zoom_);
        const ImVec2 image_size {
            static_cast<float>(simulation_.width()) * cell_pixels,
            static_cast<float>(simulation_.height()) * cell_pixels
        };

        const ImVec2 available = ImGui::GetContentRegionAvail();
        if (available.x <= 0.0F || available.y <= 0.0F) return;

        //
        // 画像が表示領域より小さい場合だけ中央に置く
        // 大きい場合は左上から描画
        //
        ImVec2 image_position = ImGui::GetCursorScreenPos();
        if (image_size.x < available.x) {
            image_position.x += (available.x - image_size.x) * 0.5F;
        }
        if (image_size.y < available.y) {
            image_position.y += (available.y - image_size.y) * 0.5F;
        }

        image_position.x = std::floor(image_position.x);
        image_position.y = std::floor(image_position.y);
        ImGui::SetCursorScreenPos(image_position);

        const ImTextureRef texture_reference {
            static_cast<ImTextureID>(board_texture_.id())
        };
        ImGui::Image(texture_reference, image_size);

        const ImVec2 image_min = ImGui::GetItemRectMin();
        const ImVec2 image_max = ImGui::GetItemRectMax();

        // セルクリック時の処理
        if (ImGui::IsItemHovered() &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            const ImVec2 mouse = ImGui::GetMousePos();

            const float local_x = mouse.x - image_min.x;
            const float local_y = mouse.y - image_min.y;

            std::size_t x = std::min(
                static_cast<std::size_t>(local_x / cell_pixels),
                simulation_.width() - 1
            );
            std::size_t y = std::min(
                static_cast<std::size_t>(local_y / cell_pixels),
                simulation_.height() - 1
            );

            simulation_.toggle_cell(x, y);
        }

        draw_board_grid(image_min, image_max, cell_pixels);

    }

    void main_window::draw_board_grid(
        const ImVec2& image_min,
        const ImVec2& image_max,
        float cell_pixels)
    {
        if(!state_.show_grid) return;

        if(cell_pixels < 4.0F) return;  // セルサイズが小さすぎる場合は表示しない

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        constexpr ImU32 grid_color = IM_COL32(80, 80, 80, 255);

        for (std::size_t x = 0; x <= simulation_.width(); ++x) {
            const float screen_x = std::floor(image_min.x + static_cast<float>(x) * cell_pixels) + 0.5F;

            draw_list->AddLine(
                ImVec2 { screen_x, image_min.y },
                ImVec2 { screen_x, image_max.y },
                grid_color
            );
        }

        for (std::size_t y = 0; y <= simulation_.height(); ++y) {
            const float screen_y = std::floor(image_min.y + static_cast<float>(y) * cell_pixels) + 0.5F;

            draw_list->AddLine(
                ImVec2 { image_min.x, screen_y },
                ImVec2 { image_max.x, screen_y },
                grid_color
            );
        }
    }

    void main_window::draw_status()
    {

    }
}
