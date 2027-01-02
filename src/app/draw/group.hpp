#ifndef BOLT_GROUP_HPP
#define BOLT_GROUP_HPP

#include "mesh.hpp"

namespace bolt
{
    enum DrawMatrixUsage
    {
        MatrixDontUse = 0, // only use view and projection matrices (default)
        MatrixIsModel = 1, // multiply with view and projection matrices to get mvp
        MatrixIsMVP   = 2, // override mvp
    };

    struct MeshDraw
    {
        MeshReference mesh = {};
        Texture texture = TEXTURE_INVALID;

        // you manage the lifetime of this
        mat4* matrix = {};
        DrawMatrixUsage matrix_usage = {};
    };

    #define DRAWID_GRAPHICS_TOP -1
    struct DrawId
    {
        u32 graphics = 0;
        u32 draw = 0;

        DrawId() {}
        DrawId(u16 g, u16 d) : graphics(g), draw(d) {}

        bool is_valid() const
        {
            return draw != 0xffff;
        }
    };

    #define DRAW_GROUPID_INVALID    DrawId(0xffff, 0xffff)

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

    void queue_draw(RenderContext& render, DrawGroup& group, InstanceData& data);

    // user functions
    void queue_draw_mesh(RenderContext& render, MeshDraw& draw);
    void queue_draw_group(RenderContext& render, InstanceData& data, DrawId groupId);

    // convenience
    void draw(RenderContext& render, Draw d, DrawId groupId);

    InstanceData get_instance_data(const Draw& d, float pixelsPerUnit);

} // namespace

#endif // BOLT_GROUP_HPP