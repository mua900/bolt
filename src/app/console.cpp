#include "application.hpp"
#include "draw_util.hpp"

namespace bolt
{

    void process_command(Application *app, ApplicationConsole *console, String command);

    struct ConsoleHistory
    {
        DArray<StringReference> command_history = {};
    };

    ApplicationConsole appConsole = {};
    DrawId console_draw = {};

    const float ConsoleOpenScreenArea = 0.7f;
    const float ConsoleTextArea = 0.1f; // @todo

    bool init_console(RenderContext *render)
    {
        console_draw = render->make_unlit_draw_group(MeshId(MeshQuad), 32, 1);
        if (!console_draw.is_valid()) return false;
        return true;
    }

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
            Draw info = make_draw_info(
                vec2(0, (render->render_size.y - height * appConsole.t) / 2),
                vec2(render->render_size.x, height),
                Colorf(0.6f, 0.3f, 0.3f, 1.0f)
            );
            draw(*render, info, console_draw);
        }
    }

    void process_command(Application *app, ApplicationConsole *console, String command)
    {
        (void) app;
        (void) console;
        (void) command;
        // @todo
    }
} // namespace
