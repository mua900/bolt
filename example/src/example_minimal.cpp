#include <app/application.hpp>
#include <SDL3/SDL_main.h>

int main(int argc, char **argv)
{
    bolt::Application app;
    bolt::InitConfiguration config = bolt::get_default_init_configuration();
    config.name = "Example Minimal";

    if (!app.initialize(config)) return 1;

    while (!app.quit)
    {
        app.loop_step();
    }

    app.cleanup();

    return 0;
}