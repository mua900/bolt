#ifndef TEXT_DRAW_HPP
#define TEXT_DRAW_HPP

#include "app/text.hpp"
#include "util/string_util.hpp"

namespace bolt
{
    struct RenderContext;

    // render text to a texture and return it
    Texture render_text(RenderContext* render, String text, Font font, Color color);
    // update the text string
    bool update_text_texture(RenderContext* render, Texture& texture, String text, Font font, Color color);
    // create a text object containing the texture string
    Text create_text(RenderContext* render, String text, Font font, Color color);

} // namespace

#endif // TEXT_DRAW_HPP
