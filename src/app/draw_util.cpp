#include "draw_util.hpp"

namespace bolt
{

    DrawUtil draw_util = {};

    bool init_draw_util(RenderContext *render)
    {
        draw_util.quads = render->make_instance_draw_group(MeshQuad, 64);
        draw_util.circles = render->make_instance_draw_group(MeshCircle, 64);
        draw_util.arrows = render->make_instance_draw_group(MeshArrow, 64);

        draw_util.quads_sw = render->make_unlit_draw_group(MeshQuad, 64, 0);
        draw_util.circles_sw = render->make_unlit_draw_group(MeshCircle, 64, 0);
        draw_util.arrows_sw = render->make_unlit_draw_group(MeshArrow, 64, 0);

        return true;
    }

    void draw_quad(RenderContext *render, bolt::vec2 where, bolt::vec2 size, float rot, Colorf color)
    {
        draw_quad(render, vec3(where.x, where.y, 0), size, rot, color);
    }

    void draw_quad(RenderContext *render, bolt::vec3 where, bolt::vec2 size, float rotation, Colorf color)
    {
        Draw info = {
            where,
            rotation,
            vec2(size.x, size.y),
            color
        };

        draw(*render, info, draw_util.quads);
    }

    void draw_quad_sw(RenderContext *render, bolt::vec2 where, bolt::vec2 size, float rotation, Colorf color)
    {
        Draw info = {
            vec3(where.x, where.y, 0),
            rotation,
            vec2(size.x, size.y),
            color
        };

        draw(*render, info, draw_util.quads_sw);
    }

    void draw_circle(RenderContext *render, bolt::vec2 where, float radius, Colorf color)
    {
        Draw info = {
            vec3(where.x, where.y, 0),
            0,
            vec2(radius, radius),
            color
        };

        draw(*render, info, draw_util.circles);
    }

    void draw_line(RenderContext *render, vec2 start, vec2 end, float width, Colorf color)
    {
        vec2 diff = end - start;
        if (diff.x == 0 && diff.y == 0) return;
        float angle = std::atan2(diff.y, diff.x);
        Draw info = {
            vec3(start.x + diff.x / 2, start.y + diff.y / 2, 0),
            angle - (float)CONSTANT_HALF_PI,
            vec2(width, diff.magnitude()),
            color
        };

        draw(*render, info, draw_util.quads);
    }

    void draw_line_angle(RenderContext *render, vec2 start, float angle, float length, float width, Colorf color)
    {
    	vec2 end = { start.x + std::cos(angle) * length, start.y + std::sin(angle) * length };
    	vec2 diff = end - start;
    	if (diff.x == 0 && diff.y == 0) return;
        Draw info = {
            vec3(start.x + diff.x / 2, start.y + diff.y / 2, 0),
            angle,
            vec2(width, length),
            color
        };

        draw(*render, info, draw_util.quads);
    }

    void draw_arrow(RenderContext *render, bolt::vec2 start, bolt::vec2 end, float width, Colorf color)
    {
        vec2 diff = end - start;
        if (diff.x == 0 && diff.y == 0) return;
        float angle = std::atan2(diff.y, diff.x);
        Draw info = {
            vec3(start.x, start.y, 0),
            angle,
            vec2(width, diff.magnitude()),
            color
        };

        draw(*render, info, draw_util.arrows);
    }

    void draw_arrow_angle(RenderContext *render, bolt::vec2 start, float angle, float length, float width, Colorf color)
    {
        Draw info = {
            vec3(start.x, start.y, 0),
            angle,
            vec2(width, length),
            color
        };

        draw(*render, info, draw_util.arrows);
    }

    void draw_rectangle_outline(RenderContext* render, Rectangle rect, float width, Colorf color)
    {
        draw_line_angle(render, vec2(rect.x - rect.w / 2, rect.y - rect.h / 2), 0, rect.w, width, color);
        draw_line_angle(render, vec2(rect.x - rect.w / 2, rect.y + rect.h / 2), 0, rect.w, width, color);
        draw_line_angle(render, vec2(rect.x - rect.w / 2, rect.y - rect.h / 2), CONSTANT_HALF_PI, rect.h, width, color);
        draw_line_angle(render, vec2(rect.x + rect.w / 2, rect.y - rect.h / 2), CONSTANT_HALF_PI, rect.h, width, color);
    }

} // namespace
