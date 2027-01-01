#ifndef BOLT_PIPELINE_HPP
#define BOLT_PIPELINE_HPP

#include "util/template.hpp"

namespace bolt
{
    struct RenderContext;

    using GraphicsPipelineId = u32;
    #define GRAPHICS_PIPELINE_INVALID   u32(-1)

    // @todo triangle strip etc.
    enum PrimitiveType
    {
        TriangleList = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        // @todo TriangleStrip = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP,
    };

    enum DrawType
    {
        DrawGeometry = 0,
        DrawLight    = 1,
    };

    struct GraphicsPipelineParameters
    {
        VertexInputType input = {};
        PrimitiveType primitive = {};
        DrawType draw_type = DrawGeometry;
        SDL_GPUMultisampleState multisample = {};
        SDL_GPUTextureFormat format = {};
        SDL_GPUTextureFormat depth_format = {};
    };

    struct GraphicsPipeline
    {
        // remember what parameters we created this with so that we can recreate it
        GraphicsPipelineParameters parameters = {};
        SDL_GPUGraphicsPipeline *pipeline = nullptr;
        u32 vertex_buffer = 0;
        u32 instance_buffer = 0;
        u32 index_buffer = 0;

        // @todo cleanup this isn't used for lights
        BucketList<DrawGroup> groups = {};

        bool use_predefined_buffers = false; // use the ones in the RenderContext and ignore the fields on this one
        bool frame_data = false;  // do we need to upload the instance data for this every frame?

        GraphicsPipeline() {}
        GraphicsPipeline(GraphicsPipelineParameters& params, SDL_GPUGraphicsPipeline* pline, bool predefined_buffers, bool frame)
            : parameters(params), pipeline(pline), use_predefined_buffers(predefined_buffers), frame_data(frame)
        {}
        GraphicsPipeline(GraphicsPipelineParameters& params, SDL_GPUGraphicsPipeline* pline, u32 vb, u32 instance, u32 index)
            : parameters(params), pipeline(pline), vertex_buffer(vb), instance_buffer(instance), index_buffer(index)
        {}
    };

    GraphicsPipelineParameters get_default_graphics_pipeline_parameters();
    SDL_GPUGraphicsPipeline *create_gpu_graphics_pipeline(GraphicsPipelineParameters* parameters, RenderContext* render, SDL_GPUShader* vertex, SDL_GPUShader* fragment);

} // namespace

#endif // BOLT_PIPELINE_HPP