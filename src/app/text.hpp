#ifndef TEXT_HPP
#define TEXT_HPP

#include "util/math_util.hpp"
#include "util/string_util.hpp"
#include <SDL3_ttf/SDL_ttf.h>

#include "draw_types.hpp"

namespace bolt
{

    struct Font {
        TTF_Font* font = nullptr;
        float size = 0;
    };

    bool load_font(Font* font, String_Builder& path, String font_folder, String font_file, float size);
    bool load_font_file(Font* font, const char* path, float size);

    union UiUserData {
        s64 number;
        void* ptr;
    };

    struct RenderContext;

    struct Text {
        Texture texture = {};
        String string = {};
        DrawId draw_id = {};
        bolt::Color color = {};

        Text() {}
        Text(Texture p_texture, String p_string, bolt::Color col)
            : texture(p_texture), string(p_string), color(col)
        {}

        void clear()
        {
            texture = {};

            string.data = NULL;
            string.size = 0;

            color = {};
        }

        bool make_draw_group(RenderContext *render);
    };

    struct Icon {
        Texture texture = {};
        bolt::Color background = {};
        DrawId draw_id = {};

        Icon () {}
        Icon (Texture tex, bolt::Color bground) : texture(tex), background(bground) {}

        bool make_draw_group(RenderContext *render);
    };

    struct IconButton {
        Icon icon = {};
        UiUserData data = {};

        IconButton() {}
        IconButton(Texture tex, bolt::Color background) : icon(tex, background) {}
        IconButton(Texture tex, bolt::Color background, s64 n) : icon(tex, background) {
            data.number = n;
        }
        IconButton(Texture tex, bolt::Color background, void* ptr) : icon(tex, background) {
            data.ptr = ptr;
        }
    };

    bool update_text(RenderContext* render, bolt::Text& text, bolt::String new_string, bolt::Font font);

    struct TextureDraw
    {
        Texture texture = {};
        DrawId draw_id = {};

        bool make_draw_id(RenderContext *render);
    };

} // namespace

#endif // TEXT_HPP
