#include "main_window.hpp"

#include <cstddef>
#include <cstdint>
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
        const std::size_t columns = simulation_.width();
        const std::size_t rows = simulation_.height();
        if (columns == 0 || rows == 0) return;

        const ImVec2 available = ImGui::GetContentRegionAvail();

        const float cell_width = available.x / static_cast<float>(columns);
        const float cell_height = available.y / static_cast<float>(rows);
        const float cell_size = std::max(1.0F, std::min(cell_width, cell_height));

        const ImVec2 board_size {
            cell_size * static_cast<float>(columns),
            cell_size * static_cast<float>(rows)
        };

        // 盤面を利用可能領域の中央に置く
        const ImVec2 cursor = ImGui::GetCursorPos();

        ImGui::SetCursorPos(
            ImVec2 {
                cursor.x + std::max(0.0F, (available.x - board_size.x) / 2.0F),
                cursor.y + std::max(0.0F, (available.y - board_size.y) / 2.0F)
            }
        );

        const ImVec2 origin = ImGui::GetCursorScreenPos();

        ImGui::InvisibleButton(
            "##LifeBoard",
            board_size,
            ImGuiButtonFlags_MouseButtonLeft |
            ImGuiButtonFlags_MouseButtonRight
        );

        ImDrawList* draw_list = ImGui::GetWindowDrawList();

        constexpr ImU32 alive_color = IM_COL32(235, 235, 235, 255);
        constexpr ImU32 dead_color = IM_COL32(25, 25, 25, 255);
        constexpr ImU32 grid_color = IM_COL32(65, 65, 65, 255);

        // 盤面描画
        for (std::size_t y = 0; y < rows; ++y) {
            for (std::size_t x = 0; x < columns; ++x) {
                const ImVec2 minimum{
                    origin.x + static_cast<float>(x) * cell_size,
                    origin.y + static_cast<float>(y) * cell_size
                };
                const ImVec2 maximum{
                    minimum.x + cell_size,
                    minimum.y + cell_size
                };

                draw_list->AddRectFilled(
                    minimum, maximum,
                    simulation_.is_alive(x, y) ? alive_color : dead_color
                );

                if (state_.show_grid && cell_size >= 3.0F) {
                    draw_list->AddRect(minimum, maximum, grid_color);
                }
            }
        }

        // セルクリック時の処理
        if (ImGui::IsItemHovered() &&
            ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
            const ImVec2 mouse = ImGui::GetMousePos();

            const int x = static_cast<int>((mouse.x - origin.x) / cell_size);
            const int y = static_cast<int>((mouse.y - origin.y) / cell_size);

            if (x >= 0 && y >= 0 &&
                x < static_cast<int>(columns) && y < static_cast<int>(rows)) {
                simulation_.toggle_cell(
                    static_cast<std::size_t>(x),
                    static_cast<std::size_t>(y)
                );
            }
        }
    }

    void main_window::draw_status()
    {

    }
}
