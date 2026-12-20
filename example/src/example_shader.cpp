#include <app/application.hpp>
#include <SDL3/SDL_main.h>

struct State
{
    bolt::GraphicsPipelineId id;
};

bool init(State *state, bolt::Application *app)
{
    bolt::AssetId vertexId = bolt::get_asset("Vertex", app->catalog);
    bolt::AssetId fragmentId = bolt::get_asset("Fragment", app->catalog);
    if (!(vertexId.is_valid() && fragmentId.is_valid()))
    {
        return false;
    }

    bolt::Shader vertex = app->catalog.get_shader(vertexId);
    bolt::Shader fragment = app->catalog.get_shader(fragmentId);

    bolt::GraphicsPipelineParameters params = bolt::get_default_graphics_pipeline_parameters();
    bolt::GraphicsPipelineId id = app->render.make_graphics_pipeline(params, vertex.shader, fragment.shader);
    if (id == -1)
    {
        return false;
    }

    return true;
}

void draw(State *state, bolt::Application *app)
{
    // @todo
}

int main(int argc, char **argv)
{
    State state = {};

    bolt::Application app;
    bolt::InitConfiguration config = bolt::get_default_init_configuration();
    config.name = "Example Shader";

    app.user.userdata = &state;
    app.user.init = (bolt::InitCallback)init;
    app.user.draw = (bolt::DrawCallback)draw;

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
