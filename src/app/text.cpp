#include "draw.hpp"

namespace bolt
{

    bool TextureDraw::make_draw_id(RenderContext *render)
    {
		if (!texture.is_valid()) return false;
		ASSERT(render->num_draw_layers > 0);
		draw_id = render->make_draw_group(render->draw_layers[0].graphics_instance_texture_swapchain, texture, 1);
		if (!draw_id.is_valid()) return false;
		return true;
    }

	bool Text::make_draw_group(RenderContext *render)
	{
		if (!texture.is_valid()) return false;
		ASSERT(render->num_draw_layers > 0);
		draw_id = render->make_draw_group(render->draw_layers[0].graphics_instance_texture_swapchain, texture, 1);
		if (!draw_id.is_valid()) return false;
		return true;
	}

    bool Icon::make_draw_group(RenderContext *render)
    {
    	if (!texture.is_valid()) return false;
    	ASSERT(render->num_draw_layers > 0);
    	draw_id = render->make_draw_group(render->draw_layers[0].graphics_instance_texture_swapchain, texture, 1);
    	if (!draw_id.is_valid()) return false;
    	return true;
    }

	bool update_text(RenderContext* render, Text& text, String new_string, Font font)
	{
		if (string_compare(text.string, new_string))
		{
			return true;
		}

		text.string = new_string;
		return update_text_texture(*render, text.texture, new_string, font, text.color);
	}

} // namespace
