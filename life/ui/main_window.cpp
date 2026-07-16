#include "main_window.hpp"

#include "io/rle_codec.hpp"

#include <cstddef>
#include <cstdint>
#include <cmath>
#include <cinttypes>
#include <algorithm>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>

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
            draw_file_dialog();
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
            const bool tool_active = board_tool_ != board_tool::edit_cells;

            const char* run_label = state_.simulation_running ? "Pause" : "Run";
            if (ImGui::MenuItem(run_label, "Space", false, !tool_active)) {
                state_.simulation_running = !state_.simulation_running;
            }

            const bool can_step = !state_.simulation_running && !tool_active;
            if (ImGui::MenuItem("Step", "Enter", false, can_step)) {
                state_.step_requested = true;
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Clear")) {
                simulation_.clear();
            }

            //if (ImGui::MenuItem("Randomize")) {
            //    simulation_.randomize();
            //}

            ImGui::Separator();

            if (ImGui::MenuItem("Save Map...")) {
                open_file_dialog(file_dialog_action::save_map, "map.rle");
            }

            if (ImGui::MenuItem("Load Map...")) {
                state_.simulation_running = false;
                open_file_dialog(file_dialog_action::load_map, "map.rle");
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Save Template...")) {
                begin_template_selection();
            }

            if (ImGui::MenuItem("Load Pattern...")) {
                state_.simulation_running = false;
                open_file_dialog(file_dialog_action::load_pattern, "pattern.rle");
            }

            if (ImGui::MenuItem("Cancel Pattern Tool", "Esc", false, tool_active)) {
                cancel_board_tool();
            }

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
            const bool tool_active = board_tool_ != board_tool::edit_cells;

            // Run / Pause button
            const char *run_label = state_.simulation_running ? "Pause##RunPause" : "Run##RunPause";
            ImGui::BeginDisabled(tool_active);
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
        const float status_height = ImGui::GetFrameHeightWithSpacing();

        ImGui::PushStyleVar(
            ImGuiStyleVar_WindowPadding,
            ImVec2{0.0F, 0.0F}
        );

        const bool visible = ImGui::BeginChild(
            "##BoardArea",
            ImVec2{0.0F, -status_height},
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
        const bool item_hovered = ImGui::IsItemHovered();

        if (board_tool_ != board_tool::edit_cells && !ImGui::IsPopupOpen(file_dialog_popup_id_) &&
            (ImGui::IsKeyPressed(ImGuiKey_Escape) || ImGui::IsMouseClicked(ImGuiMouseButton_Right))) {
            cancel_board_tool();
        }

        const auto hovered_cell = mouse_cell(image_min, image_max, cell_pixels, false);

        if (board_tool_ == board_tool::edit_cells) {
            if (item_hovered && hovered_cell.has_value() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                simulation_.toggle_cell(hovered_cell->x, hovered_cell->y);
            }
        }
        else if (board_tool_ == board_tool::select_template) {
            if (item_hovered && hovered_cell.has_value() && ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                selection_dragging_ = true;
                selection_anchor_ = *hovered_cell;
                selection_cursor_ = *hovered_cell;
                pending_template_.reset();
            }

            if (selection_dragging_) {
                const auto current_cell = mouse_cell(image_min, image_max, cell_pixels, true);
                if (current_cell.has_value()) {
                    selection_cursor_ = *current_cell;
                }

                if (ImGui::IsMouseReleased(ImGuiMouseButton_Left)) {
                    selection_dragging_ = false;

                    const std::size_t min_x = std::min(selection_anchor_.x, selection_cursor_.x);
                    const std::size_t min_y = std::min(selection_anchor_.y, selection_cursor_.y);
                    const std::size_t max_x = std::max(selection_anchor_.x, selection_cursor_.x);
                    const std::size_t max_y = std::max(selection_anchor_.y, selection_cursor_.y);

                    pending_template_ = simulation_.extract_pattern(
                        min_x, min_y,
                        max_x - min_x + 1,
                        max_y - min_y + 1);

                    open_file_dialog(file_dialog_action::save_template, "template.rle");
                }
            }
        }
        else if (board_tool_ == board_tool::place_pattern &&
                 loaded_pattern_.has_value() &&
                 item_hovered && hovered_cell.has_value()) {
            const life_pattern& pattern = *loaded_pattern_;
            const bool fits =
                pattern.width() <= simulation_.width() - hovered_cell->x &&
                pattern.height() <= simulation_.height() - hovered_cell->y;

            draw_pattern_preview(
                image_min, image_max,
                cell_pixels, *hovered_cell,
                fits);

            if (ImGui::IsMouseClicked(ImGuiMouseButton_Left)) {
                if (fits) {
                    simulation_.place_pattern(pattern, hovered_cell->x, hovered_cell->y);
                    set_status(
                        "Pattern placed at (" +
                        std::to_string(hovered_cell->x) + ", " +
                        std::to_string(hovered_cell->y) + ").");
                }
                else {
                    set_status("Pattern does not fit at this position.", true);
                }
            }
        }

        draw_board_grid(image_min, image_max, cell_pixels);

        if (board_tool_ == board_tool::select_template &&
            (selection_dragging_ || pending_template_.has_value())) {
            draw_selection_overlay(image_min, cell_pixels);
        }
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

        void main_window::draw_selection_overlay(
        const ImVec2& image_min,
        float cell_pixels) const
    {
        const std::size_t min_x =
            std::min(selection_anchor_.x, selection_cursor_.x);
        const std::size_t min_y =
            std::min(selection_anchor_.y, selection_cursor_.y);
        const std::size_t max_x =
            std::max(selection_anchor_.x, selection_cursor_.x);
        const std::size_t max_y =
            std::max(selection_anchor_.y, selection_cursor_.y);

        const ImVec2 rectangle_min {
            image_min.x + static_cast<float>(min_x) * cell_pixels,
            image_min.y + static_cast<float>(min_y) * cell_pixels
        };
        const ImVec2 rectangle_max {
            image_min.x + static_cast<float>(max_x + 1) * cell_pixels,
            image_min.y + static_cast<float>(max_y + 1) * cell_pixels
        };

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->AddRectFilled(
            rectangle_min,
            rectangle_max,
            IM_COL32(255, 210, 64, 45));
        draw_list->AddRect(
            rectangle_min,
            rectangle_max,
            IM_COL32(255, 210, 64, 255),
            0.0F,
            0,
            2.0F);
    }

    void main_window::draw_pattern_preview(
        const ImVec2& image_min,
        const ImVec2& image_max,
        float cell_pixels,
        board_cell origin,
        bool fits) const
    {
        if (!loaded_pattern_.has_value()) return;

        const life_pattern& pattern = *loaded_pattern_;
        const ImVec2 pattern_min {
            image_min.x + static_cast<float>(origin.x) * cell_pixels,
            image_min.y + static_cast<float>(origin.y) * cell_pixels
        };
        const ImVec2 pattern_max {
            pattern_min.x + static_cast<float>(pattern.width()) * cell_pixels,
            pattern_min.y + static_cast<float>(pattern.height()) * cell_pixels
        };

        ImDrawList* draw_list = ImGui::GetWindowDrawList();
        draw_list->PushClipRect(image_min, image_max, true);

        const ImU32 live_color = fits
            ? IM_COL32(80, 220, 120, 150)
            : IM_COL32(240, 80, 80, 120);
        const ImU32 border_color = fits
            ? IM_COL32(80, 220, 120, 255)
            : IM_COL32(240, 80, 80, 255);

        const ImVec2 window_min = ImGui::GetWindowPos();
        const ImVec2 window_size = ImGui::GetWindowSize();
        const ImVec2 window_max {
            window_min.x + window_size.x,
            window_min.y + window_size.y
        };

        const auto visible_start = [](float clip_min, float pattern_origin, float pixels) {
            if (clip_min <= pattern_origin) return std::size_t{0};
            return static_cast<std::size_t>(
                std::floor((clip_min - pattern_origin) / pixels));
        };
        const auto visible_end = [](float clip_max, float pattern_origin, float pixels) {
            if (clip_max <= pattern_origin) return std::size_t{0};
            return static_cast<std::size_t>(
                std::ceil((clip_max - pattern_origin) / pixels));
        };

        const std::size_t start_x = std::min(
            pattern.width(),
            visible_start(window_min.x, pattern_min.x, cell_pixels));
        const std::size_t start_y = std::min(
            pattern.height(),
            visible_start(window_min.y, pattern_min.y, cell_pixels));
        const std::size_t end_x = std::min(
            pattern.width(),
            visible_end(window_max.x, pattern_min.x, cell_pixels));
        const std::size_t end_y = std::min(
            pattern.height(),
            visible_end(window_max.y, pattern_min.y, cell_pixels));

        for (std::size_t y = start_y; y < end_y; ++y) {
            for (std::size_t x = start_x; x < end_x; ++x) {
                if (!pattern.is_alive(x, y)) continue;

                const ImVec2 cell_min {
                    pattern_min.x + static_cast<float>(x) * cell_pixels,
                    pattern_min.y + static_cast<float>(y) * cell_pixels
                };
                const ImVec2 cell_max {
                    cell_min.x + cell_pixels,
                    cell_min.y + cell_pixels
                };

                draw_list->AddRectFilled(cell_min, cell_max, live_color);
            }
        }

        draw_list->AddRect(
            pattern_min,
            pattern_max,
            border_color,
            0.0F,
            0,
            2.0F);
        draw_list->PopClipRect();
    }

    void main_window::draw_status()
    {
        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{8.0F, 4.0F});
        const bool visible = ImGui::BeginChild(
            "##StatusBar",
            ImVec2{0.0F, 0.0F},
            ImGuiChildFlags_Borders,
            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse);
        ImGui::PopStyleVar();

        if (visible) {
            switch (board_tool_) {
            case board_tool::edit_cells:
                ImGui::TextUnformatted("Edit: click a cell to toggle it.");
                break;

            case board_tool::select_template: {
                const std::size_t width =
                    std::max(selection_anchor_.x, selection_cursor_.x) -
                    std::min(selection_anchor_.x, selection_cursor_.x) + 1;
                const std::size_t height =
                    std::max(selection_anchor_.y, selection_cursor_.y) -
                    std::min(selection_anchor_.y, selection_cursor_.y) + 1;

                if (selection_dragging_ || pending_template_.has_value()) {
                    ImGui::Text(
                        "Template selection: %zux%zu. Drag to select; Esc/right click cancels.",
                        width,
                        height);
                }
                else {
                    ImGui::TextUnformatted("Template selection: drag over the board; Esc/right click cancels.");
                }
                break;
            }

            case board_tool::place_pattern:
                if (loaded_pattern_.has_value()) {
                    ImGui::Text(
                        "Pattern placement: %zux%zu. Left click places; Esc/right click ends.",
                        loaded_pattern_->width(),
                        loaded_pattern_->height());
                }
                break;
            }

            if (!status_message_.empty()) {
                ImGui::SameLine();
                ImGui::TextUnformatted("|");
                ImGui::SameLine();

                if (status_is_error_) {
                    ImGui::TextColored(
                        ImVec4{1.0F, 0.35F, 0.35F, 1.0F},
                        "%s",
                        status_message_.c_str());
                }
                else {
                    ImGui::TextUnformatted(status_message_.c_str());
                }
            }
        }

        ImGui::EndChild();
    }

    void main_window::draw_file_dialog()
    {
        if (file_dialog_action_ == file_dialog_action::none) return;

        if (file_dialog_open_requested_) {
            ImGui::OpenPopup(file_dialog_popup_id_);
            file_dialog_open_requested_ = false;
        }

        const char* operation_label = "RLE file";
        switch (file_dialog_action_) {
        case file_dialog_action::save_map:
            operation_label = "Save map";
            break;
        case file_dialog_action::load_map:
            operation_label = "Load map";
            break;
        case file_dialog_action::save_template:
            operation_label = "Save template";
            break;
        case file_dialog_action::load_pattern:
            operation_label = "Load pattern";
            break;
        case file_dialog_action::none:
            break;
        }

        ImGui::SetNextWindowSize(ImVec2{560.0F, 0.0F}, ImGuiCond_Appearing);
        if (!ImGui::BeginPopupModal(
                file_dialog_popup_id_,
                nullptr,
                ImGuiWindowFlags_AlwaysAutoResize)) {
            return;
        }

        ImGui::TextUnformatted(operation_label);
        ImGui::SetNextItemWidth(520.0F);
        const bool enter_pressed = ImGui::InputText(
            "##RlePath",
            file_path_.data(),
            file_path_.size(),
            ImGuiInputTextFlags_EnterReturnsTrue);

        if (!file_dialog_error_.empty()) {
            ImGui::TextColored(
                ImVec4{1.0F, 0.35F, 0.35F, 1.0F},
                "%s",
                file_dialog_error_.c_str());
        }

        const bool save_action =
            file_dialog_action_ == file_dialog_action::save_map ||
            file_dialog_action_ == file_dialog_action::save_template;
        const char* confirm_label = save_action ? "Save" : "Load";

        if (ImGui::Button(confirm_label) || enter_pressed) {
            try {
                execute_file_dialog_action();
                file_dialog_error_.clear();
                file_dialog_action_ = file_dialog_action::none;
                ImGui::CloseCurrentPopup();
            }
            catch (const std::exception& exception) {
                file_dialog_error_ = exception.what();
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel")) {
            const bool was_template_save =
                file_dialog_action_ == file_dialog_action::save_template;

            file_dialog_action_ = file_dialog_action::none;
            file_dialog_error_.clear();
            if (was_template_save) cancel_board_tool();
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }

    std::optional<main_window::board_cell> main_window::mouse_cell(
        const ImVec2& image_min,
        const ImVec2& image_max,
        float cell_pixels,
        bool clamp_to_board) const
    {
        const ImVec2 mouse = ImGui::GetMousePos();

        if (!clamp_to_board &&
            (mouse.x < image_min.x || mouse.x >= image_max.x ||
             mouse.y < image_min.y || mouse.y >= image_max.y)) {
            return std::nullopt;
        }

        const float maximum_local_x = std::max(0.0F, image_max.x - image_min.x - 0.001F);
        const float maximum_local_y = std::max(0.0F, image_max.y - image_min.y - 0.001F);
        const float local_x = std::clamp(mouse.x - image_min.x, 0.0F, maximum_local_x);
        const float local_y = std::clamp(mouse.y - image_min.y, 0.0F, maximum_local_y);

        return board_cell {
            std::min(static_cast<std::size_t>(local_x / cell_pixels),
                     simulation_.width() - 1),
            std::min(static_cast<std::size_t>(local_y / cell_pixels),
                     simulation_.height() - 1)
        };
    }

    void main_window::begin_template_selection()
    {
        cancel_board_tool();
        state_.simulation_running = false;
        state_.simulation_controls_locked = true;
        board_tool_ = board_tool::select_template;
        status_message_.clear();
    }

    void main_window::cancel_board_tool()
    {
        board_tool_ = board_tool::edit_cells;
        state_.simulation_controls_locked = false;
        selection_dragging_ = false;
        pending_template_.reset();
        loaded_pattern_.reset();
        set_status("Pattern tool cancelled.");
    }

    void main_window::open_file_dialog(
        file_dialog_action action,
        const char* default_path)
    {
        file_dialog_action_ = action;
        file_dialog_error_.clear();
        file_path_.fill('\0');

        const std::string path = default_path != nullptr ? default_path : "";
        const std::size_t copy_length = std::min(path.size(), file_path_.size() - 1);
        std::copy_n(path.data(), copy_length, file_path_.data());

        file_dialog_open_requested_ = true;
    }

    void main_window::execute_file_dialog_action()
    {
        if (file_path_[0] == '\0') {
            throw std::invalid_argument("File path is empty.");
        }

        std::filesystem::path path {file_path_.data()};
        const bool save_action =
            file_dialog_action_ == file_dialog_action::save_map ||
            file_dialog_action_ == file_dialog_action::save_template;

        if (save_action && !path.has_extension()) {
            path += ".rle";
        }

        switch (file_dialog_action_) {
        case file_dialog_action::save_map:
            rle::save_file(path, simulation_.snapshot());
            set_status("Map saved: " + path.string());
            break;

        case file_dialog_action::load_map: {
            life_pattern pattern = rle::load_file(path);
            simulation_.replace_map(pattern);
            cancel_board_tool();
            set_status("Map loaded: " + path.string());
            break;
        }

        case file_dialog_action::save_template:
            if (!pending_template_.has_value()) {
                throw std::logic_error("No template selection is available.");
            }
            rle::save_file(path, *pending_template_);
            cancel_board_tool();
            set_status("Template saved: " + path.string());
            break;

        case file_dialog_action::load_pattern: {
            life_pattern pattern = rle::load_file(path);
            if (pattern.width() > simulation_.width() ||
                pattern.height() > simulation_.height()) {
                throw std::invalid_argument("Loaded pattern is larger than the simulation board.");
            }

            cancel_board_tool();
            state_.simulation_running = false;
            loaded_pattern_ = std::move(pattern);
            board_tool_ = board_tool::place_pattern;
            state_.simulation_controls_locked = true;
            set_status("Pattern loaded: " + path.string());
            break;
        }

        case file_dialog_action::none:
            throw std::logic_error("No file operation is active.");
        }
    }

    void main_window::set_status(std::string message, bool error)
    {
        status_message_ = std::move(message);
        status_is_error_ = error;
    }
}
