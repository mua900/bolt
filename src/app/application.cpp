#include "application.hpp"
#include "draw_util.hpp"
#include "util/log.hpp"

#include <iostream>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <SDL3_mixer/SDL_mixer.h>
#include <SDL3_net/SDL_net.h>

namespace bolt
{

    const int DefaultWindowWidth = 1440;
    const int DefaultWindowHeight = 810;

    InitConfiguration get_default_init_configuration()
    {
    	InitConfiguration conf;

    	conf.flags = SDL_INIT_VIDEO | SDL_INIT_AUDIO;

    	conf.window_width = DefaultWindowWidth;
    	conf.window_height = DefaultWindowHeight;

        conf.fullscreen = false;
        conf.log_init_info = false;

        conf.target_fps = 60;

    	conf.name = "Default Name";

        conf.fixed_size_window = false;

        conf.render.render_width = DefaultWindowWidth;
        conf.render.render_height = DefaultWindowHeight;
        conf.render.pixels_per_unit = 1;
        conf.render.sample_count = SampleCount1;
        conf.render.num_draw_layers = 2;
    	conf.render.gpuDebug = false;
    	conf.render.doLights = false;
    	conf.render.doShadows = false;
    	conf.render.low_power = true;

        conf.asset.source_type = CatalogFile;
        conf.asset.source.filename = "run_tree.txt";

    	return conf;
    }

    bool Application::initialize(InitConfiguration conf)
    {
        if (!SDL_Init(conf.flags)) {
            SDL_Log("Failed to init SDL: %s\n", SDL_GetError());
            return false;
        }

        String_Builder path(256);

        get_base_path(path);
        if (!read_asset_catalog(path, conf.asset)) {
            log_error("Could not read asset catalog");
            return false;
        }

        {
            if (conf.init_ttf)
            {
                if (!TTF_Init())
                {
                    log_error("Could not initialize TTF: %s", SDL_GetError());
                    return false;
                }
            }

            if (conf.init_mixer)
            {
                if (!MIX_Init())
                {
                    log_error("Could not initialize MIX: %s", SDL_GetError());
                    return false;
                }
            }

            if (conf.init_net)
            {
                if (!NET_Init())
                {
                    log_error("Could not initialize NET: %s", SDL_GetError());
                    return false;
                }
            }
        }

        target_fps = conf.target_fps;

        if (conf.render.low_power)
        {
            SDL_SetHint(SDL_HINT_RENDER_GPU_LOW_POWER, "1");
        }

        // window
        {
            // show the window after the initialization is complete,
            // after we load assets which is instantaneous for the example but won't be for a real project that might load a dozen assets on startup
            SDL_WindowFlags flags = SDL_WINDOW_HIDDEN;
            if (!conf.fixed_size_window) flags |= SDL_WINDOW_RESIZABLE;
            if (conf.fullscreen)         flags |= SDL_WINDOW_FULLSCREEN;
            SDL_Window* w = SDL_CreateWindow(conf.name, conf.window_width, conf.window_height, flags);
            if (!w)
            {
                SDL_Log("Failed to create window with SDL: %s\n", SDL_GetError());
                return false;
            }

            // minimum aspect ratio of 1 and maximum aspect ratio of 2 default 1.6
            // maybe put it in config but it isn't that urgent
            SDL_SetWindowAspectRatio(w, 1.0, 2.0);

            window = { w };

            if (!init_render(conf.render.gpuDebug))
            {
                return false;
            }

            render.window_size = { conf.window_width, conf.window_height };
        }

        // @todo log for audio, assets etc.
        if (conf.log_init_info)
        {
            const SDL_DisplayMode *display = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay());
            if (display)
            {
                log_info("width: %d height: %d, pixel_density: %.2f, refresh_rate: %.2f refresh_rate_numerator: %.2f refresh_rate_denominator: %.2f",
                	display->w, display->h, display->pixel_density, display->refresh_rate, display->refresh_rate_numerator, display->refresh_rate_denominator
                );
            }
            else
            {
                log_error("Couldn't get current display mode: %s", SDL_GetError());
            }
        }

        if (conf.init_mixer)
        {
            if (!audio_player.initialize())
            {
                return false;
            }
        }

        {
            SDL_Cursor* normal = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_DEFAULT);
            SDL_Cursor* text = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_TEXT);
            SDL_Cursor* resize_ew = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_EW_RESIZE);
            SDL_Cursor* resize_ns = SDL_CreateSystemCursor(SDL_SYSTEM_CURSOR_NS_RESIZE);
            if (!(normal && text && resize_ew && resize_ns))
            {
                return false;
            }

            input.mouse.cursor.normal = normal;
            input.mouse.cursor.text = text;
            input.mouse.cursor.resize_ew = resize_ew;
            input.mouse.cursor.resize_ns = resize_ns;
        }

        if (!init_gpu_renderer(&render, &conf.render, window.window))
        {
            return false;
        }

        render.pixels_per_unit = conf.render.pixels_per_unit;

        if (!init_draw_util(&render))
        {
            log_error("Couldn't init draw utils");
            return false;
        }

        if (!init_console(&render)) return false;

        if (!load_assets())
        {
            return false;
        }

        input.gamepad_stick_epsilon = 1e-4;

        {
            int num_keys = 0;
            input.keyboard.keys = SDL_GetKeyboardState(&num_keys); // it is enough that we call this only once
            input.keyboard.num_keys = num_keys;
            input.keyboard.do_input = true;
        }

        // don't start with no camera
        active_camera = bolt::init_camera();
        render.camera = &active_camera;

    	if (user.init)
    	{
    		if (!user.init(user.userdata, this))
    		{
    			return false;
    		}
    	}

    	quit = false;

        SDL_ShowWindow(window.window);

        timeInfo.time = SDL_GetTicksNS();
        timeInfo.timeSeconds = (double)timeInfo.time / NANOSECONDS_PER_SECOND;

        if (user.update_state)
        {
            user.update_state->elapsed = timeInfo.timeSeconds;
        }

        return true;
    }

    void Application::handle_events()
    {
        SDL_Event e = {};
        while (SDL_PollEvent(&e))
        {
    		if (user.event)
    		{
    			if (user.event(e, user.userdata, this))
    			{
    				continue;
    			}
    		}

            switch (e.type)
            {
                case SDL_EVENT_QUIT:
                {
                    quit = true;
                    break;
                }
                case SDL_EVENT_KEY_DOWN:
                {
                    SDL_KeyboardEvent keyboard = e.key;
                    keyboard_input_down(keyboard);
                    break;
                }
                case SDL_EVENT_MOUSE_BUTTON_DOWN:
                {
                    SDL_MouseButtonEvent mouse = e.button;
                    input.mouse.down = true;
                    input.mouse.buttonFlags = SDL_GetMouseState(&input.mouse.pos.x, &input.mouse.pos.y);

                    on_mouse_down();

                    break;
                }
                case SDL_EVENT_MOUSE_BUTTON_UP:
                {
                    SDL_MouseButtonEvent mouse = e.button;

                    input.mouse.down = false;
                    input.mouse.buttonFlags = SDL_GetMouseState(&input.mouse.pos.x, &input.mouse.pos.y);

                    on_mouse_up(mouse.button);

                    break;
                }
                case SDL_EVENT_MOUSE_WHEEL:
                {
                    float coef = e.wheel.direction == SDL_MOUSEWHEEL_NORMAL ? 1 : -1;
                    input.mouse.wheel = coef * vec2(e.wheel.x, e.wheel.y);
                    break;
                }
                case SDL_EVENT_MOUSE_MOTION:
                {
                    input.mouse.buttonFlags = SDL_GetMouseState(&input.mouse.pos.x, &input.mouse.pos.y);
                    SDL_GetRelativeMouseState(&input.mouse.motion.x, &input.mouse.motion.y);
                    on_mouse_move();
                    break;
                }
                case SDL_EVENT_WINDOW_RESIZED:
                {
    				int window_size_x, window_size_y;
    				SDL_GetWindowSize(window.window, &window_size_x, &window_size_y);
                    render.window_size = { window_size_x, window_size_y };

                    update_ui_state(bolt::vec2(window_size_x, window_size_y));

                    break;
                }
                case SDL_EVENT_TEXT_INPUT:
                {
                    SDL_TextInputEvent text = e.text;
                    String input_text = make_string(text.text);

                    UiState* ui = get_active_ui();
                    if (ui)
                    {
                        Text_Field* text_field = ui->get_selected_text_field();
                        if (text_field)
                        {
                            Font editorFont = catalog.get_font(editor_font);

                            text_field->append_string(input_text);
                            text_field->update_text(render, editorFont, true);
                        }
                    }
                    break;
                }
                case SDL_EVENT_GAMEPAD_ADDED:
                {
                    if (input.gamepad_count < INPUT_MAX_GAMEPADS)
                    {
                        SDL_Gamepad* gamepad = SDL_OpenGamepad(e.gdevice.which);
                        if (!gamepad)
                        {
                            log_error("Couldn't open gamepad: %s", SDL_GetError());
                            break;
                        }
                        input.gamepads[input.gamepad_count].init(gamepad, input.gamepad_stick_epsilon);
                        input.gamepad_count += 1;
                    }
                    break;
                }
                case SDL_EVENT_GAMEPAD_REMOVED:
                {
                    for (int i = 0; i < input.gamepad_count; i++)
                    {
                        if (SDL_GetGamepadID(input.gamepads[i].gamepad) == e.gdevice.which)
                        {
                            SDL_CloseGamepad(input.gamepads[i].gamepad);
                            input.gamepads[i] = input.gamepads[input.gamepad_count - 1];
                            input.gamepad_count -= 1;
                            break;
                        }
                    }
                    break;
                }
                default:
                {
                    break;
                }
            }
        }

        input.keyboard.mod_state = SDL_GetModState();

    	if (user.input)
    	{
    		user.input(user.userdata, this);
    	}
    }

    void Application::update()
    {
        // update time
        SDL_Time time = SDL_GetTicksNS();
        double time_sec = (double)time / NANOSECONDS_PER_SECOND;
        timeInfo.deltaTime = time - timeInfo.time;
        timeInfo.deltaTimeSeconds = time_sec - timeInfo.timeSeconds;
        timeInfo.time = time;
        timeInfo.timeSeconds = time_sec;

        update_ui_pos();
        timeout();

        console_update_t(timeInfo.deltaTimeSeconds);

    	user_update();
    }

    void Application::wait_frame_time(s64 frame_time)
    {
        s64 target = get_target_frame_time_ns();
        s64 delta = target - frame_time;
        if (delta > 0)
        {
            SDL_DelayNS(delta);
        }
    }

    void Application::loop_step() {
        s64 frame_start = SDL_GetTicksNS();

        handle_events();
        update();
        draw();

        s64 frame_end = SDL_GetTicksNS();
        this->frame_time = frame_end - frame_start;

        wait_frame_time(this->frame_time);
    }

    void Application::cleanup()
    {
    	if (user.before_cleanup)
    	{
    		user.before_cleanup(user.userdata, this);
    	}

        MIX_Quit();
        TTF_Quit();
        NET_Quit();
        SDL_Quit();

    	if (user.after_cleanup)
    	{
    		user.after_cleanup(user.userdata, this);
    	}
    }

    void Application::set_camera(CameraId cam)
    {
        active_camera = cameras.get_ref(cam);
    }

    bool Application::read_asset_catalog(String_Builder& path, AssetInitConfig asset_config)
    {
        if (asset_config.source_type == CatalogFile)
        {
            const char* desc_name = asset_config.source.filename;
            path.append(make_string(desc_name));
            bool parse_description = parse_assets(path.c_string(), catalog);

            catalog.load_context.render = &render;
            catalog.load_context.audio = &audio_player;

            return parse_description;
        }
        else if (asset_config.source_type == CatalogMemory)
        {
            const char* description = asset_config.source.catalog;
            bool parse_description = parse_asset_description(description, catalog, false);

            catalog.load_context.render = &render;
            catalog.load_context.audio = &audio_player;

            return parse_description;
        }
        else if (asset_config.source_type == CatalogUser)
        {
            // the user wants to fill it
            return true;
        }
        else panic("Invalid asset catalog source type");
    }

    bool Application::reload_assets()
    {
        for (int i = 0; i < catalog.catalogEntryCount; i++)
        {
            if (!catalog.reload_asset_at_index(i))
            {
                return false;
            }
        }

        return true;
    }

    bool Application::load_assets()
    {
        if (!render.get_command_buffer())
        {
            return false;
        }

        if (!render.start_copy_pass())
        {
            return false;
        }

        // the size can actually change when we are trying to load assets since folder references
        // will expand and include an arbitrary amount of files
        // so save the amount we need to iterate
        int count = catalog.assets.count();
        for (int i = 0; i < count; i++)
        {
            if (!(catalog.assets[i].flags & ASSET_IS_LAZY))
            {
                AssetLoadResult result = load_asset_at_index(i, catalog);
                if (result == AssetFail)
                {
                    auto asset_name = catalog.get_asset_name_at_index(i);
                    SCOPE_STRING(asset_name, name);
                    if (!(catalog.assets[i].flags & ASSET_IS_OPTIONAL)) {
                        log_error("Couldn't load asset %s", name);
                        catalog.path.free_buffer();
                        return false;
                    }
                    else {
                        log_warning("Couldn't load asset %s", name);
                    }
                }
            }
        }

        render.end_copy_pass();
        render.submit_command_buffer();

        catalog.path.free_buffer();

        return true;
    }

    UiState* Application::get_active_ui()
    {
        return uiStates.get_ptr_or_null(active_ui_state);
    }

    bool Application::mouse_input_common()
    {
    	bolt::vec2 mouse_pos = input.mouse.pos;
    	UiState* ui = get_active_ui();

        if (ui)
        {
        	for (int it = 0; it < ui->text_field.size(); it++)
        	{
        		auto& field = ui->text_field.get_ref(it);

                if (!field.editable)
                {
                    continue;
                }

                if (!field.info.active)
                {
                    continue;
                }

        		bolt::Rectangle area = field.m_area;
        		if (area.contains_centered(mouse_pos)) {
                    bolt::vec2 relative = mouse_pos - area.get_top_left();
                    if (doing_text_input && (ui->text_input_target.flags & TEXT_INPUT_TARGET_IS_VALID) && ui->text_input_target.index == it)
                    {
                        // if we are already doing text input
                        field.mouse_x = relative.x;
                        field.mouse_y = relative.y;
                    }
                    else
                    {
                        text_input_start();

                        ui->text_input_target.index = it;
                        ui->text_input_target.flags = TEXT_INPUT_TARGET_IS_VALID;
                    }

                    Font f = catalog.get_font(field.fontId);
                    field.m_cursor = field.calculate_cursor_from_mouse(relative, field.get_string(), f, true);
                    field.m_selection_point = field.m_cursor;

        			return true;
        		}
        	}
        }

    	return false;
    }

    void Application::mouse_move_ui(UiState& ui)
    {
        bolt::vec2 mouse_pos = input.mouse.pos;

        for (auto& editor : ui.editor)
        {
            bolt::Rectangle text_area = editor.get_text_area();
            bolt::Rectangle title_area = editor.get_title_area();

            if (editor.resize.resize)
            {
                editor.field.m_area = editor.resize.calculate_new_area(mouse_pos, 50, 2000);
            }
            else
            {
                bolt::Direction dir = text_area.on_edge(mouse_pos, 3);
                set_text_editor_cursor(&input.mouse, text_area, dir);
            }
        }

        for (auto& panel : ui.panel)
        {
            if (panel.resize.resize)
            {
                panel.area = panel.resize.calculate_new_area(mouse_pos, 50, 2000);
            }
            else
            {
                bolt::Direction dir = panel.area.on_edge(mouse_pos, 3);
                if (bolt::direction_is_horizontal(dir))
                {
                    SDL_SetCursor(input.mouse.cursor.resize_ew);
                }
                else if (bolt::direction_is_vertical(dir))
                {
                    SDL_SetCursor(input.mouse.cursor.resize_ns);
                }
                else
                {
                    SDL_SetCursor(input.mouse.cursor.normal);
                }
            }
        }
    }

    bool Application::keyboard_input_down(KeyboardEvent keyboard)
    {
        UiState* ui = get_active_ui();

        switch (keyboard.scancode)
        {
            case SDL_SCANCODE_RETURN:
            {
                if (ui && doing_text_input)
                {
                    auto field = ui->get_selected_text_field();
                    if (field)
                    {
                        field->insert_line();
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_TAB:
            {
                if (ui && doing_text_input)
                {
                    auto field = ui->get_selected_text_field();
                    if (field)
                    {
                        field->insert_tab(4);
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_BACKSPACE:
            {
                if (ui && doing_text_input)
                {
                    auto field = ui->get_selected_text_field();
                    if (field)
                    {
                        if (field->m_cursor == field->m_selection_point)
                        {
                            field->delete_at_cursor();
                        }
                        else
                        {
                            field->delete_text();
                        }

                        field->update_text(render, catalog.get_font(field->fontId), true);
                    }
                }
                return true;
            }
            case SDL_SCANCODE_DELETE:
            {
                if (ui && doing_text_input)
                {
                    auto field = ui->get_selected_text_field();
                    if (field)
                    {
                        if (field->m_cursor == field->m_selection_point)
                        {
                            field->delete_after_cursor();
                        }
                        else
                        {
                            field->delete_text();
                        }
                        field->update_text(render, catalog.get_font(field->fontId), true);
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_HOME:
            {
                if (ui && doing_text_input)
                {
                    auto field = ui->get_selected_text_field();
                    if (field) {
                        field->m_cursor = 0;
                        field->m_selection_point = 0;

                        Font f = catalog.get_font(field->fontId);
                        field->update_text(render, f, true);
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_END:
            {
                if (ui && doing_text_input)
                {
                    auto field = ui->get_selected_text_field();
                    if (field) {
                        field->m_cursor = field->m_buffer.length;
                        field->m_selection_point = field->m_buffer.length;

                        Font f = catalog.get_font(field->fontId);
                        field->update_text(render, f, true);
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_LEFT: {
                if (ui && doing_text_input) {
                    auto field = ui->get_selected_text_field();
                    if (field) {
                        String s = field->get_string();
                        int step = utf8_previous(s, field->m_cursor);

                        int selectionPos = field->m_selection_point;
                        field->m_cursor = MAX(0, field->m_cursor - step);

                        Font f = catalog.get_font(field->fontId);
                        field->update_text(render, f, true);

                        if (input.keyboard.mod_state & KEYMOD_LEFT_SHIFT)
                        {
                            field->m_selection_point = selectionPos;
                        }
                        else
                        {
                            field->m_selection_point = field->m_cursor;
                        }
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_RIGHT: {
                if (ui && doing_text_input) {
                    auto field = ui->get_selected_text_field();
                    if (field) {
                        String s = field->get_string();
                        int step = utf8_next(s, field->m_cursor);

                        int selectionPos = field->m_selection_point;
                        field->m_cursor = MIN(field->m_cursor + step, field->m_buffer.length);

                        Font f = catalog.get_font(field->fontId);
                        field->update_text(render, f, true);

                        if (input.keyboard.mod_state & KEYMOD_LEFT_SHIFT)
                        {
                            field->m_selection_point = selectionPos;
                        }
                        else
                        {
                            field->m_selection_point = field->m_cursor;
                        }
                    }
                    return true;
                }

                break;
            }
            case SDL_SCANCODE_F11:
            {
                SDL_SetWindowFullscreen(window.window, !is_fullscreen());
                return true;
            }
            case SDL_SCANCODE_GRAVE:
            {
                if (is_console_open())
                {
                    close_console();
                }
                else
                {
                    open_console();
                }

                return true;
            }
        }

        return false;
    }

    void Application::on_mouse_move()
    {
        UiState* ui = get_active_ui();
        if (ui)
        {
            mouse_move_ui(*ui);
        }
    }

    bool Application::on_mouse_down()
    {
        UiState* ui = get_active_ui();

        if (!ui)
        {
            return false;
        }

    	if (mouse_input_common())
    	{
    		return true;
    	}

        if ((input.mouse.buttonFlags & MOUSE_LEFT_MASK) && ui && !ui->get_drag_info() && !ui->doing_resize())
        {
            input.mouse.dragPosition = input.mouse.pos;
            input.mouse.drag = true;
            return true;
        }
        else
        {
            return false;
        }
    }

    void Application::on_mouse_up(int button)
    {
        UiState* ui = get_active_ui();
        if (!ui)
        {
            return;
        }

        if (button & MOUSE_LEFT_MASK)
        {
            // @todo maybe button interactions should be on button up

            for (auto& editor : ui->editor) {
                if (editor.drag.drag) {
                    editor.drag.drag = false;
                }

                if (editor.resize.resize) {
                    editor.resize = {};
                }

                editor.clicked_icon = 0;
            }

            for (auto& panel : ui->panel)
            {
                if (panel.drag.drag) {
                    panel.drag.drag = false;
                }

                if (panel.resize.resize) {
                    panel.resize = {};
                }
            }

            input.mouse.drag = false;
        }
    }

    void Application::user_update()
    {
    	if (!user.update_state)
    	{
    		return;
    	}

		if (user.update_state->fixedUpdate)
		{
        	constexpr int maxIterationsPerFrame = 50;
            int iterations = 0;
        	double timeStep = user.update_state->calculateTimeStep();
            double step = timeStep * user.update_state->timeScale;
            while (user.update_state->elapsed < timeInfo.timeSeconds && iterations < maxIterationsPerFrame)
            {
    			user.update_state->fixedUpdate(user.userdata, this);
                user.update_state->elapsed += step;
                user.update_state->ticks += 1;

                iterations += 1;
            }

            user.update_state->elapsed = clampd(timeInfo.timeSeconds - step * 5, timeInfo.timeSeconds, user.update_state->elapsed);
		}

    	if (user.update_state->update)
    	{
    		user.update_state->update(user.userdata, this);
    	}
    }

    void Application::timeout()
    {
        for (int i = 0; i < events.size(); i++)
        {
            if (events[i].active)
            {
                if (events[i].event < timeInfo.time)
                {
                    events[i].active = false;
                }
            }
        }
    }

    void Application::update_ui_state(bolt::vec2 window_size) {
        for (int i = 0; i < uiStates.size(); i++)
        {
            bolt::vec2 assumed = uiStates[i].assumed_window_size;
            float x_factor = window_size.x / assumed.x;
            float y_factor = window_size.y / assumed.y;
            if ((fabsf(x_factor - 1.0f) >= 0.1f) || (fabsf(y_factor - 1.0f) >= 0.1f)) {
                uiStates[i].update_state(window_size, render, catalog);
            }
        }
    }

    void Application::update_ui_pos()
    {
        UiState* ui = get_active_ui();
        if (!ui)
        {
            return;
        }

        bolt::vec2 mouse_pos = input.mouse.pos;

        for (auto& editor : ui->editor)
        {
            if (editor.drag.drag)
            {
                bolt::Rectangle area = editor.get_text_area();
                bolt::vec2 half_scale = bolt::vec2(area.w / 2, area.h / 2);
                bolt::vec2 dst = (mouse_pos - editor.drag.start) + half_scale;
                dst.y += editor.title_height;
                editor.set_position(dst);
            }
        }

        for (auto& panel : ui->panel)
        {
            if (panel.drag.drag)
            {
                bolt::vec2 half_scale = panel.area.get_scale() / 2;
                bolt::vec2 pos = (mouse_pos - panel.drag.start) + half_scale;
                panel.area.x = pos.x;
                panel.area.y = pos.y;
            }
        }
    }

    void Application::set_event_active(int event_index, double timeout_seconds)
    {
        s64 timeout = (s64)(timeout_seconds * NANOSECONDS_PER_SECOND);
        events[event_index].active = true;
        events[event_index].event = timeInfo.time + timeout;
    }

    void Application::set_event_deactive(int event_index)
    {
        events[event_index].active = false;
    }

    bool Application::init_render(bool enableDebug)
    {
        if (!initialize_render_context(&render, window.window, enableDebug))
        {
            return false;
        }

        return true;
    }

    void Application::draw()
    {
        if (SDL_GetWindowFlags(window.window) & SDL_WINDOW_MINIMIZED) {
            // don't draw anything if the window is minimized
            return;
        }

        UiState *ui = get_active_ui();
        if (ui)
        {
            draw_ui_state(&render, &catalog, ui, doing_text_input);
        }

    	if (user.draw)
    	{
    		user.draw(user.userdata, this);
    	}

        // there is no depth buffer attached to swapchain draws so the order matters.
        draw_console(&render);

    	render_present(render, window.window);
    }

    bool Application::is_minimized() const
    {
        SDL_WindowFlags flags = SDL_GetWindowFlags(window.window);
        return flags & SDL_WINDOW_MINIMIZED;
    }

    bool Application::is_maximized() const
    {
        SDL_WindowFlags flags = SDL_GetWindowFlags(window.window);
        return flags & SDL_WINDOW_MAXIMIZED;
    }

    bool Application::is_fullscreen() const
    {
        SDL_WindowFlags flags = SDL_GetWindowFlags(window.window);
        return flags & SDL_WINDOW_FULLSCREEN;
    }

    bolt::vec2 Application::get_window_size() const {
        bolt::ivec2 s;
        SDL_GetWindowSize(window.window, &s.x, &s.y);
        return bolt::vec2(s.x, s.y);
    }

    // @todo port these

    void Application::text_input_stop()
    {
        SDL_StopTextInput(window.window);
        doing_text_input = false;
        input.keyboard.do_input = true;

        for (int i = 0; i < uiStates.size(); i++)
        {
            uiStates[i].text_input_target = {};
        }

        render.clear_color = {};
    }

    void Application::text_input_start()
    {
        SDL_StartTextInput(window.window);
        doing_text_input = true;
        input.keyboard.do_input = false;
    }

    void Application::toggle_text_input()
    {
        if (!doing_text_input)
        {
            text_input_start();
        }
        else
        {
            text_input_stop();
        }
    }

} // namespace
