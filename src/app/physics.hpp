#ifndef BOLT_PHYSICS_HPP
#define BOLT_PHYSICS_HPP

#include "shape.hpp"
#include "vector_math.hpp"

namespace bolt
{
    #define PHYSICS_UPDATE_RATE 40
    #define PHYSICS_SUBSTEP_COUNT 4

    struct Force
    {
        bolt::vec2 force = {};
        bolt::vec2 offset = {};

        Force() {}
        Force(bolt::vec2 f, bolt::vec2 p)
            : force(f), offset(p)
        {}
    };

    // these should match box2d
    enum BodyType
    {
        BodyStatic    = 0,
        BodyKinematic = 1,
        BodyDynamic   = 2,
    };

    #define CATEGORY_ALL MAX_UNSIGNED_64_BIT

    struct BodyDef
    {
        BodyType type = {};
        PointTransform t = {};
        bolt::vec2 linear_velocity = {};
        float angular_velocity = 0;
        bool is_bullet = false;
    };

    // see: b2Filter
    struct Filter
    {
        u64 category = 0;
        u64 mask = 0;
        int groupIndex = 0;

        Filter(u64 c, u64 m) : category(c), mask(m) {}
        Filter(u64 c, u64 m, int index) : category(c), mask(m), groupIndex(index) {}
    };



    Direction aabb_overlap(Rectangle& rect1, Rectangle& rect2);
    bool point_in_rectangle(Rectangle& rect, vec2 p);
    bool point_in_rectangle_rotated(Rectangle& rect, float rot, vec2 p);
} // namespace

#endif // BOLT_PHYSICS_HPP