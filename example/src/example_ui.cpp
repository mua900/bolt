#include <app/application.hpp>
#include <SDL3/SDL_main.h>

enum UiElement
{
    HelloButton
};

struct Context
{
    int hello = 0;
};

bool init(void *user, bolt::Application *app)
{
    app->active_ui_state = app->uiStates.add(bolt::UiState());
    bolt::UiState *ui = app->get_active_ui();

    app->font = get_asset(bolt::String("TestFont"), app->catalog);
    if (!app->font.is_valid())
    {
        return false;
    }

    bolt::Font font = app->catalog.get_font(app->font);
    auto text_color = bolt::Color(0x55, 0x44, 0x55);
    bolt::Text hello = bolt::create_text(app->render, bolt::String("Hello"), font, text_color);
    if (!hello.texture.is_valid())
    {
        return false;
    }
    if (!hello.make_draw_group(&app->render))
    {
        return false;
    }
    ui->button.add(bolt::TextButton(HelloButton, hello, bolt::vec2(100, 100), bolt::vec2(128, 128), bolt::Color(0x11, 0x11, 0x22)));

    return true;
}

void input(void *user, bolt::Application *app)
{
    Context *c = (Context*) user;
    bolt::UiState *ui = app->get_active_ui();
    if (ui)
    {
        if (app->input.mouse.buttonFlags & MOUSE_LEFT_MASK)
        {
            auto p = bolt::get_screen_to_world(app->input.mouse.pos, app->active_camera, app->render.pixels_per_unit, app->render.render_size);
            bolt::TextButton *button = ui->get_button_on_position(p);
            if (button) c->hello += 1;
        }
    }
}

void update(void *user, bolt::Application *app)
{
    Context *c = (Context*) user;

    bolt::log_info("%d", c->hello);
}

void draw(void *user, bolt::Application *app)
{
}

bool event(SDL_Event e, void *user, bolt::Application *app)
{
    Context *context = (Context*) user;
    switch (e.type)
    {
        case SDL_EVENT_KEY_DOWN:
        {
            switch (e.key.scancode)
            {
                case SDL_SCANCODE_ESCAPE:
                {
                    app->quit = true;
                    return true;
                }
            }
        }
    }

    return false;
}

int main(int argc, char **argv)
{
    bolt::Application app = {};
    bolt::UpdateState updateState = {};
    updateState.update = update;

    Context context = {};
    app.user.userdata = &context;
    app.user.init = init;
    app.user.draw = draw;
    app.user.input = input;
    app.user.event = event;
    app.user.update_state = &updateState;

    bolt::InitConfiguration config = bolt::get_default_init_configuration();
    // config.asset.source_type = bolt::CatalogUser;
    config.name = "Example UI";

    if (!app.initialize(config))
    {
        return 1;
    }

    while (!app.quit)
    {
        app.loop_step();
    }

    app.cleanup();

    return 0;
}
