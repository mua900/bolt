#ifndef MATH_UTIL_HPP
#define MATH_UTIL_HPP

#include <cmath>
#include "common.hpp"

#define CONSTANT_HALF_PI          1.57079632679
#define CONSTANT_PI               3.14159265359
#define CONSTANT_ONE_AND_HALF_PI  4.71238898038
#define CONSTANT_E                2.71828182846
#define CONSTANT_TAU              6.28318530717

namespace bolt {

    float move_towards(float val, float target, float step);
    float snap_value(float val, float bound1, float bound2, float threshold);

    enum Direction {
        DirNone = 0,
        DirEast = 1,
        DirWest = 2,
        DirSouth = 4,
        DirNorth = 8,
        DirNorthEast = DirNorth | DirEast,
        DirNorthWest = DirNorth | DirWest,
        DirSouthEast = DirSouth | DirEast,
        DirSouthWest = DirSouth | DirWest,
    };

    constexpr bool direction_is_vertical(Direction dir) { return dir & DirNorth || dir & DirSouth; }
    constexpr bool direction_is_horizontal(Direction dir) { return dir & DirWest || dir & DirEast; }

    enum Axis {
        AXIS_X,
        AXIS_Y,
        AXIS_Z,
        AXIS_W,
    };

    struct vec3;
    struct vec4;

    struct ivec2 {
        int x = 0;
        int y = 0;

        ivec2() {}
        ivec2(int px, int py)
            : x(px), y(py)
        {}

        void operator+=(ivec2 o)
        {
            x += o.x;
            y += o.y;
        }

        void operator-=(ivec2 o)
        {
            x -= o.x;
            y -= o.y;
        }
    };

    inline ivec2 operator+(ivec2 l, ivec2 r)
    {
        return { l.x + r.x, l.y + r.y };
    }

    inline ivec2 operator-(ivec2 l, ivec2 r)
    {
        return { l.x - r.x, l.y - r.y };
    }

    inline ivec2 operator*(ivec2 v, int s)
    {
        return { v.x * s, v.y * s };
    }

    inline ivec2 operator/(ivec2 v, int s)
    {
        return { v.x / s, v.y / s };
    }

    struct vec2 {
        float x = 0, y = 0;
        vec2() {}
        vec2(float p_x, float p_y) : x(p_x), y(p_y) {}
        explicit vec2(float p) : x(p), y(p) {}

        vec3 v3(float z) const;
        vec4 v4(float z, float w) const;

        vec2 normalized() const
        {
            float mag = sqrt(x*x+y*y);
            return vec2(x/mag,y/mag);
        }

        float magnitude() const {
            return sqrtf(x * x + y * y);
        }

        vec2 rotated(float angle) const {
            float s = std::sin(angle);
            float c = std::cos(angle);
            return vec2(x * c - y * s, x * s + y * c);
        }

        void operator+=(const vec2 other)
        {
            x += other.x;
            y += other.y;
        }

        void operator-=(const vec2 other)
        {
            x -= other.x;
            y -= other.y;
        }

        void operator/=(float s)
        {
            x /= s;
            y /= s;
        }

        void operator*=(float s)
        {
            x *= s;
            y *= s;
        }
    };

    inline float dot2(vec2 a, vec2 b)
    {
        return a.x * b.x + a.y * b.y;
    }

    inline float distance2(vec2 a, vec2 b)
    {
        return vec2(a.x - b.x, a.y - b.y).magnitude();
    }

    inline vec2 operator-(const vec2 v)
    { return vec2(-v.x, -v.y); }

    inline vec2 operator+(const vec2 a, const vec2 b)
    {
        return vec2(a.x + b.x, a.y + b.y);
    }
    inline vec2 operator-(const vec2 a, const vec2 b)
    {
        return vec2(a.x - b.x, a.y - b.y);
    }
    inline vec2 operator*(vec2 v, float s)
    {
        return vec2(v.x * s, v.y * s);
    }
    inline vec2 operator*(float s, vec2 v)
    {
        return vec2(v.x * s, v.y * s);
    }
    inline vec2 operator/(vec2 v, float s)
    {
        return vec2(v.x / s, v.y / s);
    }
    inline vec2 operator*(vec2 a, vec2 b)
    {
        return vec2(a.x * b.x, a.y * b.y);
    }

    struct mat2
    {
        float m00 = 0;
        float m01 = 0;
        float m10 = 0;
        float m11 = 0;

        mat2()
        {}

        mat2(float x00, float x01, float x10, float x11)
            : m00(x00), m01(x01), m10(x10), m11(x11)
        {}

        float determinant()
        {
            return m00 * m11 - m01 * m10;
        }
    };

    vec2 lerp2(vec2 a, vec2 b, float t);
    vec2 reflect2(vec2 incident, vec2 normal);
    vec2 get_direction_vector(float angle);

    // counter clockwise
    float triangle_area(vec2 v0, vec2 v1, vec2 v2);

    struct vec3 {
        float x = 0;
        float y = 0;
        float z = 0;

        vec3() {}
        vec3(float p_x, float p_y, float p_z) : x(p_x), y(p_y), z(p_z) {}
        explicit vec3(float p) : x(p), y(p), z(p) {}

        vec2 xy() const { return vec2(x, y); }

        vec3 normalized() const
        {
            float mag = sqrt(x*x+y*y+z*z);
            return vec3(x/mag,y/mag,z/mag);
        }

        float magnitude() const {
            return sqrtf(x * x + y * y + z * z);
        }

        void operator+=(const vec3 other)
        {
            x += other.x;
            y += other.y;
            z += other.z;
        }

        void operator-=(const vec3 other)
        {
            x -= other.x;
            y -= other.y;
            z -= other.z;
        }

        void operator/=(float s)
        {
            x /= s;
            y /= s;
            z /= s;
        }

        void operator*=(float s)
        {
            x *= s;
            y *= s;
            z *= s;
        }
    };

    // project u onto v
    vec3 project(vec3 v, vec3 u);

    inline float dot3(vec3 a, vec3 b)
    {
        return a.x * b.x + a.y * b.y + a.z * b.z;
    }

    inline vec3 cross3(vec3 a, vec3 b)
    {
        return vec3(
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        );
    }

    inline vec3 operator-(const vec3 v)
    { return vec3(-v.x, -v.y, -v.z); }

    inline vec3 operator+(const vec3 a, const vec3 b)
    {
        return vec3(a.x + b.x, a.y + b.y, a.z + b.z);
    }
    inline vec3 operator-(const vec3 a, const vec3 b)
    {
        return vec3(a.x - b.x, a.y - b.y, a.z - b.z);
    }
    inline vec3 operator*(vec3 v, float s)
    {
        return vec3(v.x * s, v.y * s, v.z * s);
    }
    inline vec3 operator*(float s, vec3 v)
    {
        return vec3(v.x * s, v.y * s, v.z * s);
    }
    inline vec3 operator/(vec3 v, float s)
    {
        return vec3(v.x / s, v.y / s, v.z / s);
    }
    inline vec3 operator*(vec3 a, vec3 b)
    {
        return vec3(a.x * b.x, a.y * b.y, a.z * b.z);
    }

    struct mat3 {
        float m00, m01, m02 = {};
        float m10, m11, m12 = {};
        float m20, m21, m22 = {};
    };

    vec3 mat3apply(mat3* mat, vec3 v);
    void mat3mul(mat3* dst, mat3* left, mat3* right);

    void get_rotation_x(mat3* mat, float angle);
    void get_rotation_y(mat3* mat, float angle);
    void get_rotation_z(mat3* mat, float angle);

    mat3 orthogonalize(mat3 m);

    struct vec4
    {
        float x = 0;
        float y = 0;
        float z = 0;
        float w = 0;

        vec3 xyz() const { return vec3(x,y,z); }

        vec4() {}
        vec4(float px, float py, float pz, float pw) : x(px), y(py), z(pz), w(pw) {}
    };

    // row major
    // m[row][column]
    struct mat4 {
        float m00, m01, m02, m03 = {};
        float m10, m11, m12, m13 = {};
        float m20, m21, m22, m23 = {};
        float m30, m31, m32, m33 = {};
    };

    void mat4mul(mat4* dst, mat4* left, mat4* right);

    mat4 identity_matrix();
    mat4 screen_projection_matrix(float width, float height);
    mat4 orthographic_projection_matrix(float left, float right, float bottom, float top, float near, float far);
    mat4 perspective_projection_matrix(float fovy, float aspect, float near, float far);
    mat4 frustum_matrix(float left, float right, float bottom, float top, float near, float far); // perspective
    // @todo rotation
    mat4 camera_matrix(vec2 position, vec2 scale);

    mat4 mat4_get_translation_matrix(vec3 translation);
    mat4 mat4_get_scale_matrix(vec3 scale);

    void mat4_translate(mat4 *mat, vec3 translation);
    void mat4_scale(mat4* mat, vec3 scale);

    void get_rotation_x(mat4* mat, float angle);
    void get_rotation_y(mat4* mat, float angle);
    void get_rotation_z(mat4* mat, float angle);

    void print_mat4(mat4* mat);

    struct vec3d {
        double x = 0;
        double y = 0;
        double z = 0;

        vec3d() {}
        vec3d(double x, double y, double z)
            : x(x), y(y), z(z)
        {}
        vec3d(vec3 v)
            : x(v.x), y(v.y), z(v.z)
        {}
    };

    // get barycentric coordinates of the point p in the triangle with vertices v0, v1, v2
    // just applies the barycentric formula so if results can come out negative if the point p is outside the triangle
    vec3 get_barycentric_coordinates(vec2 p, vec2 v0, vec2 v1, vec2 v2);

    inline vec3 vec2::v3(float z) const { return vec3(x, y, z); }
    inline vec4 vec2::v4(float z, float w) const { return vec4(x,y,z,w); }

    // @todo quaternions

    inline float normalize_angle_radians_f(float x) {
        return std::fmod(x, CONSTANT_TAU);
    }

    inline float normalize_angle_degrees_f(float x) {
        return std::fmod(x, 360.0f);
    }

    inline double normalize_angle_radians(double x) {
        return std::fmod(x, CONSTANT_TAU);
    }

    inline double normalize_angle_degrees(double x) {
        return std::fmod(x, 360.0);
    }

    struct Colorf;

    struct Color {
        unsigned char r = 0;
        unsigned char g = 0;
        unsigned char b = 0;
        unsigned char a = 0;
        Color() {}
        constexpr Color(unsigned char r, unsigned char g, unsigned char b) : r(r), g(g), b(b), a(0xff) {}
        constexpr Color(unsigned char r, unsigned char g, unsigned char b, unsigned char a) : r(r), g(g), b(b), a(a) {}
        Color(const Colorf& color);  // implicit
    };

    struct Colorf {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 0.0f;
        Colorf() {}
        Colorf(float r, float g, float b) : r(r), g(g), b(b), a(1.0) {}
        Colorf(float r, float g, float b, float a) : r(r), g(g), b(b), a(a) {}
        Colorf(const Color& color);  // implicit
        explicit Colorf(Colorf col, float nalpha) : r(col.r), g(col.g), b(col.b), a(nalpha) {}
    };

    Colorf mixColors(Colorf a, Colorf b, float t);

    Colorf hexToColor(u32 color);
    u32 colorToHex(Colorf color);

    // simple custom complex number
    struct Complex {
    	float real = 0.0;
    	float imaginary = 0.0;

    	Complex() {}
        Complex(float r, float i) : real(r), imaginary(i) {}

        float magnitude() const;
        float winding() const;
    };

    // overloads for complex

    inline Complex operator+(const Complex lhs, const Complex rhs)
    {
    	return Complex(lhs.real + rhs.real, lhs.imaginary + rhs.imaginary);
    }

    inline Complex operator-(const Complex lhs, const Complex rhs)
    {
    	return Complex(lhs.real - rhs.real, lhs.imaginary - rhs.imaginary);
    }

    inline Complex operator*(const Complex lhs, const Complex rhs)
    {
    	return Complex(lhs.real * rhs.real - lhs.imaginary * rhs.imaginary, lhs.real * rhs.imaginary + lhs.imaginary * rhs.real);
    }

    #define COLOR_ARG(color) color.r,color.g,color.b,color.a

    constexpr float RADIAN_TO_DEGREE_F = 360.0f / CONSTANT_TAU;
    constexpr float DEGREE_TO_RADIAN_F = CONSTANT_TAU / 360.0f;
    constexpr double RADIAN_TO_DEGREE = 360.0 / CONSTANT_TAU;
    constexpr double DEGREE_TO_RADIAN = CONSTANT_TAU / 360.0;

    constexpr int max(int x, int y) { return x > y ? x : y; }
    constexpr int min(int x, int y) { return x > y ? y : x; }

    float lerp(float a, float b, float t);
    float clamp(float a, float b, float x);
    float smoothstep(float a, float b, float x);

    constexpr float radian_to_degree_f(float angle) { return angle * RADIAN_TO_DEGREE_F; }
    constexpr float degree_to_radian_f(float angle) { return angle * DEGREE_TO_RADIAN_F; }
    constexpr double radian_to_degree(double angle) { return angle * RADIAN_TO_DEGREE; }
    constexpr double degree_to_radian(double angle) { return angle * DEGREE_TO_RADIAN; }

    constexpr int ceil_of_ratio(int numerator, int denominator)
    {
        return (numerator + denominator - 1) / denominator;
    }

    float remap(float x, float old_lower, float old_upper, float new_lower, float new_upper);

}  // namespace

#endif // MATH_UTIL_HPP
