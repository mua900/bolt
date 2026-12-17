#include "application.hpp"
#include "draw_util.hpp"

namespace bolt
{
    ApplicationConsole appConsole = {};

    const float ConsoleOpenScreenArea = 0.7f;

    bool is_console_open()
    {
        return appConsole.is_open;
    }

    bool open_console()
    {
        if (appConsole.is_open) return false;
        appConsole.is_open = true;
        return true;
    }

    bool close_console()
    {
        if (!appConsole.is_open) return false;
        appConsole.is_open = false;
        return true;
    }

    ApplicationConsole *get_console()
    {
        return &appConsole;
    }

    void console_update_t()
    {
        appConsole.t = move_towards(appConsole.t, appConsole.is_open ? 1.0f : 0.0f, 0.02);
    }

    void draw_console(RenderContext* render)
    {
        if (appConsole.t != 0.0f)
        {
            float height = (float)render->render_size.y * ConsoleOpenScreenArea;
            draw_quad(
                render,
                vec2(render->render_size.x / 2, height * appConsole.t),
                vec2(render->render_size.x, height),
                0,
                Colorf(0.6, 0.3, 0.3, 0.4)
            );
        }
    }

    void process_command(Application *app, ApplicationConsole *console, String command)
    {
        // @todo
    }
} // namespace
