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

Mat4 perspective(const f32 fovy, const f32 aspect_ratio, const f32 near, const f32 far) {
    Mat4 result = Mat4(0);
    const f32 f = 1.f / std::tan(fovy / 2.f);
    result[0][0] = f / aspect_ratio;
    result[1][1] = f;
    result[2][2] = -(far + near) / (far - near);
    result[2][3] = -1;
    result[3][2] = -(2 * far * near) / (far - near);
    return result;
}
} // namespace core
