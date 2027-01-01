#ifndef BOLT_LIGHT_HPP
#define BOLT_LIGHT_HPP

#include "util/common.hpp"

namespace bolt
{
    struct RenderContext;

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

    bool add_point_light(RenderContext* render, const PointLight& light);
    bool add_point_lights(RenderContext* render, PointLight *lights, int num_lights);

} // namespace

#endif // BOLT_LIGHT_HPP