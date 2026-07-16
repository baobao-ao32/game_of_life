#include "life_app.hpp"

#include <SDL2/SDL_opengl.h>

#include <imgui_impl_opengl3.h>
#include <imgui_impl_sdl2.h>

namespace life
{
    lifeapp::lifeapp() : 
        initialized_(false),
        running_(false),
        native_window_(),
        simulation_(1000, 1000),
        main_window_state_(),
        main_window_(main_window_state_, simulation_)
    {
    }

    lifeapp::~lifeapp()
    {
        finalize();
    }

    bool lifeapp::initialize()
    {
        if (initialized_) return true;

        auto sdlinit_result = SDL_Init(
            SDL_INIT_VIDEO | SDL_INIT_TIMER | SDL_INIT_GAMECONTROLLER
        );
        if (sdlinit_result != 0) return false;

        if (!native_window_.initialize("Life Game", 1280, 720)) {
            SDL_Quit();
            return false;
        }

        IMGUI_CHECKVERSION();
        ImGui::CreateContext();

        ImGuiIO &io = ImGui::GetIO();
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

        ImGui::StyleColorsDark();

        if (!ImGui_ImplSDL2_InitForOpenGL(
                native_window_.handle(),
                native_window_.gl_context())) {
            finalize();
            return false;
        }

        if (!ImGui_ImplOpenGL3_Init("#version 330")) {
            finalize();
            return false;
        }

        if(!main_window_.initialize()) {
            finalize();
            return false;
        }

        initialized_ = true;
        running_ = true;

        return true;
    }

    void lifeapp::finalize() noexcept
    {
        if (!initialized_) return;

        running_ = false;

        main_window_.finalize();

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplSDL2_Shutdown();
        ImGui::DestroyContext();

        native_window_.finalize();

        SDL_Quit();

        initialized_ = false;
    }

    int lifeapp::run()
    {
        if (!initialized_) return 1;

        using Clock = std::chrono::steady_clock;
        auto previous_time = Clock::now();

        while (running_) {
            const auto current_time = Clock::now();

            const std::chrono::duration<double> elapsed = current_time - previous_time;
            previous_time = current_time;

            process_events();
            update(elapsed);
            render();
        }

        return 0;
    }

    void lifeapp::process_events()
    {
        SDL_Event event {};

        while (SDL_PollEvent(&event) != 0) {
            ImGui_ImplSDL2_ProcessEvent(&event);

            if (event.type == SDL_QUIT) {
                running_ = false;
                continue;
            }

            if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
                const ImGuiIO& io = ImGui::GetIO();

                if (io.WantCaptureKeyboard) continue;

                switch (event.key.keysym.sym) {
                case SDLK_SPACE:
                    if (!main_window_state_.simulation_controls_locked) {
                        main_window_state_.simulation_running = !main_window_state_.simulation_running;
                    }
                    break;

                case SDLK_RETURN:
                    if (!main_window_state_.simulation_running &&
                        !main_window_state_.simulation_controls_locked) {
                        main_window_state_.step_requested = true;
                    }
                    break;

                default:
                    break;
                }
            }
        }
    }

    void lifeapp::update(std::chrono::duration<double> elapsed)
    {
        if (main_window_state_.quit_requested) {
            running_ = false;
            return;
        }

        if (main_window_state_.step_requested) {
            simulation_.update();
            main_window_state_.step_requested = false;
        }

        if (!main_window_state_.simulation_running) {
            accumulated_time_ = 0.0;
            return;
        }

        const double steps_per_second =
            std::max(1.0, static_cast<double>(main_window_state_.steps_per_second));
        const double step_interval = 1.0 / steps_per_second;

        accumulated_time_ += elapsed.count();

        while (accumulated_time_ >= step_interval) {
            simulation_.update();
            accumulated_time_ -= step_interval;
        }
    }

    void lifeapp::render()
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplSDL2_NewFrame();
        ImGui::NewFrame();

        main_window_.draw();

        ImGui::Render();

        int width = 0, height = 0;
        native_window_.get_drawable_size(width, height);

        glViewport(0, 0, width, height);

        glClearColor(0.08F, 0.08F, 0.08F, 1.0F);
        glClear(GL_COLOR_BUFFER_BIT);

        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        native_window_.swap_buffers();
    }
}
