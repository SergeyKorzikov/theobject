// The Object - four dimensional math core. Engine independent, double precision.
// Canonical coordinates are (x, y, z, w) in metres, +Y is up in gravity mode.
// Matrices store columns; a basis is B = [r, u, f, n].
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#ifdef __UNREAL__
#include "HAL/Platform.h" // meaning of the export macros inside the engine
#endif
#ifndef TOMATH4_API
#define TOMATH4_API
#endif

namespace to4
{

static const double kPi = 3.14159265358979323846;
static const double kDeg = kPi / 180.0;

template <class T> inline T MinT(T a, T b) { return a < b ? a : b; }
template <class T> inline T MaxT(T a, T b) { return a > b ? a : b; }
template <class T> inline T ClampT(T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }
inline double Smooth01(double t) { t = ClampT(t, 0.0, 1.0); return t * t * (3.0 - 2.0 * t); }
inline double LerpD(double a, double b, double t) { return a + (b - a) * t; }

enum Axis4 { AX = 0, AY = 1, AZ = 2, AW = 3 };
enum BasisColumn { BR = 0, BU = 1, BF = 2, BN = 3 };

struct Vec2
{
	double x, y;
	Vec2() : x(0), y(0) {}
	Vec2(double ax, double ay) : x(ax), y(ay) {}
	Vec2 operator+(const Vec2& o) const { return Vec2(x + o.x, y + o.y); }
	Vec2 operator-(const Vec2& o) const { return Vec2(x - o.x, y - o.y); }
	Vec2 operator*(double s) const { return Vec2(x * s, y * s); }
	double Dot(const Vec2& o) const { return x * o.x + y * o.y; }
	double Cross(const Vec2& o) const { return x * o.y - y * o.x; }
	double Len() const { return std::sqrt(x * x + y * y); }
};

struct Vec3
{
	double x, y, z;
	Vec3() : x(0), y(0), z(0) {}
	Vec3(double ax, double ay, double az) : x(ax), y(ay), z(az) {}
	double& operator[](int i) { return (&x)[i]; }
	double operator[](int i) const { return (&x)[i]; }
	Vec3 operator+(const Vec3& o) const { return Vec3(x + o.x, y + o.y, z + o.z); }
	Vec3 operator-(const Vec3& o) const { return Vec3(x - o.x, y - o.y, z - o.z); }
	Vec3 operator-() const { return Vec3(-x, -y, -z); }
	Vec3 operator*(double s) const { return Vec3(x * s, y * s, z * s); }
	Vec3& operator+=(const Vec3& o) { x += o.x; y += o.y; z += o.z; return *this; }
	double Dot(const Vec3& o) const { return x * o.x + y * o.y + z * o.z; }
	Vec3 Cross(const Vec3& o) const { return Vec3(y * o.z - z * o.y, z * o.x - x * o.z, x * o.y - y * o.x); }
	double Len2() const { return x * x + y * y + z * z; }
	double Len() const { return std::sqrt(Len2()); }
	Vec3 Unit() const { const double l = Len(); return l > 1e-300 ? (*this) * (1.0 / l) : Vec3(); }
};

struct Vec4
{
	double v[4];
	Vec4() { v[0] = v[1] = v[2] = v[3] = 0.0; }
	Vec4(double x, double y, double z, double w) { v[0] = x; v[1] = y; v[2] = z; v[3] = w; }
	static Vec4 Axis(int i) { Vec4 r; r.v[i] = 1.0; return r; }
	double& operator[](int i) { return v[i]; }
	double operator[](int i) const { return v[i]; }
	double X() const { return v[0]; }
	double Y() const { return v[1]; }
	double Z() const { return v[2]; }
	double W() const { return v[3]; }
	Vec4 operator+(const Vec4& o) const { return Vec4(v[0] + o.v[0], v[1] + o.v[1], v[2] + o.v[2], v[3] + o.v[3]); }
	Vec4 operator-(const Vec4& o) const { return Vec4(v[0] - o.v[0], v[1] - o.v[1], v[2] - o.v[2], v[3] - o.v[3]); }
	Vec4 operator-() const { return Vec4(-v[0], -v[1], -v[2], -v[3]); }
	Vec4 operator*(double s) const { return Vec4(v[0] * s, v[1] * s, v[2] * s, v[3] * s); }
	Vec4& operator+=(const Vec4& o) { for (int i = 0; i < 4; ++i) v[i] += o.v[i]; return *this; }
	Vec4& operator-=(const Vec4& o) { for (int i = 0; i < 4; ++i) v[i] -= o.v[i]; return *this; }
	Vec4& operator*=(double s) { for (int i = 0; i < 4; ++i) v[i] *= s; return *this; }
	double Dot(const Vec4& o) const { return v[0] * o.v[0] + v[1] * o.v[1] + v[2] * o.v[2] + v[3] * o.v[3]; }
	double Len2() const { return Dot(*this); }
	double Len() const { return std::sqrt(Len2()); }
	Vec4 Unit() const { const double l = Len(); return l > 1e-300 ? (*this) * (1.0 / l) : Vec4(); }
	bool Finite() const { return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]) && std::isfinite(v[3]); }
};
inline Vec4 operator*(double s, const Vec4& a) { return a * s; }

// Column matrix.
struct TOMATH4_API Mat4
{
	Vec4 c[4];
	Mat4() { for (int i = 0; i < 4; ++i) c[i] = Vec4::Axis(i); }
	static Mat4 Identity() { return Mat4(); }
	const Vec4& Col(int i) const { return c[i]; }
	double At(int row, int col) const { return c[col].v[row]; }
	Vec4 Mul(const Vec4& a) const { return c[0] * a.v[0] + c[1] * a.v[1] + c[2] * a.v[2] + c[3] * a.v[3]; }
	Vec4 MulT(const Vec4& a) const { return Vec4(c[0].Dot(a), c[1].Dot(a), c[2].Dot(a), c[3].Dot(a)); }
	Mat4 Mul(const Mat4& b) const { Mat4 r; for (int i = 0; i < 4; ++i) r.c[i] = Mul(b.c[i]); return r; }
	Mat4 Transposed() const;
	double Det() const;
	// max |B^T B - I|
	double OrthoError() const;
	bool Finite() const { return c[0].Finite() && c[1].Finite() && c[2].Finite() && c[3].Finite(); }
};

// Unit matrix with the block [[cos,-sin],[sin,cos]] on rows/columns i, j.
TOMATH4_API Mat4 Givens(int i, int j, double theta);
// B <- B G(i,j,theta): column i moves towards column j for a positive angle.
TOMATH4_API void RotateColumns(Mat4& b, int i, int j, double theta);
// O <- G(i,j,theta) O: world plane rotation.
TOMATH4_API void RotateRows(Mat4& o, int i, int j, double theta);
// Newton-Schulz polar projection; keeps orientation and has no preferred column.
TOMATH4_API void Orthonormalize(Mat4& b);
// Same, with the second column pinned to e_y (gravity chapters).
TOMATH4_API void OrthonormalizeGravity(Mat4& b);
// Smallest rotation taking unit a to unit b, applied to the columns of m.
TOMATH4_API void ParallelTransport(Mat4& m, const Vec4& a, const Vec4& b);
// Deterministic completion: returns an oriented orthonormal frame with first column d.
TOMATH4_API Mat4 FrameFromDirection(const Vec4& d);

// Half space a.x <= b with unit a.
struct Plane4
{
	Vec4 a;
	double b;
	Plane4() : b(0) {}
	Plane4(const Vec4& n, double d) : a(n), b(d) {}
	double Dist(const Vec4& p) const { return a.Dot(p) - b; }
};

struct Aabb4
{
	Vec4 lo, hi;
	Aabb4() : lo(1e30, 1e30, 1e30, 1e30), hi(-1e30, -1e30, -1e30, -1e30) {}
	void Add(const Vec4& p) { for (int i = 0; i < 4; ++i) { lo.v[i] = MinT(lo.v[i], p.v[i]); hi.v[i] = MaxT(hi.v[i], p.v[i]); } }
	void Add(const Aabb4& o) { Add(o.lo); Add(o.hi); }
	void Grow(double r) { for (int i = 0; i < 4; ++i) { lo.v[i] -= r; hi.v[i] += r; } }
	bool Overlaps(const Aabb4& o) const { for (int i = 0; i < 4; ++i) if (lo.v[i] > o.hi.v[i] || hi.v[i] < o.lo.v[i]) return false; return true; }
	bool Contains(const Vec4& p) const { for (int i = 0; i < 4; ++i) if (p.v[i] < lo.v[i] || p.v[i] > hi.v[i]) return false; return true; }
	Vec4 Center() const { return (lo + hi) * 0.5; }
	Vec4 Extent() const { return (hi - lo) * 0.5; }
	// Signed range of n.x over the box.
	void Range(const Vec4& n, double& outLo, double& outHi) const
	{
		const Vec4 c = Center(), e = Extent();
		const double m = n.Dot(c);
		const double r = std::fabs(n.v[0]) * e.v[0] + std::fabs(n.v[1]) * e.v[1] + std::fabs(n.v[2]) * e.v[2] + std::fabs(n.v[3]) * e.v[3];
		outLo = m - r;
		outHi = m + r;
	}
};

// Convex body given by half spaces; vertices are filled by the compiler.
struct TOMATH4_API Convex4
{
	std::vector<Plane4> planes;
	std::vector<Vec4> verts;
	Aabb4 box;

	bool Contains(const Vec4& p, double eps = 1e-9) const;
	// Support of the vertex set in direction a (requires verts).
	double Support(const Vec4& a) const;
	// Parametric interval of p + t d inside the body; false when empty.
	bool ClipSegment(const Vec4& p, const Vec4& d, double& t0, double& t1, int* enterPlane = nullptr, int* exitPlane = nullptr) const;
	// Vertex enumeration by plane quadruples (reference algorithm, deterministic).
	void BuildVertices(double eps = 1e-7);
};

// Oriented box as eight half spaces.
TOMATH4_API Convex4 MakeBox(const Vec4& c, const Mat4& o, const Vec4& h);

// ---------------------------------------------------------------------------
// Convex polyhedron inside a three dimensional hyperplane (facet coordinates).
struct TOMATH4_API Poly3
{
	std::vector<Vec3> v;
	std::vector<std::vector<int>> faces;

	bool Empty() const { return faces.size() < 4; }
	double Volume() const;
	Vec3 Centroid() const;
	static Poly3 Cube(double halfSize);
	// Cuts by n.x <= d. Any output may be null.
	void Split(const Vec3& n, double d, double eps, Poly3* inside, Poly3* outside) const;
};

// ---------------------------------------------------------------------------
// Reference slicer: exact triple enumeration of a convex body cut by p + span(m1,m2,m3).
struct SlicePolygon
{
	std::vector<Vec3> pts;
	Vec3 normal; // outward normal of the convex body
	int plane;   // index of the source half space
};
// Returns polygons of the 3D convex section expressed in local coordinates q = M3^T (X - p).
TOMATH4_API void SliceConvexReference(const Convex4& c, const Vec4& p, const Mat4& m, std::vector<SlicePolygon>& out, double eps = 1e-7);
// Volume of a closed set of outward polygons.
TOMATH4_API double PolygonSetVolume(const std::vector<SlicePolygon>& polys);

// ---------------------------------------------------------------------------
// Body supports. H, r, l follow controls_v05.json: 1.78 m, 0.30 m, 1.18 m.
struct BodyShape
{
	bool sphere;   // L12: sphere centred at p. Otherwise vertical capsule, p is the feet point.
	double radius;
	double height;
	double eye;
	BodyShape() : sphere(false), radius(0.30), height(1.78), eye(1.62) {}
	// max over the body (relative to p) of a.x
	double Support(const Vec4& a) const
	{
		const double len = a.Len();
		if (sphere) return radius * len;
		const double ay = a.v[1];
		return MaxT(radius * ay, (height - radius) * ay) + radius * len;
	}
	// max over the body of -a.x
	double SupportNeg(const Vec4& a) const { return Support(-a); }
};

// Deterministic 64 bit FNV-1a used for manifests, saves and replay hashes.
TOMATH4_API uint64_t HashBytes(const void* data, size_t size, uint64_t seed = 1469598103934665603ULL);
TOMATH4_API std::string HashHex(uint64_t h);

} // namespace to4
