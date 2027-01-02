#include <app/application.hpp>

#include <SDL3/SDL_main.h>

struct State
{
    bolt::DrawId draw_id = {};
};

bool init_callback(void *userdata, bolt::Application *app)
{
    State *state = (State*) userdata;

    bolt::MeshInstanceData data = {};

    {
        data.vertices.add(bolt::VertexInstance(0, 0.5, 0.5, 0));
        data.vertices.add(bolt::VertexInstance(0, -0.5, 0.5, 1));
        data.vertices.add(bolt::VertexInstance(-4, 0, 0, 0.5));
        data.vertices.add(bolt::VertexInstance(1, 0, 0.5, 0.5));

        data.indices.add(0);
        data.indices.add(2);
        data.indices.add(3);
        data.indices.add(1);
        data.indices.add(3);
        data.indices.add(2);
    }

    bolt::MeshId mesh_id = app->render.make_mesh(data);
    data.reset();
    bolt::log_info("%d", mesh_id.index);
    if (!mesh_id.is_valid())
    {
        bolt::log_error("Couldn't make a mesh");
        return false;
    }

    bolt::DrawId draw_id = app->render.make_draw_group_mesh(mesh_id, app->render.graphics_instance, bolt::TEXTURE_INVALID, 8);
    if (!draw_id.is_valid())
    {
        bolt::log_error("Couldn't make draw group");
        return false;
    }

    state->draw_id = draw_id;

    return true;
}

bool event_callback(SDL_Event event, void *userdata, bolt::Application *app)
{
    switch (event.type)
    {
        case SDL_EVENT_KEY_DOWN:
        {
            switch (event.key.scancode)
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

void draw_callback(void *userdata, bolt::Application *app)
{
    State *state = (State*) userdata;

    static int frame = 0;
    frame ++;
    {
        bolt::Draw info = bolt::make_draw_info(bolt::vec2(10, 0), bolt::vec2(1, 1), bolt::Colorf(0.5, 0.3, 0.3));
        bolt::draw(app->render, info, state->draw_id);
    }
    // if (frame < 120) return;

    {
        bolt::MeshInstanceData data = {};

        {
            data.vertices.add(bolt::VertexInstance(0, 1, 0.5, 0));
            data.vertices.add(bolt::VertexInstance(0, -0.5, 0.5, 1));
            data.vertices.add(bolt::VertexInstance(-1, 0, 0, 0.5));
            data.vertices.add(bolt::VertexInstance(1, 0, 0.5, 0.5));

            data.indices.add(0);
            data.indices.add(2);
            data.indices.add(3);
            data.indices.add(1);
            data.indices.add(3);
            data.indices.add(2);
        }

        bolt::MeshId mesh_id = app->render.make_mesh_frame(data);
        data.reset();
        if (!mesh_id.is_valid())
        {
            bolt::log_error("Couldn't make a mesh");
            return;
        }

        bolt::DrawId draw_id = app->render.make_draw_group_mesh(mesh_id, app->render.graphics_instance, bolt::TEXTURE_INVALID, 8);
        if (!draw_id.is_valid())
        {
            bolt::log_error("Couldn't make draw group");
            return;
        }
        bolt::Draw info = bolt::make_draw_info(bolt::vec2(-10, 0), bolt::vec2(1, 1), bolt::Colorf(0.5, 0.3, 0.3));
        bolt::draw(app->render, info, draw_id);
    }
}

int main(int argc, char **argv)
{
    State state = {};
    bolt::Application app;

    app.user.userdata = &state;
    app.user.init = init_callback;
    app.user.event = event_callback;
    app.user.draw = draw_callback;

    bolt::InitConfiguration config = bolt::get_default_init_configuration();
    config.name = "Example Mesh";
    config.render.gpuDebug = true;
    config.render.pixels_per_unit = 32;

    if (!app.initialize(config)) return 1;

    while (!app.quit)
    {
        app.loop_step();
    }

    app.cleanup();

    return 0;
}
