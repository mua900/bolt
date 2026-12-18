#include "math_util.hpp"

namespace bolt
{

    float move_towards(float val, float target, float step)
    {
        float result = val;
        if (std::fabs(result - target) <= step)
        {
            return target;
        }

        result += (result - target < 0) ? step : -step;

        return result;
    }

    float remap(float x, float old_lower, float old_upper, float new_lower, float new_upper)
    {
        float ratio = (new_upper - new_lower) / (old_upper - old_lower);
        float lower = old_lower * ratio;
        x *= ratio;
        x += new_lower - lower;
        return x;
    }

    float Complex::magnitude() const
    {
        return sqrtf(real * real + imaginary * imaginary);
    }

    float Complex::winding() const
    {
        return atan2f(imaginary, real);
    }

    float snap_value(float val, float bound1, float bound2, float threshold)
    {
        if (fabsf(val - bound1) <= threshold) {
            val = bound1;
        }
        else if (fabsf(val - bound2) <= threshold) {
            val = bound2;
        }
        else if (fabsf(val - (bound1 + bound2) / 2) <= threshold) {
            val = (bound1 + bound2) / 2;
        }

        return val;
    }

    Color::Color(const Colorf& color) {
        float coef = 255.0;
        r = int(color.r * coef);
        g = int(color.g * coef);
        b = int(color.b * coef);
        a = int(color.a * coef);
    }

    Colorf::Colorf(const Color& color) {
        float coef = 1.0 / 255.0;
        r = (float)color.r * coef;
        g = (float)color.g * coef;
        b = (float)color.b * coef;
        a = (float)color.a * coef;
    }

    Colorf mixColors(Colorf a, Colorf b, float t)
    {
        return Colorf(
            bolt::lerp(a.r, b.r, t),
            bolt::lerp(a.g, b.g, t),
            bolt::lerp(a.b, b.b, t),
            bolt::lerp(a.a, b.a, t)
        );
    }

    Colorf hexToColor(u32 color)
    {
        Colorf result = {};

        u32 mask = 0xFF;
        result.r = float(color & mask) / 255;
        color >>= 8;
        result.g = float(color & mask) / 255;
        color >>= 8;
        result.b = float(color & mask) / 255;
        color >>= 8;
        result.a = float(color & mask) / 255;

        return result;
    }

    u32 colorToHex(Colorf color)
    {
        u32 result = 0;
        result |= u32(color.r * 255) << 0;
        result |= u32(color.g * 255) << 8;
        result |= u32(color.b * 255) << 16;
        result |= u32(color.a * 255) << 24;
        return result;
    }

    vec2 lerp2(vec2 a, vec2 b, float t)
    {
        return vec2(bolt::lerp(a.x, b.x, t), bolt::lerp(a.y, b.y, t));
    }

    vec2 reflect2(vec2 incident, vec2 normal)
    {
        return incident - 2.0f * dot2(normal, incident) * normal;
    }

    vec2 get_direction_vector(float angle)
    {
        float c = cosf(angle);
        float s = sinf(angle);
        return vec2(c, s);
    }

    vec3 project(vec3 v, vec3 u)
    {
        return v * (dot3(v, u) / dot3(v, v));
    }

    vec3 get_barycentric_coordinates(vec2 p, vec2 v0, vec2 v1, vec2 v2)
    {
        vec2 edge0 = v1 - v0;
        vec2 edge1 = v2 - v0;

        // b = subtriangle_area / triangle_area
        // = (det(edge, difference) / 2) / (det(edge0, edge2) / 2)
        // = det(edge, difference) / det(edge0, edge2)

        float area = edge0.x * edge1.y - edge0.y * edge1.x;

        vec2 diff = p - v0;
        float b1 = (-edge1.x * diff.y + edge1.y * diff.x) / area;
        float b2 = (edge0.x * diff.y - edge0.y * diff.x) / area;
        return vec3(
            1.0f - b1 - b2,
            b1,
            b2
        );
    }


    mat4 identity_matrix()
    {
        return mat4{
            1, 0, 0, 0,
            0, 1, 0, 0,
            0, 0, 1, 0,
            0, 0, 0, 1
        };
    }

    vec3 mat3apply(mat3* mat, vec3 v)
    {
        return vec3(
            mat->m00 * v.x + mat->m01 * v.y + mat->m02 * v.z,
            mat->m10 * v.x + mat->m11 * v.y + mat->m12 * v.z,
            mat->m20 * v.x + mat->m21 * v.y + mat->m22 * v.z
        );
    }

    void mat3mul(mat3* dst, mat3* left, mat3* right)
    {
        mat3 result = {
            left->m00 * right->m00 + left->m01 * right->m10 + left->m02 * right->m20,
            left->m00 * right->m01 + left->m01 * right->m11 + left->m02 * right->m21,
            left->m00 * right->m02 + left->m01 * right->m12 + left->m02 * right->m22,

            left->m10 * right->m00 + left->m11 * right->m10 + left->m12 * right->m20,
            left->m10 * right->m01 + left->m11 * right->m11 + left->m12 * right->m21,
            left->m10 * right->m02 + left->m11 * right->m12 + left->m12 * right->m22,

            left->m20 * right->m00 + left->m21 * right->m10 + left->m22 * right->m20,
            left->m20 * right->m01 + left->m21 * right->m11 + left->m22 * right->m21,
            left->m20 * right->m02 + left->m21 * right->m12 + left->m22 * right->m22,
        };

        *dst = result;
    }

    void get_rotation_x(mat3* mat, float angle)
    {
        *mat = {
            1, 0,               0,
            0, std::cos(angle), std::sin(angle),
            0,-std::sin(angle), std::cos(angle),
        };
    }

    void get_rotation_y(mat3* mat, float angle)
    {
        *mat = {
            std::cos(angle), 0,-std::sin(angle),
            0,               1, 0,
            std::sin(angle), 0, std::cos(angle),
        };
    }

    void get_rotation_z(mat3* mat, float angle)
    {
        *mat = {
            std::cos(angle), std::sin(angle), 0,
            -std::sin(angle), std::cos(angle), 0,
            0,               0,               1,
        };
    }

    // @todo test
    void orthogonalize(mat3 *m)
    {
        vec3 u = { m->m00, m->m10, m->m20 };
        vec3 v = { m->m01, m->m11, m->m21 };
        vec3 w = { m->m02, m->m12, m->m22 };

        v -= project(u, v);
        w -= project(u, w);
        w -= project(v, w);

        m->m00 = u.x; m->m01 = u.y; m->m02 = u.z;
        m->m10 = v.x; m->m11 = v.y; m->m12 = v.z;
        m->m20 = w.x; m->m21 = w.y; m->m22 = w.z;
    }

    void mat4mul(mat4* dst, mat4* left, mat4* right)
    {
        mat4 result = {
            left->m00 * right->m00 + left->m01 * right->m10 + left->m02 * right->m20 + left->m03 * right->m30,
            left->m00 * right->m01 + left->m01 * right->m11 + left->m02 * right->m21 + left->m03 * right->m31,
            left->m00 * right->m02 + left->m01 * right->m12 + left->m02 * right->m22 + left->m03 * right->m32,
            left->m00 * right->m03 + left->m01 * right->m13 + left->m02 * right->m23 + left->m03 * right->m33,

            left->m10 * right->m00 + left->m11 * right->m10 + left->m12 * right->m20 + left->m13 * right->m30,
            left->m10 * right->m01 + left->m11 * right->m11 + left->m12 * right->m21 + left->m13 * right->m31,
            left->m10 * right->m02 + left->m11 * right->m12 + left->m12 * right->m22 + left->m13 * right->m32,
            left->m10 * right->m03 + left->m11 * right->m13 + left->m12 * right->m23 + left->m13 * right->m33,

            left->m20 * right->m00 + left->m21 * right->m10 + left->m22 * right->m20 + left->m23 * right->m30,
            left->m20 * right->m01 + left->m21 * right->m11 + left->m22 * right->m21 + left->m23 * right->m31,
            left->m20 * right->m02 + left->m21 * right->m12 + left->m22 * right->m22 + left->m23 * right->m32,
            left->m20 * right->m03 + left->m21 * right->m13 + left->m22 * right->m23 + left->m23 * right->m33,

            left->m30 * right->m00 + left->m31 * right->m10 + left->m32 * right->m20 + left->m33 * right->m30,
            left->m30 * right->m01 + left->m31 * right->m11 + left->m32 * right->m21 + left->m33 * right->m31,
            left->m30 * right->m02 + left->m31 * right->m12 + left->m32 * right->m22 + left->m33 * right->m32,
            left->m30 * right->m03 + left->m31 * right->m13 + left->m32 * right->m23 + left->m33 * right->m33,
        };

        *dst = result;
    }

    mat4 screen_projection_matrix(float width, float height)
    {
        return mat4 {
            2.0f / width,     0,             0,    0,
            0,                2.0f / height, 0,    0,
            0,                0,             1.0f, 0,
            0,                0,             0,    1.0f
        };
    }

    // https://learnwebgl.brown37.net/08_projections/projections_ortho.html
    mat4 orthographic_projection_matrix(float left, float right, float bottom, float top, float near, float far)
    {
        return mat4 {
            2.0f / (right - left),  0,                      0,                      -(right + left) / (right - left),
            0,                      2.0f / (top - bottom),  0,                      -(top + bottom) / (top - bottom),
            0,                      0,                      1.0f / (far - near),   -near / (far - near),
            0,                      0,                      0,                      1.0
        };
    }

    // https://learnwebgl.brown37.net/08_projections/projections_perspective.html
    mat4 frustum_matrix(float left, float right, float bottom, float top, float near, float far)
    {
        float diff_x = right - left;
        float diff_y = top - bottom;
        float diff_z = far - near;
        return mat4 {
            (2 * near) / diff_x, 0,                   0,                    -near * (right + left) / diff_x,
            0,                   (2 * near) / diff_y, 0,                    -near * (top + bottom) / diff_y,
            0,                   0,                  -(far + near) / diff_z, (2 * far * near) / (-diff_z),
            0,                   0,                  -1,                     0
        };
    }

    mat4 perspective_projection_matrix(float fovy, float aspect, float near, float far)
    {
        float top = near * std::tan(fovy/2);
        float bottom = -top;
        float right = top * aspect;
        float left = -right;

        return frustum_matrix(left, right, bottom, top, near, far);
    }


    mat4 camera_matrix(vec2 position, vec2 scale)
    {
        mat4 result = identity_matrix();
        mat4_scale(&result, vec3(scale.x, scale.y, 1));
        mat4_translate(&result, vec3(-position.x, -position.y, 0));
        return result;
    }

    mat4 mat4_get_translation_matrix(vec3 translation)
    {
        return mat4{
            1, 0, 0, translation.x,
            0, 1, 0, translation.y,
            0, 0, 1, translation.z,
            0, 0, 0, 1
        };
    }

    mat4 mat4_get_scale_matrix(vec3 scale)
    {
        return mat4{
            scale.x, 0, 0, 0,
            0, scale.y, 0, 0,
            0, 0, scale.z, 0,
            0, 0, 0, 1
        };
    }

    void mat4_translate(mat4 *mat, vec3 translation)
    {
        mat4 t = mat4_get_translation_matrix(translation);
        mat4mul(mat, mat, &t);
    }

    void mat4_scale(mat4* mat, vec3 scale)
    {
        mat4 s = mat4_get_scale_matrix(scale);
        mat4mul(mat, mat, &s);
    }

    void print_mat4(mat4* mat)
    {
        printf("%f %f %f %f\n", mat->m00, mat->m01, mat->m02, mat->m03);
        printf("%f %f %f %f\n", mat->m10, mat->m11, mat->m12, mat->m13);
        printf("%f %f %f %f\n", mat->m20, mat->m21, mat->m22, mat->m23);
        printf("%f %f %f %f\n", mat->m30, mat->m31, mat->m32, mat->m33);
    }

    float lerp(float a, float b, float t)
    {
        return a * (1.0f - t) + b * t;
    }

    float clamp(float a, float b, float x)
    {
        return (a > x) ? a : (b < x) ? b : x;
    }

    double clampd(double a, double b, double x)
    {
        return (a > x) ? a : (b < x) ? b : x;
    }

    float smoothstep(float a, float b, float x)
    {
        float t = bolt::clamp(0, 1, (x - a) / (b - a));
        return t * t * (3.0 - 2.0 * t);
    }

}  // namespace
