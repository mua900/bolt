#ifndef DRAW_UTIL_HPP
#define DRAW_UTIL_HPP

#include "draw.hpp"

namespace bolt
{

    struct DrawUtil
    {
        // solid colored shapes
        // @note you need your own draw groups if you want textures but if you don't and stick with predefined shapes, this is what library code itself uses and you can use it too.
        DrawId quads = {};
        DrawId circles = {};
        DrawId arrows = {};

        DrawId quads_sw = {};
        DrawId circles_sw = {};
        DrawId arrows_sw = {};
    };

    bool init_draw_util(RenderContext *render);

    void draw_rectangle_outline(RenderContext *render, Rectangle rect, float width, Colorf color);

    void draw_quad(RenderContext *render, bolt::vec2 where, bolt::vec2 size, float rotation, Colorf color);
    void draw_quad(RenderContext *render, bolt::vec3 where, bolt::vec2 size, float rotation, Colorf color);
    void draw_quad_sw(RenderContext *render, bolt::vec2 where, bolt::vec2 size, float rotation, Colorf color);
    void draw_circle(RenderContext *render, bolt::vec2 where, float radius, Colorf color);
    void draw_line(RenderContext *render, vec2 start, vec2 end, float width, Colorf color);
    void draw_line_angle(RenderContext *render, vec2 start, float angle, float length, float width, Colorf color);
    void draw_arrow(RenderContext *render, bolt::vec2 start, bolt::vec2 end, float width, Colorf color);
    void draw_arrow_angle(RenderContext *render, bolt::vec2 start, float angle, float length, float width, Colorf color);

} // namespace

#endif // DRAW_UTIL_HPP
