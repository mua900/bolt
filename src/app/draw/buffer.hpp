#ifndef BOLT_BUFFER_HPP
#define BOLT_BUFFER_HPP

#include <SDL3/SDL_gpu.h>
#include "util/array.hpp"

namespace bolt
{
    const int InitTransferBufferSize = 16 * 1024;
    const int InitVertexBufferSize = 1024;
    const int InitIndexBufferSize = 16 * 1024;
    const int InitInstanceBufferSize = 16 * 1024;

    struct RenderContext;

    struct MeshDataSize
    {
        int vertex_count = 0;
        int index_count = 0;

        MeshDataSize() {}
        MeshDataSize(int vc, int ic) : vertex_count(vc), index_count(ic) {}
    };

    struct TransferData {
        DArray<MeshDataSize> meshes = {};

        TransferData() {}
        TransferData(DArray<MeshDataSize> meshInfo) : meshes(meshInfo) {}
    };

    struct TransferBuffer {
        SDL_GPUTransferBuffer* buffer = nullptr;
        u32 size = 0;
    };

    enum GPUBufferUsage : u32 {
        GPUBufferVertex = SDL_GPU_BUFFERUSAGE_VERTEX,
        GPUBufferIndex = SDL_GPU_BUFFERUSAGE_INDEX,
    };

    using BufferHandle = u32;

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

    struct BufferResize {
        BufferHandle buffer = {};
        u32 new_size = {};
    };

} // namespace

#endif // BOLT_BUFFER_HPP
