#include <app/draw.hpp>

namespace bolt
{
    void TextureAtlas::set_texture(RenderContext* render, Texture tex, int col, int row)
    {
        if (tex.is_valid())
        {
            GPUTexture& gpu_texture = render->get_texture(tex);
            texture = tex;
            sprite_width = gpu_texture.width / float(col);
            sprite_height = gpu_texture.height / float(row);
            rows = row;
            columns = col;
        }
    }
} // namespace