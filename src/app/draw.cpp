#include <app/config.hpp>
#include <app/draw.hpp>
#include <util/math_util.hpp>
#include <util/common.hpp>
#include <util/log.hpp>

#include <SDL3_image/SDL_image.h>  // for IMG_Load

namespace bolt
{

    static_assert(sizeof(Vertex) == 32);
    static_assert(sizeof(VertexInstance) == 16);
    static_assert(sizeof(InstanceData) == 32);
    static_assert(sizeof(PointLight) == 24);

    static const auto DEBUG_COLOR = Colorf(0.6, 0.5, 0.4, 1.0);

    const SDL_GPUCullMode CullMode = SDL_GPU_CULLMODE_BACK;
    const SDL_GPUFillMode FillMode = SDL_GPU_FILLMODE_FILL;

    bool create_default_shaders(SDL_GPUDevice* device, DefaultShaders* shaders);
    void destroy_default_shaders(SDL_GPUDevice* device, DefaultShaders* shaders);

    void draw_mesh(RenderContext& render, MeshDraw& mesh);
    void draw_mesh_buffers(RenderContext& render, MeshDraw& mesh, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer);
    void draw_mesh_texture(RenderContext& render, MeshDraw& draw);
    void draw_mesh_texture_buffers(RenderContext& render, MeshDraw& draw, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer);
    // unused
    void draw_generic(RenderContext& render, GraphicsPipeline& pipeline);

    void draw_mesh_group(RenderContext& render, DrawGroup& group, SDL_GPURenderPass* pass, int vertex_buffer, int index_buffer, int instance_buffer, int instance_size);
    void draw_quads_texture(RenderContext& render, DrawGroup& group, SDL_GPURenderPass* pass);

    void generate_quad_mesh(MeshInstanceData *data, MeshReference* mesh);
    void generate_circle_mesh(MeshInstanceData *data, MeshReference* mesh);
    void generate_arrow_mesh(MeshInstanceData *data, MeshReference *reference);

    bool copy_frame_instance_data(RenderContext& render);
    void upload_frame_instance_data(RenderContext& render);
    bool copy_frame_light_data(RenderContext& render);
    void upload_frame_light_data(RenderContext& render);
    bool copy_frame_mesh_instance_data(RenderContext& render, MeshInstanceUpload& upload);
    void upload_frame_mesh_instance_data(RenderContext& render, MeshInstanceUpload& upload);
    bool copy_frame_mesh_data(RenderContext& render, MeshUpload& upload);
    void upload_frame_mesh_data(RenderContext& render, MeshUpload& upload);
    void upload_frame_texture_data(RenderContext& render);

    bool resize_gpu_buffers(RenderContext *render);

    void draw_user_pipelines(RenderContext& render, const DArray<GraphicsPipelineId>& pipelines);

    void reset_frame_data(RenderContext* render)
    {
        render->next_offset = 0;

        for (GPUBuffer& buffer : render->buffers)
        {
            if (buffer.per_frame)
            {
                buffer.used = 0;
            }
        }

        render->frameMeshDraw.discard_data();
        render->frameMeshDrawTex.discard_data();

        render->mesh_ref_frame.discard_data();

        for (auto& upload : render->frameTexture)
        {
            if (upload.src)
            {
                SDL_DestroySurface(upload.src);
            }
        }
        render->frameTexture.discard_data();

        render->instanceData.mark_empty();

        for (GraphicsPipeline& pipeline : render->graphics)
        {
            for (auto iter = pipeline.groups.begin(); iter != pipeline.groups.end(); ++iter)
            {
                if (iter->mesh.is_frame)
                {
                    pipeline.groups.remove(iter.index());
                }
                else
                {
                    iter->used = 0;
                }
            }
        }
    }

    bool copy_frame_data(RenderContext* render) {
        if (!copy_frame_instance_data(*render)) return false;
        if (render->doLighting) if (!copy_frame_light_data(*render)) return false;
        if (!copy_frame_mesh_data(*render, render->mesh_upload)) return false;
        if (!copy_frame_mesh_instance_data(*render, render->mesh_instance_upload)) return false;
        if (!copy_frame_mesh_instance_data(*render, render->mesh_instance_frame)) return false;
        return true;
    }

    void upload_frame_data(RenderContext* render) {
        upload_frame_instance_data(*render);
        if (render->doLighting) upload_frame_light_data(*render);
        upload_frame_mesh_data(*render, render->mesh_upload);
        upload_frame_mesh_instance_data(*render, render->mesh_instance_upload);
        upload_frame_mesh_instance_data(*render, render->mesh_instance_frame);
        upload_frame_texture_data(*render);
    }

    void render_present(RenderContext* render, SDL_Window* window) {
        if (!copy_frame_data(render))
        {
            reset_frame_data(render);
            return;
        }

        if (!render->get_command_buffer())
        {
            reset_frame_data(render);
            return;
        }

        if (!render->start_copy_pass())
        {
            reset_frame_data(render);
            render->cancel_command_buffer();
            return;
        }

        if (!resize_gpu_buffers(render))
        {
            reset_frame_data(render);
            render->cancel_command_buffer();
            return;
        }

        upload_frame_data(render);

        render->end_copy_pass();

        if (!render->start_render_pass())
        {
            reset_frame_data(render);
            render->cancel_command_buffer();
            return;
        }

        if (render->frameMeshDraw.size() > 0)
        {
            GraphicsPipeline& pipelineDefault = render->graphics.get(render->graphics_default);
            SDL_BindGPUGraphicsPipeline(render->frame.render_pass, pipelineDefault.pipeline);
            for (MeshDraw& draw : render->frameMeshDraw)
            {
                draw_mesh(*render, draw);
            }
        }

        if (render->frameMeshDrawTex.size() > 0)
        {
            GraphicsPipeline& pipelineTexture = render->graphics.get(render->graphics_texture);
            SDL_BindGPUGraphicsPipeline(render->frame.render_pass, pipelineTexture.pipeline);
            for (MeshDraw& draw : render->frameMeshDrawTex)
            {
                draw_mesh_texture(*render, draw);
            }
        }

        GraphicsPipeline& pipelineInstance = render->graphics.get(render->graphics_instance);
        if (pipelineInstance.groups.count() > 0)
        {
            SDL_BindGPUGraphicsPipeline(render->frame.render_pass, pipelineInstance.pipeline);
            for (DrawGroup& group : pipelineInstance.groups)
            {
                if (group.used > 0)
                {
                    BufferHandle vb = group.mesh.is_frame ? render->vertex_instance_frame : render->vertex_instance_buffer;
                    BufferHandle ib = group.mesh.is_frame ? render->index_instance_frame : render->index_instance_buffer;
                    draw_mesh_group(*render, group, render->frame.render_pass, vb, ib, render->instance_buffer, sizeof(InstanceData));
                }
            }
        }

        GraphicsPipeline& pipelineInstanceTexture = render->graphics.get(render->graphics_instance_texture);
        if (pipelineInstanceTexture.groups.count() > 0)
        {
            SDL_BindGPUGraphicsPipeline(render->frame.render_pass, pipelineInstanceTexture.pipeline);
            for (DrawGroup& group : pipelineInstanceTexture.groups)
            {
                if (group.used > 0)
                {
                    draw_quads_texture(*render, group, render->frame.render_pass);
                }
            }
        }

        // user pipelines
        draw_user_pipelines(*render, render->graphics_render);
        draw_user_pipelines(*render, render->graphics_unlit);

        render->end_render_pass();

        // it is an error to cancel the command buffer after acquiring it. see: SDL_CancelGPUCommandBuffer
        // defer acquiring it so that we can cancel if something fails earlier
        SDL_GPUTexture* swapchain = nullptr;
        u32 swapchain_width = 0;
        u32 swapchain_height = 0;

        if (render->doLighting)
        {
            if (!render->start_light_pass())
            {
                reset_frame_data(render);
                render->cancel_command_buffer();
                return;
            }

            DrawGroup lightGroup = {
                TEXTURE_INVALID,
                MeshId(MeshQuad),
                0,
                render->lights.size(),
                render->lights.size(),
                0,
                0,
                nullptr,
                MatrixDontUse
            };
            GraphicsPipeline& pipelineLight = render->graphics.get(render->graphics_light);
            SDL_BindGPUGraphicsPipeline(render->frame.light_pass, pipelineLight.pipeline);
            draw_mesh_group(*render, lightGroup, render->frame.light_pass, render->vertex_instance_buffer, render->index_instance_buffer, render->light_buffer, sizeof(PointLight));

            render->end_light_pass();

            if (!SDL_WaitAndAcquireGPUSwapchainTexture(render->frame.command_buffer, window, &swapchain, &swapchain_width, &swapchain_height))
            {
                reset_frame_data(render);
                render->cancel_command_buffer();
                log_error("Couldn't acquire swapchain texture: %s", SDL_GetError());
                return;
            }

            if (!swapchain)
            {
                reset_frame_data(render);
                render->submit_command_buffer();
                return;
            }

            if (!render->start_composition_pass(swapchain))
            {
                reset_frame_data(render);
                render->submit_command_buffer();
                return;
            }

            GraphicsPipeline& pipelineComposition = render->graphics.get(render->graphics_composition);
            SDL_BindGPUGraphicsPipeline(render->frame.composition_pass, pipelineComposition.pipeline);

            {
                SDL_GPUBufferBinding composition_vertex_binding = {};
                SDL_GPUBufferBinding composition_index_binding = {};

                composition_vertex_binding.buffer = render->buffers[render->vertex_instance_buffer].buffer;
                composition_vertex_binding.offset = 0;

                composition_index_binding.buffer = render->buffers[render->index_instance_buffer].buffer;
                composition_index_binding.offset = 0;

                SDL_GPUTexture* textures [2] = {
                    render->render_target,
                    render->light_target
                };
                SDL_GPUTextureSamplerBinding sampler_bindings [2] = {
                    { render->render_target, render->sampler },
                    { render->light_target, render->light_sampler }
                };

                SDL_BindGPUFragmentStorageTextures(render->frame.composition_pass, 0, textures, 2);
                SDL_BindGPUFragmentSamplers(render->frame.composition_pass, 0, sampler_bindings, 2);

                SDL_PushGPUFragmentUniformData(render->frame.command_buffer, 0, &render->ambient_light, sizeof(vec4));

                SDL_BindGPUVertexBuffers(render->frame.composition_pass, 0, &composition_vertex_binding, 1);
                SDL_BindGPUIndexBuffer(render->frame.composition_pass, &composition_index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);
                SDL_DrawGPUIndexedPrimitives(render->frame.composition_pass, 6, 1, 0, 0, 0);
            }

            render->end_composition_pass();
        }
        else
        {
            if (!SDL_WaitAndAcquireGPUSwapchainTexture(render->frame.command_buffer, window, &swapchain, &swapchain_width, &swapchain_height))
            {
                reset_frame_data(render);
                render->cancel_command_buffer();
                log_error("Couldn't acquire swapchain texture: %s", SDL_GetError());
                return;
            }

            if (!swapchain)
            {
                reset_frame_data(render);
                render->submit_command_buffer();
                return;
            }

            // copy render target to swapchain
            render->copy_to_swapchain(render->render_target, swapchain, swapchain_width, swapchain_height);
        }

        if (!render->start_unlit_pass(swapchain))
        {
            reset_frame_data(render);
            render->submit_command_buffer();
            log_error("Couldn't start unlit render pass: %s", SDL_GetError());
            return;
        }

        for (int i = 0; i < render->num_draw_layers; i++)
        {
            GraphicsPipeline& pipelineInstanceSwapchain = render->graphics.get(render->draw_layers[i].graphics_instance_swapchain);
            if (pipelineInstanceSwapchain.groups.count() > 0)
            {
                SDL_BindGPUGraphicsPipeline(render->frame.unlit_pass, pipelineInstanceSwapchain.pipeline);
                for (DrawGroup& group : pipelineInstanceSwapchain.groups)
                {
                    if (group.used > 0)
                    {
                        BufferHandle vb = group.mesh.is_frame ? render->vertex_instance_frame : render->vertex_instance_buffer;
                        BufferHandle ib = group.mesh.is_frame ? render->index_instance_frame : render->index_instance_buffer;
                        draw_mesh_group(*render, group, render->frame.unlit_pass, vb, ib, render->instance_buffer, sizeof(InstanceData));
                    }
                }
            }

            GraphicsPipeline& pipelineInstanceTextureSwapchain = render->graphics.get(render->draw_layers[i].graphics_instance_texture_swapchain);
            if (pipelineInstanceTextureSwapchain.groups.count() > 0)
            {
                SDL_BindGPUGraphicsPipeline(render->frame.unlit_pass, pipelineInstanceTextureSwapchain.pipeline);
                for (DrawGroup& group : pipelineInstanceTextureSwapchain.groups)
                {
                    if (group.used > 0)
                    {
                        draw_quads_texture(*render, group, render->frame.unlit_pass);
                    }
                }
            }
        }

        render->end_unlit_pass();

        render->submit_command_buffer();

        reset_frame_data(render);
    }

    bool RenderContext::get_command_buffer()
    {
        if (frame.command_buffer)
        {
            log_warning("Already got a command buffer and trying to get a new one");
            return false;
        }

        SDL_GPUCommandBuffer* command_buffer = SDL_AcquireGPUCommandBuffer(device);
        frame.command_buffer = command_buffer;
        return command_buffer ? true : false;
    }

    void RenderContext::submit_command_buffer()
    {
        if (frame.command_buffer)
        {
            SDL_SubmitGPUCommandBuffer(frame.command_buffer);
            frame.command_buffer = nullptr;
        }
    }

    SDL_GPUFence* RenderContext::submit_command_buffer_and_get_fence()
    {
        ASSERT(frame.command_buffer);
        return SDL_SubmitGPUCommandBufferAndAcquireFence(frame.command_buffer);
    }

    void RenderContext::wait_on_fence(SDL_GPUFence* fence)
    {
        SDL_WaitForGPUFences(device, true, &fence, 1);
    }

    void RenderContext::release_fence(SDL_GPUFence* fence)
    {
        SDL_ReleaseGPUFence(device, fence);
    }

    void RenderContext::cancel_command_buffer()
    {
        if (frame.command_buffer)
        {
            SDL_CancelGPUCommandBuffer(frame.command_buffer);
            frame.command_buffer = nullptr;
        }
    }

    DrawGroup& RenderContext::get_draw_group(DrawId id) const
    {
        return graphics.get(id.graphics).groups.get(id.draw);
    }

    bool RenderContext::start_render_pass() {
        SDL_GPURenderPass* render_pass = nullptr;

        SDL_GPUColorTargetInfo color_targets[1] = {};
        color_targets[0].texture = (sample_count == SampleCount1) ? render_target : msaa_target;
        color_targets[0].mip_level = 0;
        color_targets[0].layer_or_depth_plane = 0;
        color_targets[0].clear_color = SDL_FColor { COLOR_ARG(clear_color) };
        color_targets[0].load_op = SDL_GPU_LOADOP_CLEAR;
        color_targets[0].store_op = (sample_count == SampleCount1) ? SDL_GPU_STOREOP_STORE : SDL_GPU_STOREOP_RESOLVE;
        color_targets[0].resolve_texture = (sample_count == SampleCount1) ? nullptr : render_target;
        color_targets[0].resolve_mip_level = 0;
        color_targets[0].resolve_layer = 0;
        color_targets[0].cycle = true;
        color_targets[0].cycle_resolve_texture = true;

        SDL_GPUDepthStencilTargetInfo depth_stencil_info = {};
        depth_stencil_info.texture = depth_target;               /**< The texture that will be used as the depth stencil target by the render pass. */
        depth_stencil_info.clear_depth = 1;                     /**< The value to clear the depth component to at the beginning of the render pass. Ignored if SDL_GPU_LOADOP_CLEAR is not used. */
        depth_stencil_info.load_op = SDL_GPU_LOADOP_CLEAR;                 /**< What is done with the depth contents at the beginning of the render pass. */
        depth_stencil_info.store_op = SDL_GPU_STOREOP_STORE;               /**< What is done with the depth results of the render pass. */
        depth_stencil_info.stencil_load_op = SDL_GPU_LOADOP_CLEAR;         /**< What is done with the stencil contents at the beginning of the render pass. */
        depth_stencil_info.stencil_store_op = SDL_GPU_STOREOP_DONT_CARE;       /**< What is done with the stencil results of the render pass. */
        depth_stencil_info.cycle = true;                            /**< true cycles the texture if the texture is bound and any load ops are not LOAD */
        depth_stencil_info.clear_stencil = 0;                   /**< The value to clear the stencil component to at the beginning of the render pass. Ignored if SDL_GPU_LOADOP_CLEAR is not used. */
        // depth_stencil_info.mip_level;                       /**< The mip level to use as the depth stencil target. */
        // depth_stencil_info.layer;                           /**< The layer index to use as the depth stencil target. */

        render_pass = SDL_BeginGPURenderPass(frame.command_buffer, color_targets, 1, &depth_stencil_info);

        set_mvp(nullptr, MatrixDontUse);

        frame.render_pass = render_pass;
        return render_pass ? true : false;
    }

    void RenderContext::end_render_pass() {
        ASSERT(frame.render_pass);
        SDL_EndGPURenderPass(frame.render_pass);
        frame.render_pass = nullptr;
    }

    bool RenderContext::start_light_pass() {
        SDL_GPURenderPass* light_pass = nullptr;

        SDL_GPUColorTargetInfo color_targets[1] = {};
        color_targets[0].texture = light_target;
        color_targets[0].mip_level = 0;
        color_targets[0].layer_or_depth_plane = 0;
        color_targets[0].clear_color = SDL_FColor { COLOR_ARG(light_clear_color) };
        color_targets[0].load_op = SDL_GPU_LOADOP_CLEAR;
        color_targets[0].store_op = SDL_GPU_STOREOP_STORE;
        color_targets[0].resolve_texture = nullptr;
        color_targets[0].resolve_mip_level = 0;
        color_targets[0].resolve_layer = 0;
        color_targets[0].cycle = true;
        color_targets[0].cycle_resolve_texture = false;

        light_pass = SDL_BeginGPURenderPass(frame.command_buffer, color_targets, 1, nullptr);

        set_mvp(nullptr, MatrixDontUse);

        frame.light_pass = light_pass;
        return light_pass ? true : false;
    }

    void RenderContext::end_light_pass() {
        ASSERT(frame.light_pass);
        SDL_EndGPURenderPass(frame.light_pass);
        frame.light_pass = nullptr;
    }

    bool RenderContext::start_composition_pass(SDL_GPUTexture *swapchain) {
        SDL_GPURenderPass* composition_pass = nullptr;

        SDL_GPUColorTargetInfo color_targets[1] = {};
        color_targets[0].texture = swapchain;
        color_targets[0].mip_level = 0;
        color_targets[0].layer_or_depth_plane = 0;
        color_targets[0].clear_color = SDL_FColor { COLOR_ARG(light_clear_color) };
        color_targets[0].load_op = SDL_GPU_LOADOP_CLEAR;
        color_targets[0].store_op = SDL_GPU_STOREOP_STORE;
        color_targets[0].resolve_texture = nullptr;
        color_targets[0].resolve_mip_level = 0;
        color_targets[0].resolve_layer = 0;
        color_targets[0].cycle = true;
        color_targets[0].cycle_resolve_texture = false;

        composition_pass = SDL_BeginGPURenderPass(frame.command_buffer, color_targets, 1, nullptr);

        set_mvp(nullptr, MatrixDontUse);

        frame.composition_pass = composition_pass;
        return composition_pass ? true : false;
    }

    void RenderContext::end_composition_pass() {
        ASSERT(frame.composition_pass);
        SDL_EndGPURenderPass(frame.composition_pass);
        frame.composition_pass = nullptr;
    }

    bool RenderContext::start_unlit_pass(SDL_GPUTexture *swapchain) {
        SDL_GPURenderPass* unlit_pass = nullptr;

        SDL_GPUColorTargetInfo color_targets[1] = {};
        color_targets[0].texture = swapchain;
        color_targets[0].mip_level = 0;
        color_targets[0].layer_or_depth_plane = 0;
        color_targets[0].clear_color = SDL_FColor {};
        color_targets[0].load_op = SDL_GPU_LOADOP_LOAD;
        color_targets[0].store_op = SDL_GPU_STOREOP_STORE;
        color_targets[0].resolve_texture = nullptr;
        color_targets[0].resolve_mip_level = 0;
        color_targets[0].resolve_layer = 0;
        color_targets[0].cycle = false;
        color_targets[0].cycle_resolve_texture = false;

        unlit_pass = SDL_BeginGPURenderPass(frame.command_buffer, color_targets, 1, nullptr);

        set_mvp(nullptr, MatrixDontUse, window_size.x, window_size.y);

        frame.unlit_pass = unlit_pass;
        return unlit_pass ? true : false;
    }

    void RenderContext::end_unlit_pass() {
        ASSERT(frame.unlit_pass);
        SDL_EndGPURenderPass(frame.unlit_pass);
        frame.unlit_pass = nullptr;
    }

    void RenderContext::copy_to_swapchain(SDL_GPUTexture *texture, SDL_GPUTexture* swapchain, u32 swapchain_width, u32 swapchain_height)
    {
        SDL_GPUBlitRegion rt_region = {};
        rt_region.texture = texture;
        rt_region.x = 0;
        rt_region.y = 0;
        rt_region.w = render_size.x;
        rt_region.h = render_size.y;

        SDL_GPUBlitRegion sc_region = {};
        sc_region.texture = swapchain;
        sc_region.x = 0;
        sc_region.y = 0;
        sc_region.w = swapchain_width;
        sc_region.h = swapchain_height;

        SDL_GPUBlitInfo blit_info = {};
        blit_info.source = rt_region;       /**< The source region for the blit. */
        blit_info.destination = sc_region;  /**< The destination region for the blit. */
        blit_info.load_op = SDL_GPU_LOADOP_CLEAR;          /**< What is done with the contents of the destination before the blit. */
        blit_info.clear_color = SDL_FColor {COLOR_ARG(clear_color) };         /**< The color to clear the destination region to before the blit. Ignored if load_op is not SDL_GPU_LOADOP_CLEAR. */
        blit_info.flip_mode = SDL_FLIP_NONE;         /**< The flip mode for the source region. */
        blit_info.filter = SDL_GPU_FILTER_LINEAR;           /**< The filter mode used when blitting. */

        SDL_BlitGPUTexture(frame.command_buffer, &blit_info);
    }

    bool RenderContext::start_copy_pass() {
        frame.copy_pass = SDL_BeginGPUCopyPass(frame.command_buffer);
        return frame.copy_pass ? true : false;
    }

    void RenderContext::end_copy_pass() {
        ASSERT(frame.copy_pass);
        SDL_EndGPUCopyPass(frame.copy_pass);
        frame.copy_pass = nullptr;
    }

    bool initialize_render_context(RenderContext* render, SDL_Window* window, bool enableGpuDebug)
    {
        SDL_GPUDevice* device = SDL_CreateGPUDevice(SDL_GPU_SHADERFORMAT_SPIRV | SDL_GPU_SHADERFORMAT_DXIL | SDL_GPU_SHADERFORMAT_MSL, enableGpuDebug, nullptr);
        if (!device)
        {
            log_error("Couldn't create gpu device: %s", SDL_GetError());
            return false;
        }

    #if GRAPHICS_DEBUG
        int driver_count = SDL_GetNumGPUDrivers();
        log_info("Available SDL GPU driver count: %d", driver_count);
        for (int i = 0;  i < driver_count; i++)
        {
            log_info("%s", SDL_GetGPUDriver(i));
        }

        log_info("Created a device using: %s", SDL_GetGPUDeviceDriver(device));
    #endif // GRAPHICS_DEBUG

        if (!SDL_ClaimWindowForGPUDevice(device, window))
        {
            log_error("Couldn't claim gpu device");
            return false;
        }

        render->device = device;

        mat4 orthographic = orthographic_projection_matrix(-1.0, 1.0, -1.0, 1.0, -1.0, 1.0);
        mat4 camera = camera_matrix(vec2(0, 0), vec2(1,1));
        mat4mul(&render->mvp, &orthographic, &camera);

        return true;
    }

    GraphicsPipelineParameters get_default_graphics_pipeline_parameters()
    {
        GraphicsPipelineParameters parameters = {};
        parameters.format = RenderFormat;
        parameters.primitive = TriangleList;
        parameters.depth_format = SDL_GPU_TEXTUREFORMAT_INVALID;
        parameters.input = InputVertex;

        parameters.multisample.sample_count = SDL_GPU_SAMPLECOUNT_1;  /**< The number of samples to be used in rasterization. */
        parameters.multisample.sample_mask = 0;               /**< Reserved for future use. Must be set to 0. */
        parameters.multisample.enable_mask = false;                 /**< Reserved for future use. Must be set to false. */
        parameters.multisample.enable_alpha_to_coverage = false;    /**< true enables the alpha-to-coverage feature. */

        return parameters;
    }

    SDL_GPUGraphicsPipeline* create_gpu_graphics_pipeline(GraphicsPipelineParameters* parameters, RenderContext* render, SDL_GPUShader* vertex, SDL_GPUShader* fragment)
    {
        SDL_GPUVertexInputState vertex_input = {};

        SDL_GPUVertexBufferDescription vertex_buffer_description[VBufferDescriptionCountMax] = {};
        SDL_GPUVertexAttribute vertex_attributes[InputAttributeCountMax] = {};

        if (parameters->input == InputVertex)
        {
            vertex_buffer_description[0].slot = 0;                        /**< The binding slot of the vertex buffer. */
            vertex_buffer_description[0].pitch = sizeof(Vertex);                       /**< The size of a single element + the offset between elements. */
            vertex_buffer_description[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;  /**< Whether attribute addressing is a function of the vertex index or instance index. */

            vertex_attributes[0].location = 0;                    /**< The shader input location index. */
            vertex_attributes[0].buffer_slot = 0;                 /**< The binding slot of the associated vertex buffer. */
            vertex_attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;  /**< The size and type of the attribute data. */
            vertex_attributes[0].offset = 0;                      /**< The byte offset of this attribute relative to the start of the vertex element. */

            vertex_attributes[1].location = 1;                    /**< The shader input location index. */
            vertex_attributes[1].buffer_slot = 0;                 /**< The binding slot of the associated vertex buffer. */
            vertex_attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;  /**< The size and type of the attribute data. */
            vertex_attributes[1].offset = sizeof(float) * 2;                      /**< The byte offset of this attribute relative to the start of the vertex element. */

            vertex_attributes[2].location = 2;                    /**< The shader input location index. */
            vertex_attributes[2].buffer_slot = 0;                 /**< The binding slot of the associated vertex buffer. */
            vertex_attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT4;  /**< The size and type of the attribute data. */
            vertex_attributes[2].offset = sizeof(float) * 4;                      /**< The byte offset of this attribute relative to the start of the vertex element. */

           vertex_input = {
                vertex_buffer_description,  /**< A pointer to an array of vertex buffer descriptions. */
                VBufferDescriptionCountVertex,                          /**< The number of vertex buffer descriptions in the above array. */
                vertex_attributes,                   /**< A pointer to an array of vertex attribute descriptions. */
                InputAttributeCountVertex                          /**< The number of vertex attribute descriptions in the above array. */
            };
        }
        else if (parameters->input == InputInstance)
        {
            vertex_buffer_description[0].slot = 0;
            vertex_buffer_description[0].pitch = sizeof(VertexInstance);
            vertex_buffer_description[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

            vertex_buffer_description[1].slot = 1;
            vertex_buffer_description[1].pitch = sizeof(InstanceData);
            vertex_buffer_description[1].input_rate = SDL_GPU_VERTEXINPUTRATE_INSTANCE;

            // vertex position
            vertex_attributes[0].location = 0;
            vertex_attributes[0].buffer_slot = 0;
            vertex_attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            vertex_attributes[0].offset = 0;

            // uv
            vertex_attributes[1].location = 1;
            vertex_attributes[1].buffer_slot = 0;
            vertex_attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            vertex_attributes[1].offset = sizeof(float) * 2;

            // instance position
            vertex_attributes[2].location = 2;
            vertex_attributes[2].buffer_slot = 1;
            vertex_attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            vertex_attributes[2].offset = 0;

            // rotation and flags
            vertex_attributes[3].location = 3;
            vertex_attributes[3].buffer_slot = 1;
            vertex_attributes[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            vertex_attributes[3].offset = offsetof(InstanceData, rotation);

            // scale
            vertex_attributes[4].location = 4;
            vertex_attributes[4].buffer_slot = 1;
            vertex_attributes[4].format = SDL_GPU_VERTEXELEMENTFORMAT_USHORT2_NORM;
            vertex_attributes[4].offset = offsetof(InstanceData, scale);

            // color
            vertex_attributes[5].location = 5;
            vertex_attributes[5].buffer_slot = 1;
            vertex_attributes[5].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
            vertex_attributes[5].offset = offsetof(InstanceData, color);

            // source offset
            vertex_attributes[6].location = 6;
            vertex_attributes[6].buffer_slot = 1;
            vertex_attributes[6].format = SDL_GPU_VERTEXELEMENTFORMAT_USHORT2_NORM;
            vertex_attributes[6].offset = offsetof(InstanceData, sourceOffset);

            // source scale
            vertex_attributes[7].location = 7;
            vertex_attributes[7].buffer_slot = 1;
            vertex_attributes[7].format = SDL_GPU_VERTEXELEMENTFORMAT_USHORT2_NORM;
            vertex_attributes[7].offset = offsetof(InstanceData, sourceScale);

            vertex_input = {
                vertex_buffer_description,  /**< A pointer to an array of vertex buffer descriptions. */
                VBufferDescriptionCountInstance,                          /**< The number of vertex buffer descriptions in the above array. */
                vertex_attributes,                   /**< A pointer to an array of vertex attribute descriptions. */
                InputAttributeCountInstance                          /**< The number of vertex attribute descriptions in the above array. */
            };
        }
        else if (parameters->input == InputLight)
        {
            vertex_buffer_description[0].slot = 0;
            vertex_buffer_description[0].pitch = sizeof(VertexInstance);
            vertex_buffer_description[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;

            vertex_buffer_description[1].slot = 1;
            vertex_buffer_description[1].pitch = sizeof(PointLight);
            vertex_buffer_description[1].input_rate = SDL_GPU_VERTEXINPUTRATE_INSTANCE;

            // vertex position
            vertex_attributes[0].location = 0;
            vertex_attributes[0].buffer_slot = 0;
            vertex_attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            vertex_attributes[0].offset = 0;

            // @todo we don't actually need them for lights
            // uv
            vertex_attributes[1].location = 1;
            vertex_attributes[1].buffer_slot = 0;
            vertex_attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;
            vertex_attributes[1].offset = sizeof(float) * 2;

            // light position
            vertex_attributes[2].location = 2;
            vertex_attributes[2].buffer_slot = 1;
            vertex_attributes[2].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT3;
            vertex_attributes[2].offset = 0;

            // radius
            vertex_attributes[3].location = 3;
            vertex_attributes[3].buffer_slot = 1;
            vertex_attributes[3].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            vertex_attributes[3].offset = offsetof(PointLight, radius);

            // brightness
            vertex_attributes[4].location = 4;
            vertex_attributes[4].buffer_slot = 1;
            vertex_attributes[4].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT;
            vertex_attributes[4].offset = offsetof(PointLight, brightness);

            // color
            vertex_attributes[5].location = 5;
            vertex_attributes[5].buffer_slot = 1;
            vertex_attributes[5].format = SDL_GPU_VERTEXELEMENTFORMAT_UBYTE4_NORM;
            vertex_attributes[5].offset = offsetof(PointLight, color);

            vertex_input = {
                vertex_buffer_description,  /**< A pointer to an array of vertex buffer descriptions. */
                VBufferDescriptionCountLight,                          /**< The number of vertex buffer descriptions in the above array. */
                vertex_attributes,                   /**< A pointer to an array of vertex attribute descriptions. */
                InputAttributeCountLight                          /**< The number of vertex attribute descriptions in the above array. */
            };
        }
        else if (parameters->input == InputComposition)
        {
            vertex_buffer_description[0].slot = 0;                        /**< The binding slot of the vertex buffer. */
            vertex_buffer_description[0].pitch = sizeof(VertexInstance);                       /**< The size of a single element + the offset between elements. */
            vertex_buffer_description[0].input_rate = SDL_GPU_VERTEXINPUTRATE_VERTEX;  /**< Whether attribute addressing is a function of the vertex index or instance index. */

            vertex_attributes[0].location = 0;                    /**< The shader input location index. */
            vertex_attributes[0].buffer_slot = 0;                 /**< The binding slot of the associated vertex buffer. */
            vertex_attributes[0].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;  /**< The size and type of the attribute data. */
            vertex_attributes[0].offset = 0;                      /**< The byte offset of this attribute relative to the start of the vertex element. */

            vertex_attributes[1].location = 1;                    /**< The shader input location index. */
            vertex_attributes[1].buffer_slot = 0;                 /**< The binding slot of the associated vertex buffer. */
            vertex_attributes[1].format = SDL_GPU_VERTEXELEMENTFORMAT_FLOAT2;  /**< The size and type of the attribute data. */
            vertex_attributes[1].offset = sizeof(float) * 2;                      /**< The byte offset of this attribute relative to the start of the vertex element. */

           vertex_input = {
                vertex_buffer_description,  /**< A pointer to an array of vertex buffer descriptions. */
                VBufferDescriptionCountComposition,                          /**< The number of vertex buffer descriptions in the above array. */
                vertex_attributes,                   /**< A pointer to an array of vertex attribute descriptions. */
                InputAttributeCountComposition                          /**< The number of vertex attribute descriptions in the above array. */
            };
        }
        else
        {
            panic("Invalid graphics pipeline vertex input format");
        }

        SDL_GPURasterizerState rasterizer = {};
        rasterizer.fill_mode = FillMode;         /**< Whether polygons will be filled in or drawn as lines. */
        rasterizer.cull_mode = CullMode;         /**< The facing direction in which triangles will be culled. */
        rasterizer.front_face = SDL_GPU_FRONTFACE_COUNTER_CLOCKWISE;       /**< The vertex winding that will cause a triangle to be determined as front-facing. */
        // rasterizer.depth_bias_constant_factor;  /**< A scalar factor controlling the depth value added to each fragment. */
        // rasterizer.depth_bias_clamp;            /**< The maximum depth bias of a fragment. */
        // rasterizer.depth_bias_slope_factor;     /**< A scalar factor applied to a fragment's slope in depth calculations. */
        // rasterizer.enable_depth_bias;            /**< true to bias fragment depth values. */
        rasterizer.enable_depth_clip = true;            /**< true to enable depth clip, false to enable depth clamp. */

        SDL_GPUMultisampleState multisample = parameters->multisample;

        SDL_GPUDepthStencilState stencil = {};
        // equal so that we do blending if their depths are equal
        stencil.compare_op = SDL_GPU_COMPAREOP_LESS_OR_EQUAL;
        stencil.enable_depth_test = true;                     /**< true enables the depth test. */
        stencil.enable_depth_write = true;                    /**< true enables depth writes. Depth writes are always disabled when enable_depth_test is false. */
        stencil.enable_stencil_test = false;                   /**< true enables the stencil test. */

        SDL_GPUColorTargetBlendState blend_state = {};
        if (parameters->draw_type == DrawGeometry)
        {
            blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_SRC_ALPHA;     /**< The value to be multiplied by the source RGB value. */
            blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE_MINUS_SRC_ALPHA;     /**< The value to be multiplied by the destination RGB value. */
            blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;                /**< The blend operation for the RGB components. */
            blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;     /**< The value to be multiplied by the source alpha. */
            blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ZERO;     /**< The value to be multiplied by the destination alpha. */
            blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;                /**< The blend operation for the alpha component. */
            // blend_state.color_write_mask = 0;  /**< A bitmask specifying which of the RGBA components are enabled for writing. Writes to all channels if enable_color_write_mask is false. */
            blend_state.enable_blend = true;                            /**< Whether blending is enabled for the color target. */
            blend_state.enable_color_write_mask = false;                 /**< Whether the color write mask is enabled. */
        }
        else if (parameters->draw_type == DrawLight)
        {
            blend_state.src_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            blend_state.dst_color_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            blend_state.color_blend_op = SDL_GPU_BLENDOP_ADD;
            blend_state.src_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            blend_state.dst_alpha_blendfactor = SDL_GPU_BLENDFACTOR_ONE;
            blend_state.alpha_blend_op = SDL_GPU_BLENDOP_ADD;
            blend_state.enable_blend = true;
            blend_state.enable_color_write_mask = false;
        }

        SDL_GPUColorTargetDescription color_target_description[1] = {};

        color_target_description[0].format = parameters->format;
        color_target_description[0].blend_state = blend_state;  /**< The blend state to be used for the color target. */

        SDL_GPUGraphicsPipelineTargetInfo target_info = {};
        target_info.color_target_descriptions = color_target_description;  /**< A pointer to an array of color target descriptions. */
        target_info.num_color_targets = ARRAY_SIZE(color_target_description);                                        /**< The number of color target descriptions in the above array. */
        target_info.depth_stencil_format = parameters->depth_format;
        target_info.has_depth_stencil_target = (parameters->depth_format != SDL_GPU_TEXTUREFORMAT_INVALID);

        SDL_GPUGraphicsPipelineCreateInfo pipelineInfo = {};
        pipelineInfo.vertex_shader = vertex;
        pipelineInfo.fragment_shader = fragment;
        pipelineInfo.vertex_input_state = vertex_input;
        pipelineInfo.primitive_type = (SDL_GPUPrimitiveType) parameters->primitive;
        pipelineInfo.rasterizer_state = rasterizer;
        pipelineInfo.multisample_state = multisample;
        pipelineInfo.depth_stencil_state = stencil;
        pipelineInfo.target_info = target_info;

        SDL_GPUGraphicsPipeline *pipeline = SDL_CreateGPUGraphicsPipeline(render->device, &pipelineInfo);
        return pipeline;
    }

    bool init_gpu_renderer(RenderContext* render, RenderInitConfig* conf, SDL_Window* window)
    {
        DefaultShaders shaders = {};
        if (!create_default_shaders(render->device, &shaders))
        {
            log_error("Couldn't create default shaders");
            return false;
        }

        GraphicsPipelineParameters pipeline_parameters = get_default_graphics_pipeline_parameters();
        GraphicsPipelineParameters pipeline_parameters_instance = get_default_graphics_pipeline_parameters();
        GraphicsPipelineParameters pipeline_parameters_light = get_default_graphics_pipeline_parameters();
        GraphicsPipelineParameters pipeline_parameters_composition = get_default_graphics_pipeline_parameters();

        pipeline_parameters.depth_format = DepthFormat;
        pipeline_parameters_instance.depth_format = DepthFormat;
        pipeline_parameters_instance.input = InputInstance;

        pipeline_parameters_light.input = InputLight;
        pipeline_parameters_light.draw_type = DrawLight;

        pipeline_parameters_composition.format = SDL_GetGPUSwapchainTextureFormat(render->device, window);
        pipeline_parameters_composition.input = InputComposition;

        SDL_GPUGraphicsPipeline* pipeline = create_gpu_graphics_pipeline(&pipeline_parameters, render, shaders.vertex, shaders.fragment);
        if (!pipeline)
        {
            log_error("Failed to create graphics pipeline: %s", SDL_GetError());
            return false;
        }

        SDL_GPUGraphicsPipeline* pipeline_texture = create_gpu_graphics_pipeline(&pipeline_parameters, render, shaders.vertex, shaders.fragmentTexture);
        if (!pipeline_texture)
        {
            log_error("Failed to create graphics pipeline: %s", SDL_GetError());
            return false;
        }

        SDL_GPUGraphicsPipeline* pipeline_instance = create_gpu_graphics_pipeline(&pipeline_parameters_instance, render, shaders.vertexInstance, shaders.fragment);
        if (!pipeline_instance)
        {
            log_error("Failed to create graphics pipeline: %s", SDL_GetError());
            return false;
        }

        SDL_GPUGraphicsPipeline* pipeline_instance_texture = create_gpu_graphics_pipeline(&pipeline_parameters_instance, render, shaders.vertexInstance, shaders.fragmentTexture);
        if (!pipeline_instance_texture)
        {
            log_error("Failed to create graphics pipeline: %s", SDL_GetError());
            return false;
        }

        SDL_GPUGraphicsPipeline* pipeline_light = nullptr;
        SDL_GPUGraphicsPipeline* pipeline_composition = nullptr;
        if (conf->doLights)
        {
            pipeline_light = create_gpu_graphics_pipeline(&pipeline_parameters_light, render, shaders.vertexLight, shaders.fragmentLight);
            if (!pipeline_light)
            {
                log_error("Failed to create graphics pipeline: %s", SDL_GetError());
                return false;
            }

            pipeline_composition = create_gpu_graphics_pipeline(&pipeline_parameters_composition, render, shaders.vertexComposition, shaders.fragmentComposition);
            if (!pipeline_composition)
            {
                log_error("Failed to create graphics pipeline: %s", SDL_GetError());
                return false;
            }
        }

        SDL_GPUTransferBufferCreateInfo transferInfo = {};
        transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        transferInfo.size = InitTransferBufferSize;
        SDL_GPUTransferBuffer* vertex_transfer_buffer = SDL_CreateGPUTransferBuffer(render->device, &transferInfo);
        SDL_GPUTransferBuffer* texture_transfer_buffer = SDL_CreateGPUTransferBuffer(render->device, &transferInfo);
        SDL_GPUTransferBuffer* instance_transfer_buffer = SDL_CreateGPUTransferBuffer(render->device, &transferInfo);
        SDL_GPUTransferBuffer* instance_frame_transfer_buffer = SDL_CreateGPUTransferBuffer(render->device, &transferInfo);
        SDL_GPUTransferBuffer* group_transfer_buffer = SDL_CreateGPUTransferBuffer(render->device, &transferInfo);
        SDL_GPUTransferBuffer* light_transfer_buffer = SDL_CreateGPUTransferBuffer(render->device, &transferInfo);

        if (!(vertex_transfer_buffer && texture_transfer_buffer && instance_transfer_buffer && instance_frame_transfer_buffer &&
              group_transfer_buffer && light_transfer_buffer))
        {
            log_error("Couldn't create transfer buffer");
            return false;
        }

        SDL_GPUBufferCreateInfo vertexBufferCI = { SDL_GPU_BUFFERUSAGE_VERTEX, InitVertexBufferSize };
        SDL_GPUBufferCreateInfo indexBufferCI = { SDL_GPU_BUFFERUSAGE_INDEX, InitIndexBufferSize };
        SDL_GPUBufferCreateInfo instanceBufferCI = { SDL_GPU_BUFFERUSAGE_VERTEX, InitInstanceBufferSize };
        SDL_GPUBufferCreateInfo lightBufferCI = { SDL_GPU_BUFFERUSAGE_VERTEX, InitInstanceBufferSize };

        SDL_GPUBuffer* vertex_buffer = SDL_CreateGPUBuffer(render->device, &vertexBufferCI);
        SDL_GPUBuffer* index_buffer = SDL_CreateGPUBuffer(render->device, &indexBufferCI);
        SDL_GPUBuffer* vertex_frame = SDL_CreateGPUBuffer(render->device, &vertexBufferCI);
        SDL_GPUBuffer* index_frame = SDL_CreateGPUBuffer(render->device, &indexBufferCI);
        SDL_GPUBuffer* vertex_instance_buffer = SDL_CreateGPUBuffer(render->device, &vertexBufferCI);
        SDL_GPUBuffer* index_instance_buffer = SDL_CreateGPUBuffer(render->device, &indexBufferCI);
        SDL_GPUBuffer* vertex_instance_frame = SDL_CreateGPUBuffer(render->device, &vertexBufferCI);
        SDL_GPUBuffer* index_instance_frame = SDL_CreateGPUBuffer(render->device, &indexBufferCI);
        SDL_GPUBuffer* instance_buffer = SDL_CreateGPUBuffer(render->device, &instanceBufferCI);
        SDL_GPUBuffer* light_buffer = nullptr;
        if (conf->doLights)
        {
            light_buffer = SDL_CreateGPUBuffer(render->device, &lightBufferCI);
            if (!light_buffer)
            {
                log_error("Couldn't create light buffer");
                return false;
            }
        }

        if (!(vertex_instance_buffer && index_instance_buffer && instance_buffer && vertex_instance_frame && index_instance_frame))
        {
            log_error("Couldn't create vertex buffer: %s", SDL_GetError());
            return false;
        }

        SDL_GPUSamplerCreateInfo samplerCI = {};
        samplerCI.min_filter = SDL_GPU_FILTER_LINEAR;                  /**< The minification filter to apply to lookups. */
        samplerCI.mag_filter = SDL_GPU_FILTER_LINEAR;                  /**< The magnification filter to apply to lookups. */
        samplerCI.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;      /**< The mipmap filter to apply to lookups. */
        samplerCI.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;  /**< The addressing mode for U coordinates outside [0, 1). */
        samplerCI.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;  /**< The addressing mode for V coordinates outside [0, 1). */
        samplerCI.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;  /**< The addressing mode for W coordinates outside [0, 1). */
        // samplerCI.mip_lod_bias;                        /**< The bias to be added to mipmap LOD calculation. */
        // samplerCI.max_anisotropy;                      /**< The anisotropy value clamp used by the sampler. If enable_anisotropy is false, this is ignored. */
        // samplerCI.compare_op = {};               /**< The comparison operator to apply to fetched data before filtering. */
        samplerCI.min_lod = 0;                             /**< Clamps the minimum of the computed LOD value. */
        samplerCI.max_lod = 8;                             /**< Clamps the maximum of the computed LOD value. */
        // samplerCI.enable_anisotropy = false;                    /**< true to enable anisotropic filtering. */
        // samplerCI.enable_compare = false;                       /**< true to enable comparison against a reference value during lookups. */
        SDL_GPUSampler *sampler = SDL_CreateGPUSampler(render->device, &samplerCI);

        SDL_GPUSamplerCreateInfo lightSamplerCI = {};
        lightSamplerCI.min_filter = SDL_GPU_FILTER_LINEAR;                  /**< The minification filter to apply to lookups. */
        lightSamplerCI.mag_filter = SDL_GPU_FILTER_LINEAR;                  /**< The magnification filter to apply to lookups. */
        lightSamplerCI.mipmap_mode = SDL_GPU_SAMPLERMIPMAPMODE_LINEAR;      /**< The mipmap filter to apply to lookups. */
        lightSamplerCI.address_mode_u = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;  /**< The addressing mode for U coordinates outside [0, 1). */
        lightSamplerCI.address_mode_v = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;  /**< The addressing mode for V coordinates outside [0, 1). */
        lightSamplerCI.address_mode_w = SDL_GPU_SAMPLERADDRESSMODE_CLAMP_TO_EDGE;  /**< The addressing mode for W coordinates outside [0, 1). */
        lightSamplerCI.min_lod = 0;                             /**< Clamps the minimum of the computed LOD value. */
        lightSamplerCI.max_lod = 8;                             /**< Clamps the maximum of the computed LOD value. */
        SDL_GPUSampler *light_sampler = SDL_CreateGPUSampler(render->device, &lightSamplerCI);

        if (!(sampler && light_sampler))
        {
            log_error("Couldn't create gpu sampler: %s", SDL_GetError());
            return false;
        }

        SDL_GPUTexture *render_target = nullptr;
        {
            // to suppress a d3d12 warning
            SDL_PropertiesID renderTargetProperties = SDL_CreateProperties();
            SDL_SetFloatProperty(renderTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_R_FLOAT", ClearColorDefault.r);
            SDL_SetFloatProperty(renderTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_G_FLOAT", ClearColorDefault.g);
            SDL_SetFloatProperty(renderTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_B_FLOAT", ClearColorDefault.b);
            SDL_SetFloatProperty(renderTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_A_FLOAT", ClearColorDefault.a);

            SDL_GPUTextureCreateInfo renderTargetCI = {};
            renderTargetCI.type = SDL_GPU_TEXTURETYPE_2D;
            renderTargetCI.format = RenderFormat;
            renderTargetCI.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            renderTargetCI.width = conf->render_width;
            renderTargetCI.height = conf->render_height;
            renderTargetCI.layer_count_or_depth = 1;
            renderTargetCI.num_levels = 1;
            renderTargetCI.sample_count = SDL_GPU_SAMPLECOUNT_1;
            render_target = SDL_CreateGPUTexture(render->device, &renderTargetCI);

            SDL_DestroyProperties(renderTargetProperties);
        }

        if (!render_target)
        {
            log_error("Couldn't create render target: %s", SDL_GetError());
            return false;
        }

        SDL_GPUTexture *msaa_target = nullptr;
        if (conf->sample_count != SampleCount1)
        {
            SDL_GPUTextureCreateInfo msaaTargetCI = {};
            msaaTargetCI.type = SDL_GPU_TEXTURETYPE_2D;
            msaaTargetCI.format = RenderFormat;
            msaaTargetCI.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET;
            msaaTargetCI.width = conf->render_width;
            msaaTargetCI.height = conf->render_height;
            msaaTargetCI.layer_count_or_depth = 1;
            msaaTargetCI.num_levels = 1;
            msaaTargetCI.sample_count = (SDL_GPUSampleCount) conf->sample_count;

            msaa_target = SDL_CreateGPUTexture(render->device, &msaaTargetCI);
            if (!msaa_target)
            {
                log_error("Couldn't create msaa target: %s", SDL_GetError());
                return false;
            }
        }

        SDL_GPUTexture *depth_target = nullptr;
        {
            // to suppress a d3d12 warning
            SDL_PropertiesID depthTargetProperties = SDL_CreateProperties();
            SDL_SetFloatProperty(depthTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_DEPTH_FLOAT", 1);

            SDL_GPUTextureCreateInfo depthTargetCI = {};
            depthTargetCI.type = SDL_GPU_TEXTURETYPE_2D;
            depthTargetCI.format = DepthFormat; // D16
            depthTargetCI.usage = SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            depthTargetCI.width = conf->render_width;
            depthTargetCI.height = conf->render_height;
            depthTargetCI.layer_count_or_depth = 1;
            depthTargetCI.num_levels = 1;
            depthTargetCI.sample_count = SDL_GPU_SAMPLECOUNT_1;//(SDL_GPUSampleCount) conf->sample_count;
            depth_target = SDL_CreateGPUTexture(render->device, &depthTargetCI);

            SDL_DestroyProperties(depthTargetProperties);
        }

        if (!depth_target)
        {
            log_error("Couldn't create depth target: %s", SDL_GetError());
            return false;
        }

        SDL_GPUTexture* light_target = nullptr;
        if (conf->doLights)
        {
            // to suppress a d3d12 warning
            SDL_PropertiesID lightTargetProperties = SDL_CreateProperties();
            SDL_SetFloatProperty(lightTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_R_FLOAT", LightClearColorDefault.r);
            SDL_SetFloatProperty(lightTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_G_FLOAT", LightClearColorDefault.g);
            SDL_SetFloatProperty(lightTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_B_FLOAT", LightClearColorDefault.b);
            SDL_SetFloatProperty(lightTargetProperties, "SDL_PROP_GPU_TEXTURE_CREATE_D3D12_CLEAR_A_FLOAT", LightClearColorDefault.a);

            SDL_GPUTextureCreateInfo lightTargetCI = {};
            lightTargetCI.type = SDL_GPU_TEXTURETYPE_2D;
            lightTargetCI.format = RenderFormat;
            lightTargetCI.usage = SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER;
            lightTargetCI.width = conf->render_width;
            lightTargetCI.height = conf->render_height;
            lightTargetCI.layer_count_or_depth = 1;
            lightTargetCI.num_levels = 1;
            lightTargetCI.sample_count = SDL_GPU_SAMPLECOUNT_1;
            light_target = SDL_CreateGPUTexture(render->device, &lightTargetCI);
            if (!light_target)
            {
                log_error("Couldn't create light target: %s", SDL_GetError());
                return false;
            }

            SDL_DestroyProperties(lightTargetProperties);
        }

        // configure correctly
        render->mesh_upload.info.predefined_buffers = true;
        render->mesh_instance_upload.info.predefined_buffers = true;
        render->mesh_instance_frame.info.predefined_buffers = true;
        render->mesh_instance_frame.info.to_per_frame = true;

        render->clear_color = ClearColorDefault;
        render->light_clear_color = LightClearColorDefault;

        render->sample_count = conf->sample_count;

        render->render_size = { conf->render_width, conf->render_height };
        render->graphics_default = render->graphics.add(GraphicsPipeline(pipeline_parameters, pipeline, true, true));
        render->graphics_texture = render->graphics.add(GraphicsPipeline(pipeline_parameters, pipeline_texture, true, true));
        render->graphics_instance = render->graphics.add(GraphicsPipeline(pipeline_parameters_instance, pipeline_instance, true, true));
        render->graphics_instance_texture = render->graphics.add(GraphicsPipeline(pipeline_parameters_instance, pipeline_instance_texture, true, true));
        render->graphics_light = render->graphics.add(GraphicsPipeline(pipeline_parameters_light, pipeline_light, true, true));
        render->graphics_composition = render->graphics.add(GraphicsPipeline(pipeline_parameters_composition, pipeline_composition, true, false));
        render->vertex_buffer = render->buffers.add(GPUBuffer(vertex_buffer, GPUBufferVertex, InitVertexBufferSize, false));
        render->index_buffer = render->buffers.add(GPUBuffer(index_buffer, GPUBufferIndex, InitIndexBufferSize, false));
        render->vertex_buffer_frame = render->buffers.add(GPUBuffer(vertex_frame, GPUBufferVertex, InitVertexBufferSize, true));
        render->index_buffer_frame = render->buffers.add(GPUBuffer(index_frame, GPUBufferIndex, InitIndexBufferSize, true));
        render->vertex_instance_buffer = render->buffers.add(GPUBuffer(vertex_instance_buffer, GPUBufferVertex, InitVertexBufferSize, false));
        render->index_instance_buffer = render->buffers.add(GPUBuffer(index_instance_buffer, GPUBufferIndex, InitIndexBufferSize, false));
        render->vertex_instance_frame = render->buffers.add(GPUBuffer(vertex_instance_frame, GPUBufferVertex, InitVertexBufferSize, true));
        render->index_instance_frame = render->buffers.add(GPUBuffer(index_instance_frame, GPUBufferIndex, InitIndexBufferSize, true));
        render->instance_buffer = render->buffers.add(GPUBuffer(instance_buffer, GPUBufferVertex, InitInstanceBufferSize, true));
        render->light_buffer = render->buffers.add(GPUBuffer(light_buffer, GPUBufferVertex, InitInstanceBufferSize, false));
        render->render_target = render_target;
        render->msaa_target = msaa_target;
        render->light_target = light_target;
        render->depth_target = depth_target;
        render->sampler = sampler;
        render->light_sampler = light_sampler;
        render->texture_transfer_buffer = { texture_transfer_buffer, transferInfo.size };
        render->vertex_transfer_buffer = { vertex_transfer_buffer, transferInfo.size };
        render->instance_transfer_buffer = { instance_transfer_buffer, transferInfo.size };
        render->instance_frame_transfer_buffer = { instance_frame_transfer_buffer, transferInfo.size };
        render->group_transfer_buffer = { group_transfer_buffer, transferInfo.size };
        render->light_transfer_buffer = { light_transfer_buffer, transferInfo.size };
        render->doLighting = conf->doLights;
        render->doShadows = conf->doShadows;

        int n_draw_layer = min(max(conf->num_draw_layers, 2), DRAW_LAYER_COUNT_MAX);
        for (int i = 0; i < n_draw_layer; i++)
        {
            int layer = render->push_draw_layer(window, &shaders);
            if (layer == -1) return false;
        }

        if (!render->upload_common_mesh_data())
        {
            log_error("Couldn't upload mesh data: %s", SDL_GetError());
            return false;
        }

        destroy_default_shaders(render->device, &shaders);

        return true;
    }

    void draw_user_pipelines(RenderContext& render, const DArray<GraphicsPipelineId>& graphics_pipelines)
    {
        ASSERT(render.frame.render_pass);

        for (auto graphics : graphics_pipelines)
        {
            GraphicsPipeline& pipeline = render.graphics.get(graphics);
            SDL_BindGPUGraphicsPipeline(render.frame.render_pass, pipeline.pipeline);
            for (DrawGroup& group : pipeline.groups)
            {
                if (group.used > 0)
                {
                    if (pipeline.parameters.input != InputInstance)
                    {
                        panic("Invalid vertex input type on graphics pipeline");
                    }

                    if (group.texture.is_valid())
                    {
                        draw_quads_texture(render, group, render.frame.render_pass);
                    }
                    else
                    {
                        BufferHandle vb = group.mesh.is_frame ? render.vertex_instance_frame : render.vertex_instance_buffer;
                        BufferHandle ib = group.mesh.is_frame ? render.index_instance_frame : render.index_instance_buffer;
                        draw_mesh_group(render, group, render.frame.render_pass, vb, ib, render.instance_buffer, sizeof(InstanceData));
                    }
                }
            }
        }
    }

    bool RenderContext::set_vertex_buffer(u32 vb)
    {
        if (!buffers.in_bounds(vb))
        {
            return false;
        }

        if (buffers.get_ref(vb).usage != GPUBufferVertex)
        {
            return false;
        }

        active_vertex_buffer = vb;

        return true;
    }

    bool RenderContext::set_index_buffer(u32 ib)
    {
        if (!buffers.in_bounds(ib))
        {
            return false;
        }

        if (buffers.get_ref(ib).usage != GPUBufferIndex)
        {
            return false;
        }

        active_index_buffer = ib;

        return true;
    }

    mat4 RenderContext::get_projection_matrix(int width, int height) const
    {
        float half_width = width/2;
        float half_height = height/2;
        return orthographic_projection_matrix(-half_width, half_width, -half_height, half_height, 0, 1);
    }

    void RenderContext::set_mvp(mat4* mat, DrawMatrixUsage usage, int width, int height)
    {
        if (width == 0)  width = render_size.x;
        if (height == 0) height = render_size.y;
        float half_width = width/2;
        float half_height = height/2;

        switch (usage)
        {
            case MatrixDontUse:
            {
                mat4 projection = get_projection_matrix(width, height);

                vec2 cpos = camera ? camera->position : vec2(0,0);
                vec2 cscale = camera ? vec2(camera->zoom, camera->zoom) : vec2(1,1);

                mat4 cameraMatrix = camera_matrix(cpos, cscale);
                mat4mul(&mvp, &projection, &cameraMatrix);

                SDL_PushGPUVertexUniformData(frame.command_buffer, 0, &mvp, sizeof(mat4));
                break;
            }
            case MatrixIsModel:
            {
                mat4 projection = get_projection_matrix(width, height);

                vec2 cpos = camera ? camera->position : vec2(0,0);
                vec2 cscale = camera ? vec2(camera->zoom, camera->zoom) : vec2(1,1);

                mat4 cameraMatrix = camera_matrix(cpos, cscale);
                mat4mul(&mvp, &cameraMatrix, mat);
                mat4mul(&mvp, &projection, &mvp);

                SDL_PushGPUVertexUniformData(frame.command_buffer, 0, &mvp, sizeof(mat4));
                break;
            }
            case MatrixIsMVP:
            {
                SDL_PushGPUVertexUniformData(frame.command_buffer, 0, mat, sizeof(mat4));
                break;
            }
        }
    }

    u32 RenderContext::allocate_gpu_buffer(GPUBufferUsage usage, u32 size, bool per_frame)
    {
        SDL_GPUBufferCreateInfo ci = {};
        ci.usage = SDL_GPUBufferUsageFlags(usage);
        ci.size = size;

        SDL_GPUBuffer* buffer = SDL_CreateGPUBuffer(device, &ci);

        if (!buffer)
        {
            return u32(-1);
        }

        return buffers.add(GPUBuffer(buffer, usage, size, per_frame));
    }

    bool RenderContext::upload_common_mesh_data()
    {
        mesh_ref.ensure_size(MeshCount);
        mesh_ref.mark_full();

        MeshInstanceData quad_mesh = {};
        MeshInstanceData circle_mesh = {};
        MeshInstanceData arrow_mesh = {};

        MeshReference mesh[MeshCount] = {};

        generate_quad_mesh(&quad_mesh, &mesh[MeshQuad]);
        generate_circle_mesh(&circle_mesh, &mesh[MeshCircle]);
        generate_arrow_mesh(&arrow_mesh, &mesh[MeshArrow]);

        size_t offset = 0;
        size_t vertex_offset = 0;
        size_t index_offset = 0;
        u8 *memory = (u8*) SDL_MapGPUTransferBuffer(device, instance_transfer_buffer.buffer, false);

        MeshInstanceData* mesh_data[] = {
            &quad_mesh,
            &circle_mesh,
            &arrow_mesh
        };

        static_assert(ARRAY_SIZE(mesh_data) == MeshCount);

        for (int i = 0; i < MeshCount; i++)
        {
            mesh[i].vertex_offset = vertex_offset;
            size_t size = mesh_data[i]->vertices.size() * sizeof(VertexInstance);
            memcpy(memory + offset, mesh_data[i]->vertices.data(), size);
            offset += size;
            vertex_offset += size;
        }

        for (int i = 0; i < MeshCount; i++)
        {
            mesh[i].index_offset = index_offset;
            size_t size = mesh_data[i]->indices.size() * sizeof(u16);
            memcpy(memory + offset, mesh_data[i]->indices.data(), size);
            offset += size;
            index_offset += size;
        }

        SDL_UnmapGPUTransferBuffer(device, instance_transfer_buffer.buffer);

        if (!get_command_buffer())
        {
            log_error("Couldn't get command buffer to upload common mesh data: %s", SDL_GetError());
            return false;
        }

        if (!start_copy_pass())
        {
            log_error("Couldn't start a copy pass to upload common mesh data: %s", SDL_GetError());
            return false;
        }

        {
            SDL_GPUTransferBufferLocation source = {};
            source.transfer_buffer = instance_transfer_buffer.buffer;
            source.offset = 0;

            SDL_GPUBufferRegion destination = {};
            destination.buffer = buffers[vertex_instance_buffer].buffer;
            destination.offset = 0;
            destination.size = vertex_offset;
            SDL_UploadToGPUBuffer(frame.copy_pass, &source, &destination, false);
            buffers[vertex_instance_buffer].used += vertex_offset;
        }

        {
            SDL_GPUTransferBufferLocation source = {};
            source.transfer_buffer = instance_transfer_buffer.buffer;
            source.offset = vertex_offset;

            SDL_GPUBufferRegion destination = {};
            destination.buffer = buffers[index_instance_buffer].buffer;
            destination.offset = 0;
            destination.size = index_offset;
            SDL_UploadToGPUBuffer(frame.copy_pass, &source, &destination, false);
            buffers[index_instance_buffer].used += index_offset;
        }

        end_copy_pass();
        submit_command_buffer();

        for (int i = 0; i < MeshCount; i++)
        {
            mesh_data[i]->vertices.reset();
            mesh_data[i]->indices.reset();

            mesh_ref[i] = mesh[i];
        }

        return true;
    }

    bool RenderContext::load_gpu_texture(const char* path, Texture& texture)
    {
        if (!(frame.command_buffer && frame.copy_pass))
        {
            return false;
        }

        SDL_Surface *surface = IMG_Load(path);
        if (!surface)
        {
            log_error("Couldn't load %s: %s", path, SDL_GetError());
            return false;
        }

        texture = create_texture_verbose(RenderFormat, TextureUsageSampler, surface->w, surface->h, texture.mip_levels, SampleCount1);
        if (!texture.is_valid())
        {
            log_error("Couldn't create a texture to load from a file");
            SDL_DestroySurface(surface);
            return false;
        }

        bool upload = upload_gpu_texture(surface, texture);
        SDL_DestroySurface(surface);
        return upload;
    }

    bool RenderContext::upload_gpu_texture(SDL_Surface *surface, Texture texture)
    {
        ASSERT(surface);

        GPUTexture& tex = textures.get(texture.index);

        // if we upload to the same texture multiple times in a frame
        // and the second texture is smaller than the first one it leads to a bug.
        int width = min(surface->w, tex.width);
        int height = min(surface->h, tex.height);

        SDL_GPUTransferBufferCreateInfo transferInfo = {};
        transferInfo.size = width * height * 4; // @Hardcode depends on RenderFormat
        transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
        SDL_GPUTransferBuffer* transfer = SDL_CreateGPUTransferBuffer(device, &transferInfo);
        if (!transfer)
        {
            log_error("Couldn't create a transfer buffer to upload a texture: %s", SDL_GetError());
            return false;
        }

        u8* dst = (u8*) SDL_MapGPUTransferBuffer(device, transfer, false);
        if (!dst)
        {
            log_error("Couldn't map a transfer buffer to upload a texture: %s", SDL_GetError());
            SDL_ReleaseGPUTransferBuffer(device, transfer);
            return false;
        }

        const u8* src = (u8*) surface->pixels;
        const int row_bytes = width * 4;
        if (row_bytes == surface->pitch)
        {
            std::memcpy(dst, src, row_bytes * height);
        }
        else
        {
            for (int y = 0; y < height; y++)
            {
                std::memcpy(dst + y * row_bytes, src + y * surface->pitch, row_bytes);
            }
        }
        SDL_UnmapGPUTransferBuffer(device, transfer);

        SDL_GPUTextureTransferInfo texture_transfer_info = {};
        SDL_GPUTextureRegion texture_region = {};
        texture_transfer_info.transfer_buffer = transfer;
        texture_region.texture = tex.texture;
        texture_region.w = width;
        texture_region.h = height;
        texture_region.d = 1;
        SDL_UploadToGPUTexture(frame.copy_pass, &texture_transfer_info, &texture_region, false);

        SDL_ReleaseGPUTransferBuffer(device, transfer);

        return true;
    }

    size_t RenderContext::calculate_resource_video_memory_usage() const
    {
        size_t sum = 0;

        for (auto& buffer : buffers)
        {
            sum += buffer.size;
        }

        size_t render_texture_size = SDL_CalculateGPUTextureFormatSize(RenderFormat, render_size.x, render_size.y, 1);
        size_t light_texture_size = SDL_CalculateGPUTextureFormatSize(RenderFormat, render_size.x, render_size.y, 1);
        size_t depth_texture_size = SDL_CalculateGPUTextureFormatSize(DepthFormat, render_size.x, render_size.y, 1);
        sum += render_texture_size;
        sum += light_texture_size;
        sum += depth_texture_size;

        for (auto& texture : textures)
        {
            sum += SDL_CalculateGPUTextureFormatSize(texture.format, texture.width, texture.height, 1);
        }

        return sum;
    }

    bool RenderContext::resize_transfer_buffer(TransferBuffer& buffer, u32 nsize)
    {
        if (buffer.size < nsize)
        {
            SDL_GPUTransferBufferCreateInfo transferInfo = {};
            transferInfo.usage = SDL_GPU_TRANSFERBUFFERUSAGE_UPLOAD;
            transferInfo.size = nsize;
            SDL_GPUTransferBuffer* tbuffer = SDL_CreateGPUTransferBuffer(device, &transferInfo);

            if (!tbuffer)
            {
                return false;
            }

            SDL_ReleaseGPUTransferBuffer(device, buffer.buffer);
            buffer.buffer = tbuffer;
            buffer.size = transferInfo.size;
        }

        return true;
    }

    bool RenderContext::resize_gpu_buffer(BufferHandle handle, u32 nsize)
    {
        GPUBuffer& buffer = buffers.get_ref(handle);

        if (buffer.size < nsize)
        {
            #ifdef GRAPHICS_DEBUG
            log_info("GPU Buffer Resize: %d", nsize);
            #endif // GRAPHICS_DEBUG

            if (buffer.per_frame)
            {
                SDL_GPUBufferCreateInfo ci = { buffer.usage, nsize };
                SDL_GPUBuffer *gbuffer = SDL_CreateGPUBuffer(device, &ci);
                if (!gbuffer)
                {
                    return false;
                }

                SDL_ReleaseGPUBuffer(device, buffer.buffer);
                buffer.buffer = gbuffer;
                buffer.size = ci.size;
                buffer.used = 0;
            }
            else
            {
                BufferResize resize = { handle, nsize };
                buffer_resize.add(resize);
            }
        }

        return true;
    }

    bool resize_gpu_buffers(RenderContext *render)
    {
        ASSERT(render->frame.copy_pass);

        for (auto resize : render->buffer_resize)
        {
            GPUBuffer& buffer = render->buffers.get_ref(resize.buffer);
            SDL_GPUBufferCreateInfo ci = {
                .usage = buffer.usage,
                .size = resize.new_size
            };

            SDL_GPUBuffer *new_buffer = SDL_CreateGPUBuffer(render->device, &ci);
            if (!new_buffer)
            {
                log_error("Couldn't create GPU buffer: %s", SDL_GetError());
                return false;
            }

            u32 used = std::min(buffer.used, resize.new_size);
            if (used > 0)
            {

                SDL_GPUBufferLocation src = {
                    buffer.buffer, 0
                };
                SDL_GPUBufferLocation dst = {
                    new_buffer, 0
                };
                SDL_CopyGPUBufferToBuffer(render->frame.copy_pass, &src, &dst, used, false);
            }

            SDL_ReleaseGPUBuffer(render->device, buffer.buffer);
            buffer.buffer = new_buffer;
            buffer.used = used;
            buffer.size = resize.new_size;
        }

        return true;
    }

    TransferData add_to_transfer_buffer_array(RenderContext* context, TransferBuffer& transfer_buffer, DArray<MeshData>& data)
    {
        return add_to_transfer_buffer(context, transfer_buffer, data.data(), data.size());
    }

    TransferData add_to_transfer_buffer(RenderContext* context, TransferBuffer& transfer_buffer, const MeshData *mesh, int num_mesh)
    {
        if (num_mesh == 0)
        {
            return TransferData();
        }

        int vcount = 0;
        int icount = 0;
        for (int i = 0; i < num_mesh; i++)
        {
            vcount += mesh[i].vertices.size();
            icount += mesh[i].indices.size();
        }

        size_t total = vcount * sizeof(Vertex) + icount * sizeof(u16);
        if (total > transfer_buffer.size)
        {
            return TransferData();
        }

        u8* memory = (u8*) SDL_MapGPUTransferBuffer(context->device, transfer_buffer.buffer, false);
        if (!memory)
        {
            return TransferData();
        }

        size_t offset = 0;

        DArray<MeshDataSize> meshes = DArray<MeshDataSize> (num_mesh);

        for (int i = 0; i < num_mesh; i++)
        {
            int vertex_count = mesh[i].vertices.size();
            int index_count = mesh[i].indices.size();

            size_t vertex_byte = vertex_count * sizeof(Vertex);
            size_t index_byte = index_count * sizeof(u16);
            memcpy(memory + offset, mesh[i].vertices.data(), vertex_byte);
            offset += vertex_byte;
            memcpy(memory + offset, mesh[i].indices.data(), index_byte);
            offset += index_byte;

            meshes.add(MeshDataSize(vertex_count, index_count));
        }

        SDL_UnmapGPUTransferBuffer(context->device, transfer_buffer.buffer);

        return TransferData(meshes);
    }

    bool copy_frame_instance_data(RenderContext& render)
    {
        InstanceData* memory = (InstanceData*) SDL_MapGPUTransferBuffer(render.device, render.group_transfer_buffer.buffer, false);
        if (!memory) return false;
        for (GraphicsPipeline& pipeline : render.graphics)
        {
            if (pipeline.frame_data)
            {
                for (DrawGroup& group : pipeline.groups)
                {
                    for (int i = group.offset; i < group.offset + group.used; i++)
                    {
                        memory[i] = render.instanceData[i];
                    }
                    /*
                    for (int i = group.offset + group.used; i < group.offset + group.capacity; i++)
                    {
                        memory[i] = {};
                    }
                    */
                }
            }
        }
        SDL_UnmapGPUTransferBuffer(render.device, render.group_transfer_buffer.buffer);

        return true;
    }

    void upload_frame_texture_data(RenderContext& render)
    {
        for (auto& upload : render.frameTexture)
        {
            if (!render.upload_gpu_texture(upload.src, upload.target))
            {
                log_error("Couldn't upload texture");
                render.destroy_texture(upload.target);  // @todo how does the user know this?
            }
            SDL_DestroySurface(upload.src);
            upload.src = nullptr;
        }
    }

    void upload_frame_instance_data(RenderContext& render)
    {
        if (render.instanceData.size() > 0)
        {
            SDL_GPUTransferBufferLocation source = {};
            SDL_GPUBufferRegion destination = {};

            source.transfer_buffer = render.group_transfer_buffer.buffer;
            source.offset = 0;

            destination.buffer = render.buffers[render.instance_buffer].buffer;
            destination.offset = 0;
            destination.size = render.instanceData.size() * sizeof(InstanceData);

            SDL_UploadToGPUBuffer(render.frame.copy_pass, &source, &destination, false);
        }
    }

    bool copy_frame_light_data(RenderContext& render)
    {
        if (render.lights.size() > 0)
        {
            PointLight* memory = (PointLight*) SDL_MapGPUTransferBuffer(render.device, render.light_transfer_buffer.buffer, false);
            if (!memory) return false;
            GraphicsPipeline& pipeline = render.graphics[render.graphics_light];

            u32 index = 0;
            for (auto& light : render.lights)
            {
                memory[index] = light;
                index += 1;
            }

            SDL_UnmapGPUTransferBuffer(render.device, render.light_transfer_buffer.buffer);
        }

        return true;
    }

    void upload_frame_light_data(RenderContext& render)
    {
        if (render.lights.size() > 0)
        {
            SDL_GPUTransferBufferLocation source = {};
            SDL_GPUBufferRegion destination = {};

            source.transfer_buffer = render.light_transfer_buffer.buffer;
            source.offset = 0;

            destination.buffer = render.buffers[render.light_buffer].buffer;
            destination.offset = 0;
            destination.size = render.lights.size() * sizeof(PointLight);

            SDL_UploadToGPUBuffer(render.frame.copy_pass, &source, &destination, false);
        }
    }

    bool copy_frame_mesh_data(RenderContext& render, MeshUpload& upload)
    {
        if (upload.payload.size() > 0)
        {
            u8 *buffer = (u8*) SDL_MapGPUTransferBuffer(render.device, render.vertex_transfer_buffer.buffer, false);
            if (!buffer) return false;
            size_t offset = 0;
            for (MeshData& data : upload.payload)
            {
                size_t vertex_size = data.vertices.size() * sizeof(Vertex);
                Vertex *vertices = (Vertex*) (buffer + offset);

                memcpy(vertices, data.vertices.data(), vertex_size);
                offset += vertex_size;
            }

            for (MeshData& data : upload.payload)
            {
                size_t index_size = data.indices.size() * sizeof(u16);
                u16 *indices = (u16*) (buffer + offset);

                memcpy(indices, data.indices.data(), index_size);
                offset += index_size;
            }

            SDL_UnmapGPUTransferBuffer(render.device, render.vertex_transfer_buffer.buffer);
        }

        return true;
    }

    void upload_frame_mesh_data(RenderContext& render, MeshUpload& upload)
    {
        if (upload.payload.size() > 0)
        {
            BufferHandle vb_handle = upload.info.predefined_buffers ?
                (upload.info.to_per_frame ? render.vertex_buffer_frame : render.vertex_buffer) :
                upload.info.vertex_buffer;
            BufferHandle ib_handle = upload.info.predefined_buffers ?
                (upload.info.to_per_frame ? render.index_buffer_frame : render.index_buffer) :
                upload.info.index_buffer;

            for (MeshData& mesh : upload.payload)
            {
                MeshReference reference = {};

                size_t vertex_byte = mesh.vertices.size() * sizeof(Vertex);
                size_t index_byte = mesh.indices.size() * sizeof(u16);

                SDL_GPUTransferBufferLocation vertex_source = {};
                SDL_GPUBufferRegion vertex_destination = {};

                vertex_source.transfer_buffer = render.vertex_transfer_buffer.buffer;
                vertex_source.offset = 0;

                GPUBuffer& vertex_buffer = render.buffers.get_ref(vb_handle);
                vertex_destination.buffer = vertex_buffer.buffer;
                vertex_destination.offset = vertex_buffer.used;
                vertex_destination.size = vertex_byte;

                SDL_GPUTransferBufferLocation index_source = {};
                SDL_GPUBufferRegion index_destination = {};

                index_source.transfer_buffer = render.vertex_transfer_buffer.buffer;
                index_source.offset = vertex_byte;

                GPUBuffer& index_buffer = render.buffers.get_ref(ib_handle);
                index_destination.buffer = index_buffer.buffer;
                index_destination.offset = index_buffer.used;
                index_destination.size = index_byte;

                SDL_UploadToGPUBuffer(render.frame.copy_pass, &vertex_source, &vertex_destination, false);
                SDL_UploadToGPUBuffer(render.frame.copy_pass, &index_source, &index_destination, false);

                vertex_buffer.used += vertex_byte;
                index_buffer.used += index_byte;

                reference.vertex_count = mesh.vertices.size();
                reference.index_count = mesh.indices.size();
                reference.vertex_offset = vertex_destination.offset;
                reference.index_offset = index_destination.offset;
                reference.vertex_buffer = render.vertex_buffer;
                reference.index_buffer = render.index_buffer;

                render.set_mesh(mesh.mesh, reference);

                mesh.vertices.reset();
                mesh.indices.reset();
            }

            upload.payload.reset();
        }
    }

    bool copy_frame_mesh_instance_data(RenderContext& render, MeshInstanceUpload& upload)
    {
        if (upload.payload.size() > 0)
        {
            TransferBuffer& transfer = upload.info.to_per_frame ? render.instance_frame_transfer_buffer : render.instance_transfer_buffer;
            u8 *buffer = (u8*) SDL_MapGPUTransferBuffer(render.device, transfer.buffer, false);
            if (!buffer) return false;

            size_t offset = 0;
            for (MeshInstanceData& data : upload.payload)
            {
                size_t vertex_size = data.vertices.size() * sizeof(VertexInstance);
                VertexInstance *vertices = (VertexInstance*) (buffer + offset);

                memcpy(vertices, data.vertices.data(), vertex_size);

                offset += vertex_size;
            }

            for (MeshInstanceData& data : upload.payload)
            {
                size_t index_size = data.indices.size() * sizeof(u16);
                u16 *indices = (u16*) (buffer + offset);

                memcpy(indices, data.indices.data(), index_size);

                offset += index_size;
            }

            SDL_UnmapGPUTransferBuffer(render.device, transfer.buffer);
        }

        return true;
    }

    void upload_frame_mesh_instance_data(RenderContext& render, MeshInstanceUpload& upload)
    {
        if (upload.payload.size() > 0)
        {
            BufferHandle vb_handle = upload.info.predefined_buffers ?
                (upload.info.to_per_frame ? render.vertex_instance_frame : render.vertex_instance_buffer) :
                upload.info.vertex_buffer;
            BufferHandle ib_handle = upload.info.predefined_buffers ?
                (upload.info.to_per_frame ? render.index_instance_frame : render.index_instance_buffer) :
                upload.info.index_buffer;

            TransferBuffer& transfer = upload.info.to_per_frame ? render.instance_frame_transfer_buffer : render.instance_transfer_buffer;

            for (auto& mesh : upload.payload)
            {
                MeshReference reference = {};

                size_t vertex_byte = mesh.vertices.size() * sizeof(VertexInstance);
                size_t index_byte = mesh.indices.size() * sizeof(u16);

                SDL_GPUTransferBufferLocation vertex_source = {};
                SDL_GPUBufferRegion vertex_destination = {};

                vertex_source.transfer_buffer = transfer.buffer;
                vertex_source.offset = 0;

                GPUBuffer& vertex_buffer = render.buffers.get_ref(vb_handle);
                vertex_destination.buffer = vertex_buffer.buffer;
                vertex_destination.offset = vertex_buffer.used;
                vertex_destination.size = vertex_byte;

                SDL_GPUTransferBufferLocation index_source = {};
                SDL_GPUBufferRegion index_destination = {};

                index_source.transfer_buffer = transfer.buffer;
                index_source.offset = vertex_byte;

                GPUBuffer& index_buffer = render.buffers.get_ref(ib_handle);
                index_destination.buffer = index_buffer.buffer;
                index_destination.offset = index_buffer.used;
                index_destination.size = index_byte;

                SDL_UploadToGPUBuffer(render.frame.copy_pass, &vertex_source, &vertex_destination, false);
                SDL_UploadToGPUBuffer(render.frame.copy_pass, &index_source, &index_destination, false);

                vertex_buffer.used += vertex_byte;
                index_buffer.used += index_byte;

                reference.vertex_count = mesh.vertices.size();
                reference.index_count = mesh.indices.size();
                reference.vertex_offset = vertex_destination.offset;
                reference.index_offset = index_destination.offset;
                reference.vertex_buffer = render.vertex_instance_buffer;
                reference.index_buffer = render.index_instance_buffer;

                render.set_mesh(mesh.mesh, reference);

                mesh.vertices.reset();
                mesh.indices.reset();
            }

            upload.reset();
        }
    }

    DArray<MeshReference> upload_mesh_data(RenderContext* context, TransferData& data)
    {
        return upload_mesh_data_buffers(context, data, context->buffers.get_ref(context->active_vertex_buffer), context->buffers.get_ref(context->active_index_buffer));
    }

    DArray<MeshReference> upload_mesh_data_buffers(RenderContext* context, TransferData& data, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer)
    {
        SDL_GPUCommandBuffer* command_buffer = context->frame.command_buffer;

        ASSERT(command_buffer);
        ASSERT(context->frame.copy_pass);

        DArray<MeshReference> refs = {};

        size_t transfer_offset = 0;

        for (auto mesh : data.meshes)
        {
            MeshReference reference = {};

            size_t vertex_byte = mesh.vertex_count * sizeof(Vertex);
            size_t index_byte = mesh.index_count * sizeof(u16);

            SDL_GPUTransferBufferLocation source;
            source.transfer_buffer = context->instance_transfer_buffer.buffer;
            source.offset = transfer_offset;

            SDL_GPUBufferRegion destination;
            destination.buffer = vertex_buffer.buffer;
            destination.offset = vertex_buffer.used;
            destination.size = vertex_byte;
            SDL_UploadToGPUBuffer(context->frame.copy_pass, &source, &destination, false);

            reference.vertex_offset = vertex_buffer.used;
            vertex_buffer.used += vertex_byte;
            transfer_offset += vertex_byte;

            source.offset = transfer_offset;

            destination.buffer = index_buffer.buffer;
            destination.offset = index_buffer.used;
            destination.size = index_byte;
            SDL_UploadToGPUBuffer(context->frame.copy_pass, &source, &destination, false);

            reference.index_offset = index_buffer.used;
            index_buffer.used += index_byte;
            transfer_offset += index_byte;

            reference.vertex_count = mesh.vertex_count;
            reference.index_count = mesh.index_count;

            reference.vertex_buffer = context->active_vertex_buffer;
            reference.index_buffer = context->active_index_buffer;

            refs.add(reference);
        }

        data.meshes.reset();

        return refs;
    }

    bool RenderContext::defragment_mesh_data()
    {
        ASSERT(frame.copy_pass);

        u32 live_vertices = 0;
        u32 live_indices = 0;
        for (auto& mesh : mesh_ref)
        {
            live_vertices += mesh.vertex_count;
            live_indices += mesh.index_count;
        }

        GPUBuffer& vbuffer = buffers.get_ref(vertex_instance_buffer);
        GPUBuffer& ibuffer = buffers.get_ref(index_instance_buffer);

        if (live_vertices == vbuffer.used && live_indices == ibuffer.used) return true;

        SDL_GPUBufferCreateInfo vertex_ci = { .usage = SDL_GPU_BUFFERUSAGE_VERTEX, .size = vbuffer.size };
        SDL_GPUBufferCreateInfo index_ci = { .usage = SDL_GPU_BUFFERUSAGE_INDEX, .size = ibuffer.size };
        SDL_GPUBuffer *new_vb = SDL_CreateGPUBuffer(this->device, &vertex_ci);
        SDL_GPUBuffer *new_ib = SDL_CreateGPUBuffer(this->device, &index_ci);
        if (!(new_vb || new_ib))
        {
            if (new_vb) SDL_ReleaseGPUBuffer(this->device, new_vb);
            if (new_ib) SDL_ReleaseGPUBuffer(this->device, new_ib);
            return false;
        }

        u32 vertex_cursor = 0;
        u32 index_cursor = 0;
        for (auto& mesh : mesh_ref)
        {
            SDL_GPUBufferLocation vertex_source = { vbuffer.buffer, mesh.vertex_offset };
            SDL_GPUBufferLocation vertex_destination = { new_vb, vertex_cursor };
            SDL_GPUBufferLocation index_source = { ibuffer.buffer, mesh.index_offset };
            SDL_GPUBufferLocation index_destination = { new_ib, index_cursor };

            int vsize = mesh.vertex_count * sizeof(VertexInstance);
            int isize = mesh.index_count * sizeof(u16);
            SDL_CopyGPUBufferToBuffer(frame.copy_pass, &vertex_source, &vertex_destination, vsize, false);
            SDL_CopyGPUBufferToBuffer(frame.copy_pass, &index_source, &index_destination, isize, false);

            mesh.vertex_offset = vertex_cursor;
            mesh.index_offset = index_cursor;
            vertex_cursor += vsize;
            index_cursor += isize;
        }

        SDL_ReleaseGPUBuffer(this->device, vbuffer.buffer);
        SDL_ReleaseGPUBuffer(this->device, ibuffer.buffer);
        vbuffer.buffer = new_vb;
        vbuffer.used = vertex_cursor;
        ibuffer.buffer = new_ib;
        ibuffer.used = index_cursor;
        return true;
    }

    bool RenderContext::create_texture_from_surface(SDL_Surface* surface, Texture& texture)
    {
        TextureFormat format = SDL_GetGPUTextureFormatFromPixelFormat(surface->format);
        if (format == SDL_GPU_TEXTUREFORMAT_INVALID)
        {
            log_error("Trying to create a texture from a surface with unsupported format");
            return false;
        }

        if (!SDL_GPUTextureSupportsFormat(device, format, SDL_GPU_TEXTURETYPE_2D, SDL_GPU_TEXTUREUSAGE_SAMPLER))
        {
            log_error("Texture format isn't supported: %s", SDL_GetPixelFormatName(surface->format));
            return false;
        }

        texture = create_texture(format, surface->w, surface->h);
        if (!texture.is_valid())
        {
            log_error("Couldn't create texture to upload");
            return false;
        }

        return upload_surface_to_texture(surface, texture);
    }

    bool RenderContext::upload_surface_to_texture(SDL_Surface* surface, Texture& texture)
    {
        // panic on an invalid handle
        GPUTexture& tex = get_texture(texture);

        if (tex.width != surface->w || tex.height != surface->h)
        {
            GPUTexture replace = make_texture(tex.format, surface->w, surface->h);
            if (!replace.texture)
            {
                SDL_DestroySurface(surface);
                return false;
            }

            // it is important that we don't change the index of the handle
            // since we don't want to invalidate all the references in data structures refering to this texture
            Texture replace_handle = replace_texture(replace, texture);
            ASSERT(replace_handle.index == texture.index);
            texture = replace_handle;
        }

        int index = 0;
        bool repeat = false;
        for (int i = 0; i < frameTexture.size(); i++)
        {
            TextureUpload& upload = frameTexture[i];
            if (upload.target.index == texture.index)
            {
                SDL_DestroySurface(upload.src);
                index = i;
                repeat = true;
                break; // i guess we trust that there aren't any more duplicates
            }
        }

        TextureUpload upload;
        upload.target = texture;
        upload.src = surface;

        if (repeat)
        {
            frameTexture[index] = upload;
        }
        else
        {
            frameTexture.add(upload);
        }

        return true;
    }

    Texture RenderContext::create_texture(TextureFormat format, u32 width, u32 height)
    {
        return create_texture_verbose(format, TextureUsageSampler, width, height, 1, SampleCount1);
    }

    Texture RenderContext::create_texture_verbose(TextureFormat format, TextureUsage usage, u32 width, u32 height, int mip_levels, SampleCount sampleCount)
    {
        GPUTexture tex = make_texture_verbose(format, usage, width, height, mip_levels, sampleCount);
        return add_texture(tex);
    }

    GPUTexture RenderContext::make_texture(TextureFormat format, u32 width, u32 height)
    {
        return make_texture_verbose(format, TextureUsageSampler, width, height, 1, SampleCount1);
    }

    GPUTexture RenderContext::make_texture_verbose(TextureFormat format, TextureUsage usage, u32 width, u32 height, int mip_levels, SampleCount sampleCount)
    {
        SDL_GPUTextureCreateInfo ci = {};
        ci.type = SDL_GPU_TEXTURETYPE_2D;  // @hardcode
        ci.format = SDL_GPUTextureFormat(format);
        ci.usage = SDL_GPUTextureUsageFlags(usage);
        ci.width = width;
        ci.height = height;
        ci.layer_count_or_depth = 1;  // @hardcode
        ci.num_levels = mip_levels;
        ci.sample_count = SDL_GPUSampleCount(sampleCount);
        SDL_GPUTexture* sdl_texture = SDL_CreateGPUTexture(device, &ci);
        if (!sdl_texture)
        {
            // texture is null
            return GPUTexture();
        }
        return GPUTexture(sdl_texture, format, width, height, mip_levels);
    }

    Texture RenderContext::add_texture(GPUTexture& tex)
    {
        return Texture(textures.add(tex), tex.mip_levels);
    }

    Texture RenderContext::replace_texture(GPUTexture& tex, Texture old)
    {
        SDL_ReleaseGPUTexture(device, textures.get(old.index).texture);
        return Texture(textures.replace(old.index, tex), tex.mip_levels);
    }

    int RenderContext::push_draw_layer(SDL_Window *window, DefaultShaders *shaders)
    {
        if (num_draw_layers == DRAW_LAYER_COUNT_MAX)
        {
            return -1;
        }

        // @todo recreate all these when the swapchain format changes
        SDL_GPUTextureFormat swapchain_format = SDL_GetGPUSwapchainTextureFormat(this->device, window);

        int r = num_draw_layers;
        GraphicsPipelineParameters pipeline_parameters_instance_swapchain = get_default_graphics_pipeline_parameters();
        pipeline_parameters_instance_swapchain.input = InputInstance;
        pipeline_parameters_instance_swapchain.format = swapchain_format;

        SDL_GPUGraphicsPipeline* pipeline_instance_swapchain = create_gpu_graphics_pipeline(&pipeline_parameters_instance_swapchain, this, shaders->vertexInstance, shaders->fragment);
        if (!pipeline_instance_swapchain)
        {
            log_error("Failed to create graphics pipeline: %s", SDL_GetError());
            return -1;
        }

        SDL_GPUGraphicsPipeline* pipeline_instance_texture_swapchain = create_gpu_graphics_pipeline(&pipeline_parameters_instance_swapchain, this, shaders->vertexInstance, shaders->fragmentTexture);
        if (!pipeline_instance_texture_swapchain)
        {
            SDL_ReleaseGPUGraphicsPipeline(this->device, pipeline_instance_swapchain);
            log_error("Failed to create graphics pipeline: %s", SDL_GetError());
            return -1;
        }

        draw_layers[r].graphics_instance_swapchain = graphics.add(GraphicsPipeline(pipeline_parameters_instance_swapchain, pipeline_instance_swapchain, true, true));
        draw_layers[r].graphics_instance_texture_swapchain = graphics.add(GraphicsPipeline(pipeline_parameters_instance_swapchain, pipeline_instance_texture_swapchain, true, true));

        num_draw_layers += 1;

        return r;
    }

    void RenderContext::destroy_texture(Texture& handle)
    {
        if (handle.is_valid())
        {
            GPUTexture& texture = textures.get(handle.index);
            SDL_ReleaseGPUTexture(device, texture.texture);
            textures.remove(handle.index);
        }

        handle = TEXTURE_INVALID;
    }

    GPUTexture& RenderContext::get_texture(Texture handle) const
    {
        return textures.get(handle.index);
    }

    vec2 RenderContext::get_texture_size(Texture handle) const
    {
        GPUTexture& tex = get_texture(handle);
        return vec2(tex.width, tex.height);
    }

    DrawId RenderContext::make_instance_draw_group(MeshId mesh, int init_size)
    {
        return make_draw_group_mesh(mesh, graphics_instance, TEXTURE_INVALID, init_size);
    }

    DrawId RenderContext::make_texture_draw_group(MeshId mesh, Texture texture, int init_size)
    {
        return make_draw_group_mesh(mesh, graphics_instance_texture, texture, init_size);
    }

    DrawId RenderContext::make_unlit_draw_group(MeshId mesh, int init_size, int layer)
    {
        ASSERT(layer < num_draw_layers);
        return make_draw_group_mesh(mesh, draw_layers[layer].graphics_instance_swapchain, TEXTURE_INVALID, init_size);
    }

    DrawId RenderContext::make_unlit_texture_draw_group(MeshId mesh, Texture texture, int init_size, int layer)
    {
        ASSERT(layer < num_draw_layers);
        return make_draw_group_mesh(mesh, draw_layers[layer].graphics_instance_texture_swapchain, texture, init_size);
    }

    void RenderContext::set_mesh(MeshId id, MeshReference ref)
    {
        if (!id.is_valid()) panic("Trying to set invalid mesh id");

        if (id.is_frame) mesh_ref_frame[id.index] = ref;
        else             mesh_ref[id.index] = ref;
    }

    MeshReference RenderContext::get_mesh(MeshId id)
    {
        if (!id.is_valid()) return MeshReference::get_invalid();

        if (id.is_frame) return mesh_ref_frame[id.index];
        else             return mesh_ref[id.index];
    }

    void RenderContext::set_draw_group_texture(DrawId id, Texture texture)
    {
        DrawGroup& group = get_draw_group(id);
        group.texture = texture;
    }

    DrawId RenderContext::make_draw_group(GraphicsPipelineId id, Texture texture, int init_size)
    {
        return make_draw_group_mesh(MeshId(MeshQuad), id, texture, init_size);
    }

    DrawId RenderContext::make_draw_group_mesh(MeshId mesh, GraphicsPipelineId id, Texture texture, int init_size)
    {
        GraphicsPipeline& pipeline = graphics.get(id);
        DrawGroup group = {};
        group.texture = texture;
        group.mesh = mesh;
        group.offset = next_offset;
        group.capacity = init_size;
        group.used = 0;

        next_offset += group.capacity;

        u32 newsize = group.offset + init_size;

        size_t memory_req = newsize * sizeof(InstanceData);

        if (!resize_transfer_buffer(group_transfer_buffer, memory_req))
        {
            return DRAW_GROUPID_INVALID;
        }

        if (!resize_gpu_buffer(instance_buffer, memory_req))
        {
            return DRAW_GROUPID_INVALID;
        }

        this->instanceData.ensure_size(newsize);
        this->instanceData.mark_full();

        u32 groupIndex = pipeline.groups.add(group);

        return DrawId(id, groupIndex);
    }

    GraphicsPipelineId RenderContext::make_graphics_pipeline(GraphicsPipelineParameters& params, SDL_GPUShader* vertex, SDL_GPUShader* fragment)
    {
        SDL_GPUGraphicsPipeline* pipeline = create_gpu_graphics_pipeline(&params, this, vertex, fragment);
        if (!pipeline)
        {
            return GRAPHICS_PIPELINE_INVALID;
        }

        // @todo buffers
        GraphicsPipeline graphics_pipeline = GraphicsPipeline(params, pipeline, 0, 0, 0);

        return graphics.add(graphics_pipeline);
    }

    void RenderContext::remove_mesh(MeshId id)
    {
        if (id.is_frame)
        {
            // don't worry about it
        }
        else
        {
            mesh_ref.remove(id.index);
        }
    }

    MeshId RenderContext::make_mesh_upload(MeshInstanceUpload& upload, MeshInstanceData& data, bool per_frame)
    {
        // this data will be uploaded and this reference set in the copy pass this frame
        MeshReference reference = MeshReference::get_invalid();

        u32 vsize = data.vertices.size() * sizeof(VertexInstance);
        u32 isize = data.indices.size() * sizeof(u16);
        u32 vertex_needed = upload.info.vertex_size + vsize;
        u32 index_needed = upload.info.index_size + isize;
        u32 needed_size = vertex_needed + index_needed;

        log_info("%d %d %d", vertex_needed, index_needed, needed_size);

        BufferHandle vb = upload.info.get_vertex_buffer(this);
        BufferHandle ib = upload.info.get_index_buffer(this);

        TransferBuffer& staging = per_frame ? instance_frame_transfer_buffer : instance_transfer_buffer;
        if (!resize_transfer_buffer(staging, needed_size))
        {
            return MeshInvalid;
        }

        if (!resize_gpu_buffer(vb, vertex_needed))
        {
            return MeshInvalid;
        }

        if (!resize_gpu_buffer(ib, index_needed))
        {
            return MeshInvalid;
        }

        MeshId mesh = per_frame ? MeshId(mesh_ref_frame.add(reference), per_frame) : MeshId(mesh_ref.add(reference), per_frame);

        data.mesh = mesh;
        DArray<VertexInstance> verts (data.vertices.size());
        DArray<u16> indices (data.indices.size());
        for (VertexInstance v : data.vertices) verts.add(v);
        for (u16 i : data.indices) indices.add(i);
        upload.payload.add(data);
        // manual move
        data.vertices.reset_fields();
        data.indices.reset_fields();

        upload.info.vertex_size += vsize;
        upload.info.index_size += isize;

        return mesh;
    }

    MeshId RenderContext::make_mesh(MeshInstanceData& mesh)
    {
        return make_mesh_upload(mesh_instance_upload, mesh, false);
    }

    MeshId RenderContext::make_mesh_frame(MeshInstanceData& mesh)
    {
        return make_mesh_upload(mesh_instance_frame, mesh, true);
    }

    bool add_point_light(RenderContext* render, const PointLight& light)
    {
        size_t memory_req = (render->lights.size() + 1) * sizeof(PointLight);
        if (!render->resize_transfer_buffer(render->light_transfer_buffer, memory_req))
        {
            return false;
        }

        if (!render->resize_gpu_buffer(render->light_buffer, memory_req))
        {
            return false;
        }

        render->lights.add(light);
        return true;
    }

    bool add_point_lights(RenderContext* render, PointLight *lights, int num_lights)
    {
        size_t memory_req = (render->lights.size() + num_lights) * sizeof(PointLight);
        if (!render->resize_transfer_buffer(render->light_transfer_buffer, memory_req))
        {
            return false;
        }

        if (!render->resize_gpu_buffer(render->light_buffer, memory_req))
        {
            return false;
        }

        render->lights.ensure_size(render->lights.size() + num_lights);
        for (int i = 0; i < num_lights; i++)
        {
            render->lights.add(lights[i]);
        }

        return true;
    }

    void queue_draw_mesh(RenderContext& render, MeshDraw& draw)
    {
        if (!draw.texture.is_valid())
        {
            render.frameMeshDraw.add(draw);
        }
        else
        {
            render.frameMeshDrawTex.add(draw);
        }
    }

    void queue_draw_group(RenderContext& render, InstanceData& data, DrawId groupId)
    {
        DrawGroup& group = render.get_draw_group(groupId);
        if (group.capacity < group.used + 1)
        {
            // next can never be the first so never 0 and it is actually useful as a sentinel for once
            if (group.next != 0)
            {
                queue_draw_group(render, data, DrawId(groupId.graphics, group.next));
            }
            else
            {
                DrawId next = render.make_draw_group_mesh(group.mesh, groupId.graphics, group.texture, group.capacity);
                render.get_draw_group(groupId).next = next.draw;
                queue_draw(render, render.get_draw_group(next), data);
            }
        }
        else
        {
            queue_draw(render, group, data);
        }
    }

    void queue_draw(RenderContext& render, DrawGroup& group, InstanceData& data)
    {
        if (group.capacity < group.used + 1)
        {
            panic("Trying to push to a full draw group");
        }

        render.instanceData[group.offset + group.used] = data;
        group.used += 1;

        render.instanceData.mark_full();
    }

    void draw(RenderContext& render, Draw d, DrawId groupId)
    {
        DrawGroup& group = render.get_draw_group(groupId);
        InstanceData data = get_instance_data(d, (group.flags & DrawGroupIgnorePPU) ? 1.0f : render.pixels_per_unit);
        queue_draw_group(render, data, groupId);
    }

    InstanceData get_instance_data(const Draw& d, float ppu)
    {
        InstanceData data = {};
        data.x = d.position.x * ppu;
        data.y = d.position.y * ppu;
        data.z = d.position.z;
        data.rotation = d.rotation;
        data.scale = pack_scale(d.scale * ppu);
        data.color = colorToHex(d.color);
        data.sourceOffset = pack_unorm16x2(d.sourceOffset);
        data.sourceScale = pack_unorm16x2(d.sourceScale);
        return data;
    }

    void draw_mesh(RenderContext& render, MeshDraw& draw)
    {
        render.set_mvp(draw.matrix, draw.matrix_usage);
        draw_mesh_buffers(render, draw, render.buffers.get_ref(draw.mesh.vertex_buffer), render.buffers.get_ref(draw.mesh.index_buffer));
    }

    void draw_mesh_buffers(RenderContext& render, MeshDraw& draw, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer)
    {
        ASSERT(render.frame.render_pass);

        SDL_GPUBufferBinding vertex_binding = {};
        SDL_GPUBufferBinding index_binding = {};

        vertex_binding.buffer = vertex_buffer.buffer;
        vertex_binding.offset = draw.mesh.vertex_offset;

        index_binding.buffer = index_buffer.buffer;
        index_binding.offset = draw.mesh.index_offset;

        SDL_BindGPUVertexBuffers(render.frame.render_pass, 0, &vertex_binding, 1);
        SDL_BindGPUIndexBuffer(render.frame.render_pass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);

        SDL_DrawGPUIndexedPrimitives(render.frame.render_pass, draw.mesh.index_count, 1, 0, 0, 0);
    }

    void draw_mesh_texture(RenderContext& render, MeshDraw& draw)
    {
        render.set_mvp(draw.matrix, draw.matrix_usage);
        draw_mesh_texture_buffers(render, draw, render.buffers.get_ref(draw.mesh.vertex_buffer), render.buffers.get_ref(draw.mesh.index_buffer));
    }

    void draw_mesh_texture_buffers(RenderContext& render, MeshDraw& draw, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer)
    {
        ASSERT(render.frame.render_pass);

        GPUTexture& texture = render.textures.get(draw.texture.index);

        SDL_GPUTextureSamplerBinding sampler_binding = {};
        sampler_binding.texture = texture.texture;
        sampler_binding.sampler = render.sampler;

        SDL_BindGPUFragmentStorageTextures(render.frame.render_pass, 0, &texture.texture, 1);
        SDL_BindGPUFragmentSamplers(render.frame.render_pass, 0, &sampler_binding, 1);

        SDL_GPUBufferBinding vertex_binding = {};
        SDL_GPUBufferBinding index_binding = {};

        vertex_binding.buffer = vertex_buffer.buffer;
        vertex_binding.offset = draw.mesh.vertex_offset;

        index_binding.buffer = index_buffer.buffer;
        index_binding.offset = draw.mesh.index_offset;

        SDL_BindGPUVertexBuffers(render.frame.render_pass, 0, &vertex_binding, 1);
        SDL_BindGPUIndexBuffer(render.frame.render_pass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);

        SDL_DrawGPUIndexedPrimitives(render.frame.render_pass, draw.mesh.index_count, 1, 0, 0, 0);
    }

    void draw_mesh_group(RenderContext& render, DrawGroup& group, SDL_GPURenderPass* pass, int vertex_buffer, int index_buffer, int instance_buffer, int instance_size)
    {
        ASSERT(pass);

        render.set_mvp(group.matrix, group.matrix_usage);

        SDL_GPUBufferBinding vertex_bindings[2] = {};
        SDL_GPUBufferBinding index_binding = {};

        // ASSERT_DEBUG(group.mesh.is_frame);
        MeshReference reference = render.get_mesh(group.mesh);

        vertex_bindings[0].buffer = render.buffers.get_ref(vertex_buffer).buffer;
        vertex_bindings[0].offset = reference.vertex_offset;

        vertex_bindings[1].buffer = render.buffers[instance_buffer].buffer;
        vertex_bindings[1].offset = group.offset * instance_size;

        index_binding.buffer = render.buffers.get_ref(index_buffer).buffer;
        index_binding.offset = reference.index_offset;

        SDL_BindGPUVertexBuffers(pass, 0, vertex_bindings, 2);
        SDL_BindGPUIndexBuffer(pass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);
        SDL_DrawGPUIndexedPrimitives(pass, reference.index_count, group.used, 0, 0, 0);
    }

    void draw_quads_texture(RenderContext& render, DrawGroup& group, SDL_GPURenderPass *pass)
    {
        ASSERT(pass);

        render.set_mvp(group.matrix, group.matrix_usage);

        GPUTexture& texture = render.textures.get(group.texture.index);

        SDL_GPUTextureSamplerBinding sampler_binding = {};
        sampler_binding.texture = texture.texture;
        sampler_binding.sampler = render.sampler;

        SDL_BindGPUFragmentStorageTextures(pass, 0, &texture.texture, 1);
        SDL_BindGPUFragmentSamplers(pass, 0, &sampler_binding, 1);

        SDL_GPUBufferBinding vertex_bindings[2] = {};
        SDL_GPUBufferBinding index_binding = {};

        BufferHandle vb = group.mesh.is_frame ? render.vertex_instance_frame : render.vertex_instance_buffer;
        BufferHandle ib = group.mesh.is_frame ? render.index_instance_frame : render.index_instance_buffer;

        vertex_bindings[0].buffer = render.buffers[vb].buffer;
        vertex_bindings[0].offset = 0;

        vertex_bindings[1].buffer = render.buffers[render.instance_buffer].buffer;
        vertex_bindings[1].offset = group.offset * sizeof(InstanceData);

        index_binding.buffer = render.buffers[ib].buffer;
        index_binding.offset = 0;

        // ASSERT_DEBUG(!group.mesh.is_frame);
        MeshReference reference = group.mesh.is_frame ? render.mesh_ref_frame[group.mesh.index] : render.mesh_ref[group.mesh.index];

        SDL_BindGPUVertexBuffers(pass, 0, vertex_bindings, 2);
        SDL_BindGPUIndexBuffer(pass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);
        SDL_DrawGPUIndexedPrimitives(pass, reference.index_count, group.used, reference.index_offset, reference.vertex_offset, 0);
    }

    // unused
    void draw_generic(RenderContext& render, GraphicsPipeline& pipeline)
    {
        ASSERT(render.frame.render_pass);

        for (DrawGroup& group : pipeline.groups)
        {
            render.set_mvp(group.matrix, group.matrix_usage);

            GPUTexture texture = render.textures.get(group.texture.index);

            SDL_GPUTextureSamplerBinding sampler_binding = {};
            sampler_binding.texture = texture.texture;
            sampler_binding.sampler = render.sampler;

            SDL_BindGPUFragmentStorageTextures(render.frame.render_pass, 0, &texture.texture, 1);
            SDL_BindGPUFragmentSamplers(render.frame.render_pass, 0, &sampler_binding, 1);

            SDL_GPUBufferBinding vertex_bindings[2] = {};
            SDL_GPUBufferBinding index_binding = {};

            if (pipeline.use_predefined_buffers)
            {
                vertex_bindings[0].buffer = render.buffers[render.vertex_instance_buffer].buffer;
                vertex_bindings[0].offset = 0;

                vertex_bindings[1].buffer = render.buffers[render.instance_buffer].buffer;
                vertex_bindings[1].offset = group.offset;

                index_binding.buffer = render.buffers[render.index_instance_buffer].buffer;
                index_binding.offset = 0;
            }
            else
            {
                vertex_bindings[0].buffer = render.buffers.get_ref(pipeline.vertex_buffer).buffer;
                vertex_bindings[0].offset = 0;

                vertex_bindings[1].buffer = render.buffers.get_ref(pipeline.instance_buffer).buffer;
                vertex_bindings[1].offset = group.offset;

                index_binding.buffer = render.buffers.get_ref(pipeline.index_buffer).buffer;
                index_binding.offset = 0;
            }

            ASSERT_DEBUG(!group.mesh.index);
            MeshReference reference = render.mesh_ref[group.mesh.index];

            SDL_BindGPUVertexBuffers(render.frame.render_pass, 0, vertex_bindings, 2);
            SDL_BindGPUIndexBuffer(render.frame.render_pass, &index_binding, SDL_GPU_INDEXELEMENTSIZE_16BIT);
            SDL_DrawGPUIndexedPrimitives(render.frame.render_pass, reference.index_count, group.used, reference.index_offset, reference.vertex_offset, 0);
        }
    }

    void RenderContext::set_viewport(Viewport viewport)
    {
        SDL_SetGPUViewport(frame.render_pass, &viewport);
    }

    SDL_Surface *convert_surface_to_render_format(SDL_Surface *surface)
    {
        SDL_PixelFormat pixel_format = SDL_GetPixelFormatFromGPUTextureFormat(RenderFormat);

        // ttf creates surfaces in an 8 bit indexed format
        // we need a format we can use for a gpu texture
        ASSERT(surface->format == SDL_PIXELFORMAT_INDEX8);

        SDL_Surface *converted = SDL_ConvertSurface(surface, pixel_format);
        SDL_DestroySurface(surface);

        if (!converted)
        {
            log_error("Couldn't convert rendered text to render pixel format: %s", SDL_GetError());
        }

        return converted;
    }

    SDL_Surface *render_text_surface_solid(String text, Font font, Color color)
    {
        SDL_Color sdl_color = { color.r, color.g, color.b, color.a };
        SDL_Surface *surface = TTF_RenderText_Solid(font.font, text.data, text.size, sdl_color);

        if (!surface)
        {
            log_error("Couldn't render text %s", SDL_GetError());
            return nullptr;
        }

        return convert_surface_to_render_format(surface);
    }

    SDL_Surface *render_text_surface_blended(String text, Font font, Color color)
    {
        SDL_Color sdl_color = { color.r, color.g, color.b, color.a };
        SDL_Surface *surface = TTF_RenderText_Blended(font.font, text.data, text.size, sdl_color);

        if (!surface)
        {
            log_error("Couldn't render text %s", SDL_GetError());
            return nullptr;
        }

        return convert_surface_to_render_format(surface);
    }

    SDL_Surface *render_text_surface(String text, Font font, Color color) {
        return render_text_surface_solid(text, font, color);
    }

    bool update_text_texture(RenderContext* render, Texture& texture, String text, Font font, Color color)
    {
        SDL_Surface *surface = render_text_surface(text, font, color);
        if (!surface)
        {
            return false;
        }

        return render->upload_surface_to_texture(surface, texture);
    }

    Texture render_text(RenderContext* render, String text, Font font, Color color) {
        SDL_Surface *surface = render_text_surface(text, font, color);
        if (!surface) return TEXTURE_INVALID;
        Texture texture = {};
        if (!render->create_texture_from_surface(surface, texture))
        {
            return TEXTURE_INVALID;
        }

        return texture;
    }

    Text create_text(RenderContext* render, String text, Font font, Color color)
    {
        Texture texture = render_text(render, text, font, color);
        if (!texture.is_valid()) return Text();
        return Text(texture, text, color);
    }

    bool RenderContext::set_shaders(GraphicsPipeline* gp, SDL_GPUShader* vertex, SDL_GPUShader* fragment)
    {
        SDL_GPUGraphicsPipeline *pipeline = create_gpu_graphics_pipeline(&gp->parameters, this, vertex, fragment);

        if (!pipeline)
        {
            return false;
        }

        if (gp->pipeline)
        {
            SDL_ReleaseGPUGraphicsPipeline(this->device, gp->pipeline);
        }

        gp->pipeline = pipeline;
        return true;
    }

    BufferHandle MeshUploadInfo::get_vertex_buffer(RenderContext *render)
    {
        return predefined_buffers ?
            (to_per_frame ? render->vertex_instance_frame : render->vertex_instance_buffer) :
            vertex_buffer;
    }

    BufferHandle MeshUploadInfo::get_index_buffer(RenderContext *render)
    {
        return predefined_buffers ?
            (to_per_frame ? render->index_instance_frame : render->index_instance_buffer) :
            index_buffer;
    }

    // unit quad
    void generate_quad_mesh(MeshInstanceData *data, MeshReference *reference)
    {
        data->vertices = DArray<VertexInstance> (4, true);
        data->indices = DArray<u16> (6, true);

        data->vertices[0] = VertexInstance(-0.5, -0.5, 0, 1);
        data->vertices[1] = VertexInstance(0.5, -0.5, 1, 1);
        data->vertices[2] = VertexInstance(-0.5, 0.5, 0, 0);
        data->vertices[3] = VertexInstance(0.5, 0.5, 1, 0);

        data->indices[0] = 0;
        data->indices[1] = 1;
        data->indices[2] = 3;
        data->indices[3] = 0;
        data->indices[4] = 3;
        data->indices[5] = 2;

        reference->vertex_count = data->vertices.size();
        reference->index_count = data->indices.size();
    }

    // circle with a unit diameter
    constexpr int N_CIRCLE_VERTICES = 32;
    void generate_circle_mesh(MeshInstanceData *data, MeshReference *reference)
    {
        data->vertices = DArray<VertexInstance> (N_CIRCLE_VERTICES + 1, true);
        data->indices = DArray<u16> (N_CIRCLE_VERTICES * 3, true);

        VertexInstance center = VertexInstance (0, 0, 0.5, 0.5);
        data->vertices[0] = center;

        // the angle between vertices and it's sin and cos
        const float angle = CONSTANT_TAU / float(N_CIRCLE_VERTICES);
        const float c = std::cos(angle);
        const float s = std::sin(angle);

        float xcomp = 1.0;
        float ycomp = 0.0;
        for (int i = 1; i <= N_CIRCLE_VERTICES; i++)
        {
            float px = center.x + xcomp * 0.5;
            float py = center.y + ycomp * 0.5;
            float u = (xcomp + 1.0f) * 0.5f;
            float v = (ycomp + 1.0f) * 0.5f;
            data->vertices[i] = VertexInstance(px, py, u, v);

            // rotate the vector
            float n_xcomp = xcomp * c - ycomp * s;
            float n_ycomp = xcomp * s + ycomp * c;
            xcomp = n_xcomp;
            ycomp = n_ycomp;
        }

        for (int i = 0; i < N_CIRCLE_VERTICES - 1; i++)
        {
            data->indices[i * 3 + 0] = 0;
            data->indices[i * 3 + 1] = i + 1;
            data->indices[i * 3 + 2] = i + 2;
        }

        data->indices[(N_CIRCLE_VERTICES - 1) * 3 + 0] = 0;
        data->indices[(N_CIRCLE_VERTICES - 1) * 3 + 1] = N_CIRCLE_VERTICES;
        data->indices[(N_CIRCLE_VERTICES - 1) * 3 + 2] = 1;

        reference->vertex_count = data->vertices.size();
        reference->index_count = data->indices.size();
    }

    void generate_arrow_mesh(MeshInstanceData *data, MeshReference *reference)
    {
        data->vertices = DArray<VertexInstance> (7);
        data->indices = DArray<u16> (9);

        data->vertices.add(VertexInstance(0,1, 0, 0));
        data->vertices.add(VertexInstance(-0.5, 0.8, 0, 0));
        data->vertices.add(VertexInstance(0.5, 0.8, 0, 0));
        data->vertices.add(VertexInstance(-0.25, 0.8, 0, 0));
        data->vertices.add(VertexInstance(0.25, 0.8, 0, 0));
        data->vertices.add(VertexInstance(-0.25, 0, 0, 0));
        data->vertices.add(VertexInstance(0.25, 0, 0, 0));

        data->indices.add(0);
        data->indices.add(1);
        data->indices.add(2);

        data->indices.add(3);
        data->indices.add(5);
        data->indices.add(4);

        data->indices.add(4);
        data->indices.add(5);
        data->indices.add(6);

        reference->vertex_count = data->vertices.size();
        reference->index_count = data->indices.size();
    }

    Draw make_draw_info(vec3 pos, vec2 scale)
    {
        return Draw(
            pos,
            0,
            scale,
            Colorf(1,1,1,1),
            vec2(0,0),
            vec2(1,1)
        );
    }

    Draw make_draw_info(vec3 pos, vec2 scale, Colorf color)
    {
        return Draw(
            pos,
            0,
            scale,
            color,
            vec2(0,0),
            vec2(1,1)
        );
    }

    Draw make_draw_info(vec3 pos, float rot, vec2 scale, Colorf color)
    {
        return Draw(
            pos,
            rot,
            scale,
            color,
            vec2(0,0),
            vec2(1,1)
        );
    }

    u16 pack_unorm16(float x, float range)
    {
        x = clamp(0, range, x);
        x /= range;
        u16 rx = u16(x * float(0xffff) + 0.5f);
        return rx;
    }

    float unpack_unorm16(u16 x, float range)
    {
        float rx = (float(x) / float(0xffff)) * range;
        return rx;
    }

    u32 pack_unorm16x2(vec2 v)
    {
        v.x = clamp(0, 1, v.x);
        v.y = clamp(0, 1, v.y);
        u32 rx = u32(v.x * float(0xFFFF) + 0.5f) & 0xffff;
        u32 ry = u32(v.y * float(0xFFFF) + 0.5f) << 16;

        return rx | ry;
    }

    vec2 unpack_unorm16x2(u32 v)
    {
        float x = float(v & 0xffff) / float(0xffff);
        float y = float(v >> 16) / float(0xffff);

        return vec2(x, y);
    }

    u32 pack_scale(vec2 v)
    {
        u32 x = pack_unorm16(v.x, MaxInstanceScale);
        u32 y = pack_unorm16(v.y, MaxInstanceScale);
        return x | (y << 16);
    }

    vec2 unpack_scale(u32 v)
    {
        float x = unpack_unorm16(v & 0xffff, MaxInstanceScale);
        float y = unpack_unorm16(v >> 16, MaxInstanceScale);
        return vec2(x, y);
    }

} // namespace
