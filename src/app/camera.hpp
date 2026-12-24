#ifndef CAMERA_HPP
#define CAMERA_HPP

#include "util/common.hpp"
#include "util/math_util.hpp"

namespace bolt
{

    using CameraId = u32;

    struct Camera {
        vec2 position = {};
        float zoom = {};
        float rotation = 0;

        vec2 world_to_screen(vec2 p) const;
        vec2 screen_to_world(vec2 p) const;
    };

    // get a camera with identity transform
    Camera init_camera();

    // the methods on camera only do a part of the complete transform
    vec2 get_screen_to_world(vec2 p, Camera cam, float pixels_per_unit, ivec2 render_size);

} // namespace

#endif // CAMERA_HPP
