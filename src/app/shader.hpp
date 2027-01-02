#ifndef SHADER_HPP
#define SHADER_HPP

#include <SDL3/SDL_gpu.h>
#include "util/common.hpp"

namespace bolt {

    inline const char *ShaderEntryPoint = "shader_main";

    struct RenderContext;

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

    using ShaderLoadResult = u32;
    #define SHADER_LOAD_SUCCESS                 0
    #define SHADER_LOAD_FAIL                    BIT(0)
    #define SHADER_LOAD_INCOMPATIBLE_FORMAT     BIT(1)

    ShaderLoadResult loadShader(RenderContext& context, Shader& shader, const char* path);
    void unloadShader(RenderContext& context, Shader& shader);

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

    bool create_default_shaders(SDL_GPUDevice* device, DefaultShaders* shaders);
    void destroy_default_shaders(SDL_GPUDevice* device, DefaultShaders* shaders);
} // namespace

#endif // SHADER_HPP