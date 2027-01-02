#ifndef BOLT_VECTOR_MATH_HPP
#define BOLT_VECTOR_MATH_HPP

namespace bolt
{
    struct PointTransform
    {
        bolt::vec2 p = {};
        bolt::vec2 q = {};

        PointTransform() {}
        constexpr PointTransform(bolt::vec2 pos, bolt::vec2 rot) : p(pos), q(rot) {}
    };

    inline constexpr PointTransform PointTransformIdentity = PointTransform({}, {1,0});
    bolt::vec2 transform(const PointTransform *pt, bolt::vec2 v);
    bolt::vec2 inverse_transform(const PointTransform *pt, bolt::vec2 v);

    struct Transform
    {
        bolt::vec2 position = {};
        bolt::vec2 scale = {};
        bolt::vec2 rotation = {};

        Transform() {}
        constexpr Transform(bolt::vec2 pos, bolt::vec2 sca, bolt::vec2 rot)
            : position(pos), scale(sca), rotation(rot)
        {}
    };

    bolt::vec2 get_local_point(const Transform *t, bolt::vec2 v);
    bolt::vec2 transform(const Transform *t, bolt::vec2 v);
    bolt::vec2 inverse_transform(const Transform *t, bolt::vec2 v);

    inline constexpr Transform TransformIdentity = Transform({}, {1,1}, {1,0});
    PointTransform chain_point_transforms(PointTransform parent, PointTransform child);
    Transform chain_transforms(Transform parent, Transform child);
    bolt::vec2 rotate_cosine_sine(bolt::vec2 cs, bolt::vec2 v);
    bolt::vec2 rotate_cs_around(bolt::vec2 cs, bolt::vec2 v, bolt::vec2 center_of_rotation);

    bool point_in_rectangle(Transform t, bolt::vec2 p);
    bool ray_intersect_box(Transform t, bolt::vec2 start, bolt::vec2 direction);
    bool line_intersect_box(Transform t, bolt::vec2 start, bolt::vec2 end);

} // namespace

#endif // BOLT_VECTOR_MATH_HPP