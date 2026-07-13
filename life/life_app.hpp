#ifndef LIFE_APP_HPP
#define LIFE_APP_HPP

#pragma once

#include <chrono>

#include "ui/native_window.hpp"
#include "ui/main_window.hpp"
#include "simulation/life_simulation.hpp"

namespace life
{
    class lifeapp final
    {
    public:
        lifeapp();
        lifeapp(const lifeapp&) = delete;
        lifeapp(lifeapp&&) = delete;

        ~lifeapp();

        lifeapp& operator=(const lifeapp&) = delete;
        lifeapp& operator=(lifeapp&&) = delete;

    public:
        bool initialize();
        void finalize() noexcept;

        int run();

    private:
        void process_events();
        void update(std::chrono::duration<double> elapsed);
        void render();

    private:
        bool initialized_;
        bool running_;

        native_window native_window_;

        life_simulation simulation_;
        main_window_state main_window_state_;
        main_window main_window_;

        double accumulated_time_ = 0.0;
    };
}

#endif  /* LIFE_APP_HPP */
