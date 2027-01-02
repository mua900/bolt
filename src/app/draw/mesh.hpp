#ifndef BOLT_MESH_HPP
#define BOLT_MESH_HPP

#include "util/math_util.hpp"
#include "util/array.hpp"
#include "buffer.hpp"

namespace bolt
{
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
    const int VBufferDescriptionCountMax = bolt::max(bolt::max(VBufferDescriptionCountLight, bolt::max(VBufferDescriptionCountVertex, VBufferDescriptionCountInstance)), VBufferDescriptionCountComposition);

    const int InputAttributeCountVertex = 3;
    const int InputAttributeCountInstance = 8;
    const int InputAttributeCountLight = 6;
    const int InputAttributeCountComposition = 2;
    const int InputAttributeCountMax = bolt::max(bolt::max(InputAttributeCountLight, bolt::max(InputAttributeCountVertex, InputAttributeCountInstance)), InputAttributeCountComposition);

    enum VertexInputType
    {
        InputVertex,      // Vertex
        InputInstance,    // VertexInstance + InstanceData
        InputLight,       // VertexInstance + PointLight
        InputComposition, // VertexInstance
    };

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

        void reset()
        {
            payload.reset();
            info.vertex_size = 0;
            info.index_size = 0;
        }
    };

    struct MeshInstanceUpload
    {
        DArray<MeshInstanceData> payload = {};
        MeshUploadInfo info = {};

        void reset()
        {
            payload.reset();
            info.vertex_size = 0;
            info.index_size = 0;
        }
    };

    // resets the input transfer data
    DArray<MeshReference> upload_mesh_data(RenderContext* context, TransferData& data);
    DArray<MeshReference> upload_mesh_data_buffers(RenderContext* context, TransferData& data, GPUBuffer& vertex_buffer, GPUBuffer& index_buffer);

    TransferData add_to_transfer_buffer_array(RenderContext* context, TransferBuffer& transfer_buffer, DArray<MeshData>& data);
    TransferData add_to_transfer_buffer(RenderContext* context, TransferBuffer& transfer_buffer, const MeshData *mesh, int num_mesh);

    u16 pack_unorm16(float x, float range);
    float unpack_unorm16(u16 x, float range);

    u32 pack_unorm16x2(vec2 v);
    vec2 unpack_unorm16x2(u32 v);

    u32 pack_scale(vec2 v);
    vec2 unpack_scale(u32 v);

} // namespace

#endif // BOLT_MESH_HPP
