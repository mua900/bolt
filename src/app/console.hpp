#ifndef CONSOLE_HPP
#define CONSOLE_HPP

#include <util/template.hpp>
#include <util/string_util.hpp>

namespace bolt
{
    struct Application;

    struct ConsoleHistory
    {
        DArray<StringReference> command_history = {};
    };

    struct ApplicationConsole
    {
        String_Builder builder = {};
        bool have_focus = false;
    };

    void process_command(Application *app, ApplicationConsole *console, String command);
} // namespace

#endif // CONSOLE_HPP
