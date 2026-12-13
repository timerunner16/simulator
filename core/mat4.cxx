/*
 *  mat4.cxx
 *
 *  impl for mat4
 */

#include "core/type/geom.hxx"

#include <cmath>

namespace core {
Mat4::Mat4() : cols{Vec4(1, 0, 0, 0), Vec4(0, 1, 0, 0), Vec4(0, 0, 1, 0), Vec4(0, 0, 0, 1)} {}

Mat4::Mat4(const f32 n)
    : cols{Vec4(n, 0, 0, 0), Vec4(0, n, 0, 0), Vec4(0, 0, n, 0), Vec4(0, 0, 0, n)} {}

// clang-format off
Mat4::Mat4(const f32 m11, const f32 m21, const f32 m31, const f32 m41,
		   const f32 m12, const f32 m22, const f32 m32, const f32 m42,
		   const f32 m13, const f32 m23, const f32 m33, const f32 m43,
           const f32 m14, const f32 m24, const f32 m34, const f32 m44)
	: cols{Vec4(m11, m21, m31, m41),
		   Vec4(m12, m22, m32, m42),
		   Vec4(m13, m23, m33, m43),
		   Vec4(m14, m24, m34, m44)} {}

// clang-format on

Mat4::Mat4(const Vec4 &c1, const Vec4 &c2, const Vec4 &c3, const Vec4 &c4) : cols{c1, c2, c3, c4} {}

Mat4::Mat4(const Mat2 &obj)
    : cols{Vec4(obj[0], 0, 0), Vec4(obj[1], 0, 0), Vec4(0, 0, 1, 0), Vec4(0, 0, 0, 1)} {}

Mat4::Mat4(const Mat3 &obj)
    : cols{Vec4(obj[0], 0), Vec4(obj[1], 0), Vec4(obj[2], 0), Vec4(0, 0, 0, 1)} {}

bool Mat4::operator==(const Mat4 &rhs) const {
    return cols[0] == rhs.cols[0] && cols[1] == rhs.cols[1] && cols[2] == rhs.cols[2] &&
           cols[3] == rhs.cols[3];
}

Mat4 Mat4::operator+(const Mat4 &rhs) const {
    return {cols[0] + rhs[0], cols[1] + rhs[1], cols[2] + rhs[2], cols[3] + rhs[3]};
}

Mat4 Mat4::operator-(const Mat4 &rhs) const {
    return {cols[0] - rhs[0], cols[1] - rhs[1], cols[2] - rhs[2], cols[3] - rhs[3]};
}

Mat4 Mat4::operator/(const Mat4 &rhs) const {
    return {cols[0] / rhs[0], cols[1] / rhs[1], cols[2] / rhs[2], cols[3] / rhs[3]};
}

Mat4 Mat4::operator/(const f32 rhs) const {
    return {cols[0] / rhs, cols[1] / rhs, cols[2] / rhs, cols[3] / rhs};
}

Mat4 operator*(const Mat4 &lhs, const Mat4 &rhs) {
    return {
        lhs[0] * rhs[0].x + lhs[1] * rhs[0].y + lhs[2] * rhs[0].z + lhs[3] * rhs[0].w,
        lhs[0] * rhs[1].x + lhs[1] * rhs[1].y + lhs[2] * rhs[1].z + lhs[3] * rhs[1].w,
        lhs[0] * rhs[2].x + lhs[1] * rhs[2].y + lhs[2] * rhs[2].z + lhs[3] * rhs[2].w,
        lhs[0] * rhs[3].x + lhs[1] * rhs[3].y + lhs[2] * rhs[3].z + lhs[3] * rhs[3].w,
    };
}

Vec4 operator*(const Mat4 &lhs, const Vec4 &rhs) {
    return lhs[0] * rhs.x + lhs[1] * rhs.y + lhs[2] * rhs.z + lhs[3] * rhs.w;
}

Mat4 Mat4::inverse_transpose() const {
    f32 a0112 = cols[1][0] * cols[2][1] - cols[1][1] * cols[2][0];
    f32 a0113 = cols[1][0] * cols[3][1] - cols[1][1] * cols[3][0];
    f32 a0123 = cols[2][0] * cols[3][1] - cols[2][1] * cols[3][0];
    f32 a0212 = cols[1][0] * cols[2][2] - cols[1][2] * cols[2][0];
    f32 a0213 = cols[1][0] * cols[3][2] - cols[1][2] * cols[3][0];
    f32 a0223 = cols[2][0] * cols[3][2] - cols[2][2] * cols[3][0];
    f32 a0312 = cols[1][0] * cols[2][3] - cols[1][3] * cols[2][0];
    f32 a0313 = cols[1][0] * cols[3][3] - cols[1][3] * cols[3][0];
    f32 a0323 = cols[2][0] * cols[3][3] - cols[2][3] * cols[3][0];
    f32 a1212 = cols[1][1] * cols[2][2] - cols[1][2] * cols[2][1];
    f32 a1213 = cols[1][1] * cols[3][2] - cols[1][2] * cols[3][1];
    f32 a1223 = cols[2][1] * cols[3][2] - cols[2][2] * cols[3][1];
    f32 a1312 = cols[1][1] * cols[2][3] - cols[1][3] * cols[2][1];
    f32 a1313 = cols[1][1] * cols[3][3] - cols[1][3] * cols[3][1];
    f32 a1323 = cols[2][1] * cols[3][3] - cols[2][3] * cols[3][1];
    f32 a2312 = cols[1][2] * cols[2][3] - cols[1][3] * cols[2][2];
    f32 a2313 = cols[1][2] * cols[3][3] - cols[1][3] * cols[3][2];
    f32 a2323 = cols[2][2] * cols[3][3] - cols[2][3] * cols[3][2];

    f32 det = cols[0][0] * (cols[1][1] * a2323 - cols[1][2] * a1323 + cols[1][3] * a1223) -
              cols[0][1] * (cols[1][0] * a2323 - cols[1][2] * a0323 + cols[1][3] * a0223) +
              cols[0][2] * (cols[1][0] * a1323 - cols[1][1] * a0323 + cols[1][3] * a0123) -
              cols[0][3] * (cols[1][0] * a1223 - cols[1][1] * a0223 + cols[1][2] * a0123);
    det = 1.f / det;

    Mat4 inverse;
    inverse[0][0] = det * (cols[1][1] * a2323 - cols[1][2] * a1323 + cols[1][3] * a1223);
    inverse[1][0] = det * -(cols[0][1] * a2323 - cols[0][2] * a1323 + cols[0][3] * a1223);
    inverse[2][0] = det * (cols[0][1] * a2313 - cols[0][2] * a1313 + cols[0][3] * a1213);
    inverse[3][0] = det * -(cols[0][1] * a2312 - cols[0][2] * a1312 + cols[0][3] * a1212);
    inverse[0][1] = det * -(cols[1][0] * a2323 - cols[1][2] * a0323 + cols[1][3] * a0223);
    inverse[1][1] = det * (cols[0][0] * a2323 - cols[0][2] * a0323 + cols[0][3] * a0223);
    inverse[2][1] = det * -(cols[0][0] * a2313 - cols[0][2] * a0313 + cols[0][3] * a0213);
    inverse[3][1] = det * (cols[0][0] * a2312 - cols[0][2] * a0312 + cols[0][3] * a0212);
    inverse[0][2] = det * (cols[1][0] * a1323 - cols[1][1] * a0323 + cols[1][3] * a0123);
    inverse[1][2] = det * -(cols[0][0] * a1323 - cols[0][1] * a0323 + cols[0][3] * a0123);
    inverse[2][2] = det * (cols[0][0] * a1313 - cols[0][1] * a0313 + cols[0][3] * a0113);
    inverse[3][2] = det * -(cols[0][0] * a1312 - cols[0][1] * a0312 + cols[0][3] * a0112);
    inverse[0][3] = det * -(cols[1][0] * a1223 - cols[1][1] * a0223 + cols[1][2] * a0123);
    inverse[1][3] = det * (cols[0][0] * a1223 - cols[0][1] * a0223 + cols[0][2] * a0123);
    inverse[2][3] = det * -(cols[0][0] * a1213 - cols[0][1] * a0213 + cols[0][2] * a0113);
    inverse[3][3] = det * (cols[0][0] * a1212 - cols[0][1] * a0212 + cols[0][2] * a0112);
    return inverse;
}

Mat4 translate(const Mat4 &m, const Vec3 &v) {
    Mat4 result(m);
    result[3] = m[0] * v[0] + m[1] * v[1] + m[2] * v[2] + m[3];
    return result;
}

Mat4 translate(const Vec3 &v) {
    return translate(Mat4(), v);
}

Mat4 rotate(const Mat4 &m, const Vec3 &a, const f32 t) {
    const f32 ct = std::cos(t);
    const f32 ct1 = 1 - ct;
    const f32 st = std::sin(t);
    const f32 st1 = 1 - st;

    const f32 m00 = a.x * a.x * ct1 + ct;
    const f32 m01 = a.x * a.y * ct1 + a.z * st;
    const f32 m02 = a.x * a.z * ct1 - a.y * st;
    const f32 m10 = a.y * a.x * ct1 - a.z * st;
    const f32 m11 = a.y * a.y * ct1 + ct;
    const f32 m12 = a.y * a.z * ct1 + a.x * st;
    const f32 m20 = a.z * a.x * ct1 + a.y * st;
    const f32 m21 = a.z * a.y * ct1 - a.x * st;
    const f32 m22 = a.z * a.z * ct1 + ct;

    Mat4 result = Mat4(Mat3(Vec3(m00, m01, m02), Vec3(m10, m11, m12), Vec3(m20, m21, m22)));

    return m * result;
}

Mat4 rotate(const Vec3 &a, const f32 t) {
    return rotate(Mat4(), a, t);
}

Mat4 scale(const Mat4 &m, const Vec3 &v) {
    Mat4 result;
    result[0] = m[0] * v[0];
    result[1] = m[1] * v[1];
    result[2] = m[2] * v[2];
    result[3] = m[3];
    return result;
}

Mat4 scale(const Vec3 &v) {
    return scale(Mat4(), v);
}

Mat4 look_at(const Vec3 &from, const Vec3 &to, const Vec3 &up) {
    Vec3 local_forward = (from - to).normalize();
    Vec3 local_right = up.normalize().cross(local_forward);
    Vec3 local_up = local_forward.cross(local_right);
    Mat4 result(1);
    result[0][0] = local_right.x;
    result[0][1] = local_up.x;
    result[0][2] = local_forward.x;
    result[1][0] = local_right.y;
    result[1][1] = local_up.y;
    result[1][2] = local_forward.y;
    result[2][0] = local_right.z;
    result[2][1] = local_up.z;
    result[2][2] = local_forward.z;
    result[3][0] = -local_right.dot(from);
    result[3][1] = -local_up.dot(from);
    result[3][2] = -local_forward.dot(from);
    return result;
}

Mat4 perspective(const f32 fovy, const f32 aspect_ratio, const f32 near, const f32 far) {
    Mat4 result = Mat4(0);
    const f32 f = 1.f / std::tan(fovy / 2.f);
    result[0][0] = f / aspect_ratio;
    result[1][1] = f;
    result[2][2] = -far / (far - near);
    result[2][3] = -1.f;
    result[3][2] = -(far * near) / (far - near);
#ifdef DESKTOP_USE_VULKAN
    result[1][1] *= -1;
#endif
    return result;
}

Mat4 ortho(const f32 left, const f32 right, const f32 bottom, const f32 top, const f32 near,
           const f32 far) {
    Mat4 result(1);
    result[0][0] = 2.f / (right - left);
    result[1][1] = 2.f / (top - bottom);
    result[2][2] = -1.f / (far - near);
    result[3][0] = -(right + left) / (right - left);
    result[3][1] = -(top + bottom) / (top - bottom);
    result[3][2] = -near / (far - near);
#ifdef DESKTOP_USE_VULKAN
    result[1][1] *= -1;
#endif
    return result;
}
} // namespace core
