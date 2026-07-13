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
            const char *run_label = state_.simulation_running ? "Pause##RunPause" : "Run##RunPause";

            if (ImGui::Button(run_label)) {
                state_.simulation_running = !state_.simulation_running;
            }

            ImGui::SameLine();

            ImGui::BeginDisabled(state_.simulation_running);

            if (ImGui::Button("Step")) {
                state_.step_requested = true;
            }

            ImGui::EndDisabled();

            ImGui::SameLine();

            if (ImGui::Button("Clear")) {
                simulation_.clear();
            }

            ImGui::SameLine();

            if (ImGui::Button("Randomize")) {
            //    simulation_.randomize();
            }

            ImGui::SameLine();
            ImGui::Spacing();
            ImGui::SameLine();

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
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse
        );

        ImGui::PopStyleVar();

        if (visible) draw_board();

        ImGui::EndChild();
    }

    void main_window::draw_board()
    {
        board_texture_.synchronize(simulation_);

        const ImVec2 available = ImGui::GetContentRegionAvail();

        if (available.x <= 0.0F || available.y <= 0.0F) return;

        const float board_width = static_cast<float>(simulation_.width());
        const float board_height = static_cast<float>(simulation_.height());
        const float scale = std::min(
            available.x / board_width,
            available.y / board_height
        );
        const ImVec2 image_size {
            board_width * scale,
            board_height * scale
        };


        // 盤面を利用可能領域の中央に置く
        const ImVec2 cursor = ImGui::GetCursorPos();

        ImGui::SetCursorPos(
            ImVec2 {
                cursor.x + (available.x - image_size.x) * 0.5F,
                cursor.y + (available.y - image_size.y) * 0.5F,
            }
        );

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

            const float normalized_x = (mouse.x - image_min.x) / (image_max.x - image_min.x);
            const float normalized_y = (mouse.y - image_min.y) / (image_max.y - image_min.y);

            std::size_t x = static_cast<std::size_t>(normalized_x * board_width);
            std::size_t y = static_cast<std::size_t>(normalized_y * board_height);

            x = std::min(x, simulation_.width() - 1);
            y = std::min(y, simulation_.height() - 1 );

            simulation_.toggle_cell(x, y);
        }

        // グリッド描画（十分に拡大されているときのみ）
        if (state_.show_grid && scale >= 4.0F) {
            ImDrawList* draw_list = ImGui::GetWindowDrawList();
            constexpr ImU32 grid_color = IM_COL32(80, 80, 80, 255);

            for (std::size_t x = 0; x <= simulation_.width(); ++x) {
                const float screen_x = image_min.x + static_cast<float>(x) * scale;

                draw_list->AddLine(
                    ImVec2 { screen_x, image_min.y },
                    ImVec2 { screen_x, image_max.y },
                    grid_color
                );
            }

            for (std::size_t y = 0; y <= simulation_.height(); ++y) {
                const float screen_y = image_min.y + static_cast<float>(y) * scale;

                draw_list->AddLine(
                    ImVec2 { image_min.x, screen_y },
                    ImVec2 { image_max.x, screen_y },
                    grid_color
                );
            }
        }
    }

    void main_window::draw_status()
    {

    }
}
