#ifndef LIFE_UI_GUI_WINDOW_HPP
#define LIFE_UI_GUI_WINDOW_HPP

#pragma once

#include <string>
#include <utility>

#include <imgui.h>

namespace life
{
    class gui_window
    {
    public:
        gui_window() = delete;
        explicit gui_window(std::string title, bool closable = true) : 
            title_(std::move(title)),
            open_(true),
            closable_(closable)
        {
        }

        gui_window(const gui_window&) = delete;
        gui_window(gui_window&&) = default;

        virtual ~gui_window() = default;

        gui_window& operator=(const gui_window&) = delete;
        gui_window& operator=(gui_window&&) = default;

    public:
        [[nodiscard]] bool is_open() const noexcept
        {
            return open_;
        }

        void set_open(bool open) noexcept
        {
            open_ = open;
        }

        virtual void draw() = 0;
    
    protected:
        [[nodiscard]] virtual ImGuiWindowFlags window_flags() const noexcept
        {
            return ImGuiWindowFlags_None;
        }
        
    private:
        std::string title_;
        bool open_;
        bool closable_;
    };
}

#endif  /* LIFE_UI_GUI_WINDOW_HPP */
