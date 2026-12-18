#include "application.hpp"
#include "draw_util.hpp"

namespace bolt
{
    ApplicationConsole appConsole = {};

    const float ConsoleOpenScreenArea = 0.7f;
    const float ConsoleTextArea = 0.1f; // @todo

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

    void console_update_t(float dt)
    {
        appConsole.t = move_towards(appConsole.t, appConsole.is_open ? 1.0f : 0.0f, clamp(0.0f, 0.1f, dt * 2));
    }

    void draw_console(RenderContext* render)
    {
        if (appConsole.t != 0.0f)
        {
            float height = (float)render->render_size.y * ConsoleOpenScreenArea;
            draw_quad_sw(
                render,
                vec2(0, (render->render_size.y - height * appConsole.t) / 2),
                vec2(render->render_size.x, height),
                0,
                Colorf(0.6f, 0.3f, 0.3f, 1.0f)
            );

        }
    }

    void process_command(Application *app, ApplicationConsole *console, String command)
    {
        // @todo
    }
} // namespace
