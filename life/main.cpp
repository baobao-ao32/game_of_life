#include <cstdlib>
#include <iostream>

#include "life_app.hpp"

int main(int argc, char* argv[])
{
    static_cast<void>(argc);
    static_cast<void>(argv);

    life::lifeapp app;
    if(!app.initialize()) {
        std::cerr << "lifeapp could not be initialized" << std::endl;
        return EXIT_FAILURE;
    }

    const int result = app.run();

    app.finalize();

    return result;
}