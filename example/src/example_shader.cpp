#include <app/application.hpp>
#include <SDL3/SDL_main.h>

struct State
{
    bolt::GraphicsPipelineId id;
    bolt::DrawId draw = {};
};

bool init(State *state, bolt::Application *app)
{
    bolt::AssetId vertexId = bolt::get_asset("Vertex", app->catalog);
    bolt::AssetId fragmentId = bolt::get_asset("Fragment", app->catalog);
    bolt::AssetId test = bolt::get_asset("TestImg", app->catalog);

    if (!(vertexId.is_valid() && fragmentId.is_valid() && test.is_valid()))
    {
        return false;
    }

    bolt::Shader vertex = app->catalog.get_shader(vertexId);
    bolt::Shader fragment = app->catalog.get_shader(fragmentId);
    bolt::Texture testImg = app->catalog.get_image(test);

    bolt::GraphicsPipelineParameters params = bolt::get_default_graphics_pipeline_parameters();
    params.input = bolt::InputInstance;
    bolt::GraphicsPipelineId id = app->render.make_graphics_pipeline(params, vertex.shader, fragment.shader);
    if (id == -1)
    {
        return false;
    }

    bolt::DrawId draw_id = app->render.make_draw_group(id, testImg, 32);
    if (!draw_id.is_valid()) return false;

    state->id = id;
    state->draw = draw_id;

    return true;
}

void draw(State *state, bolt::Application *app)
{
    bolt::Draw info = bolt::make_draw_info(bolt::vec3(0, 0, 0), bolt::vec2(64, 64));
    bolt::draw(app->render, info, state->draw);
}

int main(int argc, char **argv)
{
    State state = {};

    bolt::Application app;
    bolt::InitConfiguration config = bolt::get_default_init_configuration();
    config.name = "Example Shader";
    config.render.gpuDebug = true;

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
