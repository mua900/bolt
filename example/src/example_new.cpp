#include <app/application.hpp>

// even though application.hpp includes most stuff you would care about it's not a kitchensink
#include <app/draw_util.hpp>

// you don't have to do this but this will handle different ways of declaring the entry point of the program for you
// see SDL's own documentation about this
#include <SDL3/SDL_main.h>

struct State
{
    float number = 0;
    bolt::DrawId draw = {};
};

bool initialize(void *userdata, bolt::Application *app)
{
	State *state = (State*) userdata;

    app->render.clear_color = { 0.2,0.6,0.2 };
    app->render.ambient_light = { 0.7,0.7,0.7,1 };

	bolt::AssetId test_id = get_asset("TestImg", app->catalog);
	if (!test_id.is_valid()) return false;
	bolt::Texture test_image = app->catalog.get_image(test_id);
	state->draw = app->render.make_draw_group(app->render.graphics_instance_texture, test_image, 32);

	bolt::PointLight light = {
		100, 100, 0,
		100, 1,
		bolt::colorToHex(bolt::Colorf(1,0,0,1))
	};
	bolt::PointLight light2 = {
		-100, -100, 0,
		256, 1,
		bolt::colorToHex(bolt::Colorf(1,1,0,1))
	};

	bolt::add_point_light(&app->render, light);
	bolt::add_point_light(&app->render, light2);

    return true;
}

void draw(void *userdata, bolt::Application *app)
{
	State *state = (State*) userdata;

    bolt::draw_quad(&app->render, bolt::vec2(100, 100), bolt::vec2(200, 200), 0, bolt::Colorf(0.6, 0.2, 0.2));
    bolt::draw_circle(&app->render, bolt::vec2(400, 300), 100, bolt::Colorf(0.6, 0.2, 0.2));

	bolt::Draw info = make_draw_info(bolt::vec2(10, 10), bolt::vec2(128, 128));
	bolt::draw(app->render, info, state->draw);
}

bool handleEvent(SDL_Event event, void *userdata, bolt::Application* app)
{
	State* state = (State*)userdata;

	if (event.type == SDL_EVENT_KEY_DOWN)
	{
		switch (event.key.scancode)
		{
			case SDL_SCANCODE_ESCAPE:
			{
				app->quit = true;
				return true;
			}
			case SDL_SCANCODE_E:
			{
				app->active_camera.zoom -= 0.1;
				return true;
			}
			case SDL_SCANCODE_Q:
			{
				app->active_camera.zoom += 0.1;
				return true;
			}
		}
	}
	else if (event.type == SDL_EVENT_MOUSE_WHEEL)
	{
		float zoom = event.wheel.y;
		if (event.wheel.direction == SDL_MOUSEWHEEL_FLIPPED)
		{
			zoom = -zoom;
		}

		app->active_camera.zoom += zoom * 0.1f;

		app->active_camera.zoom = bolt::clamp(0.1, 10, app->active_camera.zoom);
	}

	return false;
}

void handleInput(void* userdata, bolt::Application* app)
{
	bolt::vec2 mouse_pos = app->input.mouse.pos;

	if ((bolt::vec2(100, 100) - mouse_pos).magnitude() < 100)
	{
		app->active_camera.position.x += 0.8 * app->active_camera.zoom;
		app->active_camera.zoom += 0.02;
		if (app->active_camera.zoom > 2)
		{
			app->active_camera.zoom = 1;
		}
	}
}

void updateFunc(void *userdata, bolt::Application *app)
{
	State *state = (State*) userdata;

	float dt = app->timeInfo.deltaTimeSeconds;
	state->number = dt;
}

void fixedUpdate(void *userdata, bolt::Application *app)
{
	State *state = (State*) userdata;

	float dt = app->user.update_state->calculateTimeStep() * app->user.update_state->timeScale;

	state->number = dt;
}

int main(int argc, char **argv)
{
	bolt::Application app;

	State state = {};

	bolt::UpdateState update = {};

	update.fixedUpdate = fixedUpdate;
	update.update = updateFunc;

	app.user.userdata = &state;
	app.user.init = initialize;
	app.user.draw = draw;
	app.user.event = handleEvent;
	app.user.input = handleInput;
	app.user.update_state = &update;

	bolt::InitConfiguration conf = bolt::get_default_init_configuration();
	conf.render.doLights = true;
	conf.render.sample_count = bolt::SampleCount1;
	conf.render.low_power = true;
	conf.fullscreen = false;

	if (!app.initialize(conf))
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
