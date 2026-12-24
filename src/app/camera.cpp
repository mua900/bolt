#include "camera.hpp"

namespace bolt
{

    Camera init_camera()
    {
        Camera camera = {};
        camera.position = { 0, 0 };
        camera.zoom = 1;
        camera.rotation = 0;

        return camera;
    }

    vec2 Camera::world_to_screen(vec2 p) const
    {
        p = (p - position).rotated(rotation);
        p *= zoom;
        return vec2(p.x, -p.y);
    }

    vec2 Camera::screen_to_world(vec2 p) const
    {
        auto q = vec2(p.x, -p.y);
        q /= zoom;
        q = q.rotated(-rotation) + position;
        return q;
    }

    vec2 get_screen_to_world(vec2 p, Camera cam, float ppu, ivec2 render_size)
    {
        p = cam.screen_to_world(p);
        p.x -= (float)(render_size.x / 2) / cam.zoom;
        p.y += (float)(render_size.y / 2) / cam.zoom;
        return p / ppu;
    }

} // namespace
