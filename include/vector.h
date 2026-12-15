
typedef struct { float x, y; } Vec2;
typedef struct { float x, y, z, w; } Vec4;

Vec4 new_vec4(float x, float y, float z, float w);
Vec2 new_vec2(float x, float y);

Vec2 yx(const Vec2 v);
Vec4 xyyx(const Vec2 v);

Vec2 scalar_mul_vec2(const Vec2 v, float scalar);
Vec2 scalar_div_vec2(const Vec2 a, float scalar);
Vec2 scalar_add_vec2(const Vec2 v, float scalar);

Vec2 sub_vec2(const Vec2 a, const Vec2 b);
Vec2 add_vec2(const Vec2 a, const Vec2 b);
Vec2 mul_vec2(const Vec2 a, const Vec2 b);


float dot(const Vec2 a, const Vec2 b);

Vec2 abs_vec2(const Vec2 v);

void scalar_add_ref_vec2(Vec2* vr, float scalar);

void add_ref_vec2(Vec2* vr, const Vec2 v);

Vec2 cos_vec2(const Vec2 v);

Vec4 sin_vec4(const Vec4 v);
Vec4 exp_vec4(const Vec4 v);
Vec4 tanh_vec4(const Vec4 v);

Vec4 scalar_add_vec4(const Vec4 v, float scalar);
Vec4 scalar_sub_vec4(const Vec4 v, float scalar);
Vec4 scalar_mul_vec4(const Vec4 v, float scalar);

Vec4 add_vec4(const Vec4 a, const Vec4 b);
Vec4 div_vec4(const Vec4 a, const Vec4 b);

void add_ref_vec4(Vec4* a, const Vec4 b);