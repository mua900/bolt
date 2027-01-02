#include "application.hpp"

namespace bolt
{
    void set_command_line(Application *app, int argc, const char **argv)
    {
        (void) app;
        (void) argc;
        (void) argv;
        // @todo
        // options for:
        // - gpu device selection
        // - forcing a particular backend for gpu, audio etc.
        // - overriding the behavior for asset loading
        // etc.
    }
} // namespace
