#ifndef BOLT_TEXTURE_HPP
#define BOLT_TEXTURE_HPP

#include "util/math_util.hpp"
#include <SDL3/SDL_gpu.h>

namespace bolt
{
    struct RenderContext;

    struct Texture
    {
        u32 index = 0;
        u32 mip_levels = 0;

        Texture() {}
        Texture(u32 idx, u32 ml)
            : index(idx), mip_levels(ml)
        {}

        bool is_valid() const
        {
            return (index != 0xffff) && (mip_levels != 0);
        }
    };

    #define TEXTURE_INVALID Texture(0xffff, 0)

    using TextureFormat = SDL_GPUTextureFormat;

    enum TextureUsage
    {
        TextureUsageSampler = SDL_GPU_TEXTUREUSAGE_SAMPLER,
        TextureUsageColorTarget = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET,
        TextureUsageDepthStencilTarget = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
    };

    enum SampleCount
    {
        SampleCount1 = SDL_GPU_SAMPLECOUNT_1,
        SampleCount2 = SDL_GPU_SAMPLECOUNT_2,
        SampleCount4 = SDL_GPU_SAMPLECOUNT_4,
        SampleCount8 = SDL_GPU_SAMPLECOUNT_8,
    };

    struct GPUTexture
    {
        SDL_GPUTexture* texture = nullptr;
        TextureFormat format = {};
        u32 width = 0;
        u32 height = 0;
        int mip_levels = 0;
        u32 sampler = 0; // @todo unused

        GPUTexture() {}
        GPUTexture(SDL_GPUTexture *tex, TextureFormat fm, u32 w, u32 h, int mip)
            :
            texture(tex), format(fm), width(w), height(h), mip_levels(mip)
        {}
    };

    struct TextureUpload
    {
        Texture target = {};
        SDL_Surface *src = nullptr;
    };

    struct TextureAtlas
    {
        Texture texture = {};
        float sprite_width = 0;
        float sprite_height = 0;
        int columns = 0;
        int rows = 0;

        TextureAtlas() {}
        TextureAtlas(Texture tex, float sp_width, float sp_height, int col, int row)
            :
            texture(tex), sprite_width(sp_width), sprite_height(sp_height), columns(col), rows(row)
        {}

        void set_texture(RenderContext* render, Texture tex, int col, int row);

        int element_count() const
        {
            return rows * columns;
        }

        vec2 calculate_position(int x, int y) const
        {
            return vec2(x * sprite_width, y * sprite_height);
        }

        vec2 calculate_position_index(int index) const
        {
            int x = index % columns;
            int y = index / columns;
            return calculate_position(x, y);
        }

        vec2 get_element_scale() const
        {
            return vec2(1.0f / float(columns), 1.0f / float(rows));
        }
    };

} // namespace

#endif // BOLT_TEXTURE_HPP