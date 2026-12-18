#ifndef CONSOLE_HPP
#define CONSOLE_HPP

#include <util/template.hpp>
#include <util/string_util.hpp>

namespace bolt
{
    struct Application;
    struct RenderContext;

    struct ConsoleHistory
    {
        DArray<StringReference> command_history = {};
    };

    struct ApplicationConsole
    {
        String_Builder builder = {};
        float t = 0;  // 0..1 how open console is sliding from the top
        bool have_focus = false;
        bool is_open = false;
    };

    bool is_console_open();
    bool open_console();
    bool close_console();

    ApplicationConsole *get_console();
    void draw_console(RenderContext* render);

    void console_update_t(float dt);

    // not yet implemented
    void process_command(Application *app, ApplicationConsole *console, String command);
} // namespace

#endif // CONSOLE_HPP
