#include <math.h>
#include "vector.h"

Vec4 new_vec4(float x, float y, float z, float w) {
    return (Vec4){ x, y, z, w };
}

Vec2 new_vec2(float x, float y) {
    return (Vec2){ x, y };
}

Vec2 yx(const Vec2 v) {
    return (Vec2){ v.y, v.x };
}

Vec4 xyyx(const Vec2 v) {
    return (Vec4){ v.x, v.y, v.y, v.x };
}

Vec2 scalar_mul_vec2(const Vec2 v, float scalar) {
    return (Vec2){ v.x * scalar, v.y * scalar };
}

Vec2 scalar_div_vec2(const Vec2 v, float scalar) {
    return (Vec2){ v.x / scalar, v.y / scalar };
}

Vec2 scalar_add_vec2(const Vec2 v, float scalar) {
    return (Vec2){ v.x + scalar, v.y + scalar };
}

Vec2 sub_vec2(const Vec2 a, const Vec2 b) {
    return (Vec2){ a.x - b.x, a.y - b.y };
}

Vec2 add_vec2(const Vec2 a, const Vec2 b) {
    return (Vec2){ a.x + b.x, a.y + b.y };
}

Vec2 mul_vec2(const Vec2 a, const Vec2 b) {
    return (Vec2){ a.x * b.x, a.y * b.y };
}

Vec2 div_vec2(const Vec2 a, const Vec2 b) {
    return (Vec2){ a.x / b.x, a.y / b.y };
}

float dot(const Vec2 a, const Vec2 b) {
    return a.x * b.x + a.y * b.y;
}

Vec2 abs_vec2(const Vec2 v) {
    return (Vec2){ fabsf(v.x), fabsf(v.y) };
}

void scalar_add_ref_vec2(Vec2* vr, float scalar) {
    vr->x += scalar;
    vr->y += scalar;
}

void add_ref_vec2(Vec2* vr, const Vec2 v) {
    vr->x += v.x;
    vr->y += v.y;
}

Vec2 cos_vec2(const Vec2 v) {
    return (Vec2){ cosf(v.x), cosf(v.y) };
}

Vec4 sin_vec4(const Vec4 v) {
    return (Vec4){ sinf(v.x), sinf(v.y), sinf(v.z), sinf(v.w) };
}

Vec4 exp_vec4(const Vec4 v) {
    return (Vec4){ expf(v.x), expf(v.y), expf(v.z), expf(v.w) };
}

Vec4 tanh_vec4(const Vec4 v) {
    return (Vec4){ tanhf(v.x), tanhf(v.y), tanhf(v.z), tanhf(v.w) };
}

Vec4 scalar_add_vec4(const Vec4 v, float scalar) {
    return (Vec4){ v.x + scalar, v.y + scalar, v.z + scalar, v.w + scalar };
}

Vec4 scalar_sub_vec4(const Vec4 v, float scalar) {
    return (Vec4){ v.x - scalar, v.y - scalar, v.z - scalar, v.w - scalar };
}

Vec4 scalar_mul_vec4(const Vec4 v, float scalar) {
    return (Vec4){ v.x * scalar, v.y * scalar, v.z * scalar, v.w * scalar };
}

Vec4 add_vec4(const Vec4 a, const Vec4 b) {
    return (Vec4){ a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w };
}

Vec4 div_vec4(const Vec4 a, const Vec4 b) {
    return (Vec4){ a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w };
}

void add_ref_vec4(Vec4* vr, const Vec4 v) {
    vr->x += v.x;
    vr->y += v.y;
    vr->z += v.z;
    vr->w += v.w;
}