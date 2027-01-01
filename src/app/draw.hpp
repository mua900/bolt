#ifndef DRAW_HPP
#define DRAW_HPP

#include "draw_types.hpp"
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

    const int InitTransferBufferSize = 16 * 1024;
    const int InitVertexBufferSize = 1024;
    const int InitIndexBufferSize = 16 * 1024;
    const int InitInstanceBufferSize = 16 * 1024;

    const TextureFormat RenderFormat = SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM;
    const TextureFormat DepthFormat = SDL_GPU_TEXTUREFORMAT_D16_UNORM;

    static const auto DEBUG_COLOR = Colorf(0.6, 0.5, 0.4, 1.0);

    using Viewport = SDL_GPUViewport;

    // @todo implement
    // need to find a place to cram in this info into one of the per instance vertex formats or create a new fatter one
    enum Flip {
        FlipNone = SDL_FLIP_NONE,
        FlipHorizontal = SDL_FLIP_HORIZONTAL,
        FlipVertical = SDL_FLIP_VERTICAL,
        FlipHorizontalAndVertical = SDL_FLIP_HORIZONTAL_AND_VERTICAL,
    };

    enum DrawMatrixUsage
    {
        MatrixDontUse = 0, // only use view and projection matrices (default)
        MatrixIsModel = 1, // multiply with view and projection matrices to get mvp
        MatrixIsMVP   = 2, // override mvp
    };

    // @shader
    // something drawn with instancing can be this large at maximum
    // rarely should something need to be this big since the units are in pixels
    // it will be clamped to 65535
    // this has a resolution of 1 with this value and a resolution of value / 65535 in general
    const float MaxInstanceScale = float(0xffff);

    const int VBufferDescriptionCountVertex = 1;
    const int VBufferDescriptionCountInstance = 2;
    const int VBufferDescriptionCountLight = 2;
    const int VBufferDescriptionCountComposition = 1;
    const int VBufferDescriptionCountMax = max(max(VBufferDescriptionCountLight, max(VBufferDescriptionCountVertex, VBufferDescriptionCountInstance)), VBufferDescriptionCountComposition);

    const int InputAttributeCountVertex = 3;
    const int InputAttributeCountInstance = 8;
    const int InputAttributeCountLight = 6;
    const int InputAttributeCountComposition = 2;
    const int InputAttributeCountMax = max(max(InputAttributeCountLight, max(InputAttributeCountVertex, InputAttributeCountInstance)), InputAttributeCountComposition);

    struct Vertex {
        float x = 0;
        float y = 0;
        float uvx = 0;
        float uvy = 0;
        float r = 0;
        float g = 0;
        float b = 0;
        float a = 0;

        Vertex() {}
        Vertex(float x, float y, float uvx, float uvy, float r, float g, float b, float a)
            :
            x(x), y(y), uvx(uvx), uvy(uvy), r(r), g(g), b(b), a(a)
        {}
        Vertex(vec2 pos, vec2 uv, Colorf col)
            :
            x(pos.x), y(pos.y), uvx(uv.x), uvy(uv.y), r(col.r), g(col.g), b(col.b), a(col.a)
        {}

        vec2 position() const {
            return vec2(x, y);
        }

        vec2 uv() const {
            return vec2(uvx, uvy);
        }

        Colorf color() const {
            return Colorf(r, g, b, a);
        }
    };

    struct VertexInstance
    {
        float x = 0;
        float y = 0;
        float uvx = 0;
        float uvy = 0;

        VertexInstance() {}
        VertexInstance(float px, float py, float u, float v)
            :
            x(px), y(py), uvx(u), uvy(v)
        {}
    };

    struct InstanceData
    {
        float x = 0;
        float y = 0;
        float z = 0;

        float rotation = 0;

        u32 scale = 0;

        // rgba
        u32 color = 0;
        // uv = vertex_uv * source_scale + source_offset
        u32 sourceOffset = 0; // x, y
        u32 sourceScale = 0;  // x, y
    };

    // @todo other light sources
    struct PointLight
    {
        float x = 0;
        float y = 0;
        float z = 0;
        float radius = 0;
        float brightness = 0;
        u32 color = 0;
    };

    struct InstanceDraw
    {
        InstanceData data = {};
        Texture texture = {};

        InstanceDraw() {}
        InstanceDraw(InstanceData d, Texture t)
            :
            data(d),
            texture(t)
        {}
    };

    // you are a bad citizen if you store a per frame mesh id across frames
    struct MeshId
    {
        u16 index = 0;
        u16 is_frame = 0;

        MeshId() {}
        explicit MeshId(u16 idx) : index(idx) {}
        MeshId(u16 idx, u16 frame) : index(idx), is_frame(frame) {}

        bool is_valid() const { return index != 0xffff; }
        bool operator==(MeshId other) const { return index == other.index && is_frame == other.is_frame; }
        bool operator!=(MeshId other) const { return index != other.index || is_frame != other.is_frame; }
    };

    inline MeshId MeshInvalid = MeshId(0xffff);

    struct MeshData
    {
        MeshId mesh = MeshInvalid;
        DArray<Vertex> vertices;
        DArray<u16> indices;

        void reset()
        {
            mesh = MeshInvalid;
            vertices.reset();
            indices.reset();
        }
    };

    struct MeshInstanceData
    {
        MeshId mesh = MeshInvalid;
        DArray<VertexInstance> vertices = {};
        DArray<u16> indices = {};

        void reset()
        {
            mesh = MeshInvalid;
            vertices.reset();
            indices.reset();
        }
    };

    enum BuiltinMesh
    {
        MeshQuad = 0,
        MeshCircle,
        MeshArrow,
        MeshCount,
    };

    struct MeshReference
    {
        u32 vertex_count = 0;
        u32 index_count = 0;
        u32 vertex_offset = 0;
        u32 index_offset = 0;

        // what buffers are we using?
        u32 vertex_buffer = 0;
        u32 index_buffer = 0;

        static MeshReference get_invalid()
        {
            u32 m = u32(-1);
            return MeshReference{
                m,m,m,m,m,m
            };
        }
    };

    struct MeshDraw
    {
        MeshReference mesh = {};
        Texture texture = TEXTURE_INVALID;

        // you manage the lifetime of this
        mat4* matrix = {};
        DrawMatrixUsage matrix_usage = {};
    };

    struct MeshDataSize
    {
        int vertex_count = 0;
        int index_count = 0;

        MeshDataSize() {}
        MeshDataSize(int vc, int ic) : vertex_count(vc), index_count(ic) {}
    };

    enum DrawGroupFlags
    {
        DrawGroupIgnorePPU = BIT(0),
    };

    struct DrawGroup
    {
        Texture texture = {};
        MeshId mesh = {};
        int offset = 0;
        int capacity = 0;
        int used = 0;  // reset every frame

        // maybe think about a more complicated data structure if there are too many elements in the list
        // but the assumption is you would somewhat guess how much you need and write the limit according to that
        // so you probably shouldn't have more than 1 or 2 additional groups linked to the original
        u32 next = 0;
        u32 flags = 0;

        // you manage the lifetime of this
        mat4* matrix = {};
        DrawMatrixUsage matrix_usage = {};
    };

    struct Draw
    {
        vec3 position = {};
        float rotation = 0;
        vec2 scale = {}; // clamped to 0..MaxInstanceScale
        Colorf color = {};
        vec2 sourceOffset = {};
        vec2 sourceScale = {};
    };

    Draw make_draw_info(vec3 pos, vec2 scale);
    inline Draw make_draw_info(vec2 pos, vec2 scale) { return make_draw_info(pos.v3(0), scale); }
    Draw make_draw_info(vec3 pos, vec2 scale, Colorf color);
    inline Draw make_draw_info(vec2 pos, vec2 scale, Colorf color) { return make_draw_info(pos.v3(0), scale, color); }
    Draw make_draw_info(vec3 pos, float rot, vec2 scale, Colorf color);

    enum VertexInputType
    {
        InputVertex,      // Vertex
        InputInstance,    // VertexInstance + InstanceData
        InputLight,       // VertexInstance + PointLight
        InputComposition, // VertexInstance
    };

    enum DrawType
    {
        DrawGeometry = 0,
        DrawLight    = 1,
    };

    // @todo triangle strip etc.
    enum PrimitiveType
    {
        TriangleList = SDL_GPU_PRIMITIVETYPE_TRIANGLELIST,
        // @todo TriangleStrip = SDL_GPU_PRIMITIVETYPE_TRIANGLESTRIP,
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

    struct TransferData {
        DArray<MeshDataSize> meshes = {};

        TransferData() {}
        TransferData(DArray<MeshDataSize> meshInfo) : meshes(meshInfo) {}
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

    struct MeshUploadInfo
    {
        u32 vertex_size = 0;
        u32 index_size = 0;
        int vertex_buffer = 0;
        int index_buffer = 0;
        bool predefined_buffers = false; // if this is true vertex_buffer and index_buffer aren't used
        bool to_per_frame = false; // only relevant if predefined_buffers is true

        BufferHandle get_vertex_buffer(RenderContext *render);
        BufferHandle get_index_buffer(RenderContext *render);
    };

    struct MeshUpload
    {
        DArray<MeshData> payload = {};
        MeshUploadInfo info = {};
    };

    struct MeshInstanceUpload
    {
        DArray<MeshInstanceData> payload = {};
        MeshUploadInfo info = {};
    };

    enum GPUBufferUsage : u32 {
        GPUBufferVertex = SDL_GPU_BUFFERUSAGE_VERTEX,
        GPUBufferIndex = SDL_GPU_BUFFERUSAGE_INDEX,
    };

    struct GPUBuffer {
        SDL_GPUBuffer* buffer = nullptr;
        GPUBufferUsage usage = {};
        u32 size = 0;

        // these two aren't actually used that much currently
        u32 used = 0;
        bool per_frame = false; // does this hold per frame or persistent data

        GPUBuffer() {}
        GPUBuffer(SDL_GPUBuffer *buff, GPUBufferUsage p_usage, u32 p_size, bool is_per_frame)
            : buffer(buff), usage(p_usage), size(p_size), used(0), per_frame(is_per_frame)
        {}
    };

    struct TransferBuffer {
        SDL_GPUTransferBuffer* buffer = nullptr;
        u32 size = 0;
    };

    struct FrameContext {
        SDL_GPUCommandBuffer* command_buffer = nullptr;
        SDL_GPURenderPass* render_pass = nullptr;
        SDL_GPURenderPass* light_pass = nullptr;
        SDL_GPURenderPass* composition_pass = nullptr;
        SDL_GPURenderPass* unlit_pass = nullptr;
        SDL_GPUCopyPass* copy_pass = nullptr;
    };

    struct DefaultShaders
    {
        SDL_GPUShader* vertex = {};
        SDL_GPUShader* vertexInstance = {};
        SDL_GPUShader* fragment = {};
        SDL_GPUShader* fragmentTexture = {};
        SDL_GPUShader* vertexLight = {};
        SDL_GPUShader* fragmentLight = {};
        SDL_GPUShader* vertexComposition = {};
        SDL_GPUShader* fragmentComposition = {};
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

    enum ShaderStage {
        ShaderStageVertex = SDL_GPU_SHADERSTAGE_VERTEX,
        ShaderStageFragment = SDL_GPU_SHADERSTAGE_FRAGMENT,
    };

    struct Shader {
        SDL_GPUShader* shader = nullptr;
        ShaderStage stage = {};
        int numSamplers = 0;
        int numStorageTextures = 0;
        int numStorageBuffers = 0;
        int numUniformBuffers = 0;

        bool is_valid() const {
            return shader != nullptr;
        }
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

        void set_texture(RenderContext* render, Texture tex, int col, int row)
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

    GraphicsPipelineParameters get_default_graphics_pipeline_parameters();
    SDL_GPUGraphicsPipeline *create_gpu_graphics_pipeline(GraphicsPipelineParameters* parameters, RenderContext* render, SDL_GPUShader* vertex, SDL_GPUShader* fragment);

    bool initialize_render_context(RenderContext* render, SDL_Window* window, bool enableGpuDebug);
    bool init_gpu_renderer(RenderContext* render, RenderInitConfig* conf, SDL_Window* window);

    void render_present(RenderContext& context, SDL_Window* window);

    TransferData add_to_transfer_buffer_array(RenderContext& context, TransferBuffer& transfer_buffer, DArray<MeshData>& data);
    TransferData add_to_transfer_buffer(RenderContext& context, TransferBuffer& transfer_buffer, const MeshData *mesh, int num_mesh);

    // resets the input transfer data
    DArray<MeshReference> upload_mesh_data(RenderContext& context, TransferData& data);
    DArray<MeshReference> upload_mesh_data_buffers(RenderContext& context, TransferData& data, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer);

    bool add_point_light(RenderContext& render, PointLight& light);
    bool add_point_lights(RenderContext& render, PointLight *lights, int num_lights);

    void queue_draw(RenderContext& render, DrawGroup& group, InstanceData& data);

    // user functions
    void queue_draw_mesh(RenderContext& render, MeshDraw& draw);
    void queue_draw_group(RenderContext& render, InstanceData& data, DrawId groupId);

    // render text to a texture and return it
    Texture render_text(RenderContext& render, String text, Font font, Color color);
    // update the text string
    bool update_text_texture(RenderContext& render, Texture& texture, String text, Font font, Color color);
    // create a text object containing the texture string
    Text create_text(RenderContext& render, String text, Font font, Color color);

    // convenience
    void draw(RenderContext& render, Draw d, DrawId groupId);

    InstanceData get_instance_data(const Draw& d, float pixelsPerUnit);

    u16 pack_unorm16(float x, float range);
    float unpack_unorm16(u16 x, float range);

    u32 pack_unorm16x2(vec2 v);
    vec2 unpack_unorm16x2(u32 v);

    u32 pack_scale(vec2 v);
    vec2 unpack_scale(u32 v);

} // namespace

#endif // DRAW_HPP
