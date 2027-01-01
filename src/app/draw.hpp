#ifndef DRAW_HPP
#define DRAW_HPP

#include "draw/texture.hpp"
#include "draw/buffer.hpp"
#include "draw/mesh.hpp"
#include "draw/group.hpp"
#include "draw/pipeline.hpp"
#include "draw/light.hpp"
#include "draw/text_draw.hpp"
#include "shader.hpp"

#include "text.hpp"
#include "camera.hpp"
#include "shape.hpp"
#include "config.hpp"

#include "util/common.hpp"
#include "util/math_util.hpp"
#include "util/template.hpp"

namespace bolt
{

    // @todo
    // normal maps
    // shadows
    // user pipelines
    // user shaders
    // directional lights, area lights
    // option for dynamicaly resizing the render target

    struct RenderContext;

    struct RenderInitConfig
    {
        int render_width = 0;
        int render_height = 0;
        // this could be per draw group or move to graphics pipeline
        float pixels_per_unit = 0;
        SampleCount sample_count = SampleCount1;  // @todo dynamically changing msaa
        int num_draw_layers = 0; // number of layers to create at initialization (minimum 2, maximum DRAW_LAYER_COUNT_MAX)
        bool doLights = false;
        bool doShadows = false; // @todo not implemented
        // prefer the low power gpu on devices with multiple gpus, you can also call SDL_SetHint(SDL_HINT_RENDER_GPU_LOW_POWER, "1") before calling Application.initialize() to achive the same result
        bool low_power = true;
        bool gpuDebug = false;
    };

    // A note on coordinate space:
	// 0, 0 is at the center of the screen if camera is at 0, 0.
	// x is right, y is up, z points into the screen (left handed, y up)

    const Colorf ClearColorDefault = Colorf(0.5, 0.6, 0.8);
    const Colorf LightClearColorDefault = Colorf(0, 0, 0);

    const TextureFormat RenderFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    const TextureFormat DepthFormat = SDL_GPU_TEXTUREFORMAT_D16_UNORM;

    using Viewport = SDL_GPUViewport;

    // @todo implement
    // need to find a place to cram in this info into one of the per instance vertex formats or create a new fatter one
    enum Flip {
        FlipNone = SDL_FLIP_NONE,
        FlipHorizontal = SDL_FLIP_HORIZONTAL,
        FlipVertical = SDL_FLIP_VERTICAL,
        FlipHorizontalAndVertical = SDL_FLIP_HORIZONTAL_AND_VERTICAL,
    };

    struct FrameContext {
        SDL_GPUCommandBuffer* command_buffer = nullptr;
        SDL_GPURenderPass* render_pass = nullptr;
        SDL_GPURenderPass* light_pass = nullptr;
        SDL_GPURenderPass* composition_pass = nullptr;
        SDL_GPURenderPass* unlit_pass = nullptr;
        SDL_GPUCopyPass* copy_pass = nullptr;
    };

    #define DRAW_LAYER_COUNT_MAX 8

    struct RenderContext {
        ivec2 render_size = {};
        ivec2 window_size = {};

        // scale everything by this value
        // since we can only scale by this value for a float this is only multiplied when using Draw but not when directly using InstanceData
        float pixels_per_unit = 0;

        // sample count for render and depth targets
        SampleCount sample_count = {};

        // a view matrix is derived from this if this pointer is not null
    	const Camera* camera = {};

        Colorf clear_color = {};
        Colorf light_clear_color = {};  // there is little reason to change it to something else but it's here

        vec4 ambient_light = {};

        SDL_GPUDevice* device = nullptr;

        // projection matrix is orthographic projection from the render coordinates to the ndc
        // view matrix is calculated from the camera
        // you can set a model matrix for a draw command
        // or just overwrite the mvp
        // this just stores the result and the last pushed matrix
        mat4 mvp = {};

        DArray<GPUBuffer> buffers = {};
        int active_vertex_buffer = 0;
        int active_index_buffer = 0;

        SDL_GPUSampler* sampler = nullptr;
        SDL_GPUSampler* light_sampler = nullptr; // @todo we might not need this

        DArray<GraphicsPipelineId> graphics_render = {};
        DArray<GraphicsPipelineId> graphics_unlit = {};

        GraphicsPipelineId graphics_default = {};
        GraphicsPipelineId graphics_instance = {};
        GraphicsPipelineId graphics_texture = {};
        GraphicsPipelineId graphics_instance_texture = {};
        GraphicsPipelineId graphics_light = {};
        GraphicsPipelineId graphics_composition = {};

        struct DrawLayer
        {
            // @fix these break when you resize the window
            GraphicsPipelineId graphics_instance_swapchain = {};
            GraphicsPipelineId graphics_instance_texture_swapchain = {};
        };

        DrawLayer draw_layers[DRAW_LAYER_COUNT_MAX] = {};
        int num_draw_layers = 0;

        BucketList<GraphicsPipeline> graphics = {};

        BufferHandle vertex_buffer = {};
        BufferHandle index_buffer = {};
        BufferHandle vertex_buffer_frame = {};
        BufferHandle index_buffer_frame = {};
        BufferHandle vertex_instance_buffer = {};
        BufferHandle index_instance_buffer = {};
        BufferHandle vertex_instance_frame = {};
        BufferHandle index_instance_frame = {};
        BufferHandle instance_buffer = {};
        BufferHandle light_buffer = {};

        SDL_GPUTexture* render_target = nullptr;
        SDL_GPUTexture* light_target = nullptr;
        SDL_GPUTexture* depth_target = nullptr;
        SDL_GPUTexture* msaa_target = nullptr;

        // used for uploading Vertex data
        TransferBuffer vertex_transfer_buffer = {};
        // used for uploading VertexInstance data
        TransferBuffer instance_transfer_buffer = {};
        // used for uploading instance data
        TransferBuffer group_transfer_buffer = {};
        // used for uploading light data
        TransferBuffer light_transfer_buffer = {};
        // used for uploading texture data
        TransferBuffer texture_transfer_buffer = {};

        FrameContext frame = {};

        // the user can register meshes so that they can use them with draw groups and do instanced draw calls with them
        FreeArray<MeshReference> mesh_ref = {};
        DArray<MeshReference> mesh_ref_frame = {};

        // takes ownership of it
        // frees the data as it is done uploading it
        MeshUpload mesh_upload = {};
        MeshInstanceUpload mesh_instance_upload = {};
        MeshInstanceUpload mesh_instance_frame = {};

        // different graphics pipelines so seperate in memory
        DArray<MeshDraw> frameMeshDraw = {};
        DArray<MeshDraw> frameMeshDrawTex = {};

        DArray<TextureUpload> frameTexture = {};

        LinearBuffer<InstanceData> instanceData = {};
        u32 next_offset = 0; // the offset after the allocated space for draw groups

        BucketList<GPUTexture> textures = {};

        // @todo make this per frame
        DArray<PointLight> lights = {};

        bool doLighting = false;
        bool doShadows = false; // @todo

        // the sum of allocated buffers and textures
        size_t calculate_resource_video_memory_usage() const;

        bool resize_transfer_buffer(TransferBuffer& buffer, u32 nsize);
        bool resize_gpu_buffer(GPUBuffer& buffer, u32 nsize);

        bool gpu_inited() const
        {
            return device && render_target;
        }

        // @todo implement
        bool set_render_target_size(int width, int height);

        bool create_texture_from_surface(SDL_Surface *surface, Texture& texture);
        bool upload_surface_to_texture(SDL_Surface* surface, Texture& texture);
        Texture create_texture(TextureFormat format, u32 width, u32 height);
        Texture create_texture_verbose(TextureFormat format, TextureUsage usage, u32 width, u32 height, int mip_levels, SampleCount sampleCount);

        GPUTexture make_texture(TextureFormat format, u32 width, u32 height);
        GPUTexture make_texture_verbose(TextureFormat format, TextureUsage usage, u32 width, u32 height, int mip_levels, SampleCount sampleCount);
        Texture add_texture(GPUTexture& tex);
        Texture replace_texture(GPUTexture& tex, Texture old);

        int push_draw_layer(SDL_Window* window, DefaultShaders *shaders);

        // releases the texture and writes null to handle
        void destroy_texture(Texture& handle);
        bool load_gpu_texture(const char* path, Texture& texture);
        bool upload_gpu_texture(SDL_Surface *surface, Texture texture);

        GPUTexture& get_texture(Texture handle) const;
        vec2 get_texture_size(Texture handle) const;

        bool start_render_pass();
        void end_render_pass();

        bool start_copy_pass();
        void end_copy_pass();

        bool start_light_pass();
        void end_light_pass();

        bool start_composition_pass(SDL_GPUTexture* swapchain);
        void end_composition_pass();

        bool start_unlit_pass(SDL_GPUTexture* swapchain);
        void end_unlit_pass();

        u32 allocate_gpu_buffer(GPUBufferUsage usage, u32 size, bool per_frame);
        bool set_vertex_buffer(u32 buffer);
        bool set_index_buffer(u32 buffer);

        DrawId make_draw_group(GraphicsPipelineId id, Texture texture, int init_size);
        DrawId make_draw_group_mesh(MeshId mesh, GraphicsPipelineId id, Texture texture, int init_size);
        // -1 on fail
        GraphicsPipelineId make_graphics_pipeline(GraphicsPipelineParameters& params, SDL_GPUShader* vertex, SDL_GPUShader* fragment);
        void set_draw_group_texture(DrawId id, Texture texture);

        DrawId make_instance_draw_group(MeshId mesh, int init_size);
        DrawId make_texture_draw_group(MeshId mesh, Texture texture, int init_size);
        DrawId make_unlit_draw_group(MeshId mesh, int init_size, int layer);
        DrawId make_unlit_texture_draw_group(MeshId mesh, Texture texture, int init_size, int layer);

        void set_mesh(MeshId id, MeshReference ref)
        {
            if (!id.is_valid()) panic("Trying to set invalid mesh id");

            if (id.is_frame) mesh_ref_frame[id.index] = ref;
            else             mesh_ref[id.index] = ref;
        }

        MeshReference get_mesh(MeshId id)
        {
            if (!id.is_valid()) return MeshReference::get_invalid();

            if (id.is_frame) return mesh_ref_frame[id.index];
            else             return mesh_ref[id.index];
        }

        MeshId make_mesh(MeshInstanceData& mesh);
        void remove_mesh(MeshId id);
        MeshId make_mesh_frame(MeshInstanceData& mesh);
        MeshId make_mesh_upload(MeshInstanceUpload& upload, MeshInstanceData& mesh, bool per_frame);

        bool defragment_mesh_data();

        DrawGroup& get_draw_group(DrawId id) const;

        bool upload_common_mesh_data();

        bool get_command_buffer();
        void submit_command_buffer();
        SDL_GPUFence* submit_command_buffer_and_get_fence();
        void cancel_command_buffer();

        void wait_on_fence(SDL_GPUFence* fence);
        void release_fence(SDL_GPUFence* fence);

        void set_viewport(Viewport viewport);

        // recreates the pipeline
        bool set_shaders(GraphicsPipeline* gp, SDL_GPUShader* vertex, SDL_GPUShader* fragment);

        void copy_to_swapchain(SDL_GPUTexture *texture, SDL_GPUTexture* swapchain, u32 swapchain_width, u32 swapchain_height);

        mat4 get_projection_matrix(int width, int height) const;
        void set_mvp(mat4* mat, DrawMatrixUsage usage, int width = 0, int height = 0);
    };

    bool initialize_render_context(RenderContext* render, SDL_Window* window, bool enableGpuDebug);
    bool init_gpu_renderer(RenderContext* render, RenderInitConfig* conf, SDL_Window* window);

    void render_present(RenderContext* context, SDL_Window* window);

} // namespace

#endif // DRAW_HPP
