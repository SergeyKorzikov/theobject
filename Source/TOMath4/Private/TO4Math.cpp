#include "TO4Math.h"

#include <map>

namespace to4
{

Mat4 Mat4::Transposed() const
{
	Mat4 r;
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
			r.c[j].v[i] = c[i].v[j];
	return r;
}

double Mat4::Det() const
{
	double m[4][4];
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
			m[j][i] = c[i].v[j];
	double det = 1.0;
	for (int k = 0; k < 4; ++k)
	{
		int piv = k;
		for (int i = k + 1; i < 4; ++i)
			if (std::fabs(m[i][k]) > std::fabs(m[piv][k])) piv = i;
		if (std::fabs(m[piv][k]) < 1e-300) return 0.0;
		if (piv != k)
		{
			for (int j = 0; j < 4; ++j) std::swap(m[piv][j], m[k][j]);
			det = -det;
		}
		det *= m[k][k];
		for (int i = k + 1; i < 4; ++i)
		{
			const double f = m[i][k] / m[k][k];
			for (int j = k; j < 4; ++j) m[i][j] -= f * m[k][j];
		}
	}
	return det;
}

double Mat4::OrthoError() const
{
	double e = 0.0;
	for (int i = 0; i < 4; ++i)
		for (int j = 0; j < 4; ++j)
			e = MaxT(e, std::fabs(c[i].Dot(c[j]) - (i == j ? 1.0 : 0.0)));
	return e;
}

Mat4 Givens(int i, int j, double theta)
{
	Mat4 g;
	const double cs = std::cos(theta), sn = std::sin(theta);
	g.c[i].v[i] = cs;
	g.c[j].v[j] = cs;
	g.c[j].v[i] = -sn; // row i, column j
	g.c[i].v[j] = sn;  // row j, column i
	return g;
}

void RotateColumns(Mat4& b, int i, int j, double theta)
{
	const double cs = std::cos(theta), sn = std::sin(theta);
	const Vec4 bi = b.c[i], bj = b.c[j];
	b.c[i] = bi * cs + bj * sn;
	b.c[j] = bj * cs - bi * sn;
}

void RotateRows(Mat4& o, int i, int j, double theta)
{
	const double cs = std::cos(theta), sn = std::sin(theta);
	for (int k = 0; k < 4; ++k)
	{
		const double a = o.c[k].v[i], b = o.c[k].v[j];
		o.c[k].v[i] = cs * a - sn * b;
		o.c[k].v[j] = sn * a + cs * b;
	}
}

void Orthonormalize(Mat4& b)
{
	// Q <- Q (1.5 I - 0.5 Q^T Q); quadratic convergence for a nearly orthonormal input.
	for (int it = 0; it < 2; ++it)
	{
		Mat4 s;
		for (int i = 0; i < 4; ++i)
			for (int j = 0; j < 4; ++j)
				s.c[j].v[i] = (i == j ? 1.5 : 0.0) - 0.5 * b.c[i].Dot(b.c[j]);
		b = b.Mul(s);
	}
}

void OrthonormalizeGravity(Mat4& b)
{
	b.c[BU] = Vec4(0, 1, 0, 0);
	b.c[BR].v[1] = 0.0;
	b.c[BF].v[1] = 0.0;
	b.c[BN].v[1] = 0.0;
	Orthonormalize(b);
	b.c[BU] = Vec4(0, 1, 0, 0);
	b.c[BR].v[1] = 0.0;
	b.c[BF].v[1] = 0.0;
	b.c[BN].v[1] = 0.0;
}

void ParallelTransport(Mat4& m, const Vec4& a, const Vec4& b)
{
	const double c = a.Dot(b);
	if (c > 1.0 - 1e-15) return;
	if (c < -0.999999)
	{
		// Antipodal: choose the column most orthogonal to a and rotate through it.
		int best = 0;
		double bd = 2.0;
		for (int i = 0; i < 4; ++i)
		{
			const double d = std::fabs(m.c[i].Dot(a));
			if (d < bd) { bd = d; best = i; }
		}
		const Vec4 k = (m.c[best] - a * m.c[best].Dot(a)).Unit();
		for (int i = 0; i < 4; ++i)
		{
			const double pa = m.c[i].Dot(a), pk = m.c[i].Dot(k);
			m.c[i] += a * (-2.0 * pa) + k * (-2.0 * pk);
		}
		Orthonormalize(m);
		return;
	}
	// R x = x - (x.(a+b))/(1+c) (a+b) + 2 (x.a) b
	const Vec4 s = a + b;
	for (int i = 0; i < 4; ++i)
	{
		const Vec4 x = m.c[i];
		m.c[i] = x - s * (x.Dot(s) / (1.0 + c)) + b * (2.0 * x.Dot(a));
	}
	Orthonormalize(m);
}

Mat4 FrameFromDirection(const Vec4& dir)
{
	Mat4 f;
	f.c[0] = dir.Unit();
	int order[4] = {0, 1, 2, 3};
	std::stable_sort(order, order + 4, [&](int a, int b) { return std::fabs(f.c[0].v[a]) < std::fabs(f.c[0].v[b]) - 1e-12; });
	int n = 1;
	for (int k = 0; k < 4 && n < 4; ++k)
	{
		Vec4 e = Vec4::Axis(order[k]);
		for (int pass = 0; pass < 2; ++pass)
			for (int i = 0; i < n; ++i) e -= f.c[i] * e.Dot(f.c[i]);
		if (e.Len() > 1e-6) f.c[n++] = e.Unit();
	}
	if (f.Det() < 0.0) f.c[3] = -f.c[3];
	return f;
}

// ---------------------------------------------------------------------------

bool Convex4::Contains(const Vec4& p, double eps) const
{
	for (size_t i = 0; i < planes.size(); ++i)
		if (planes[i].Dist(p) > eps) return false;
	return true;
}

double Convex4::Support(const Vec4& a) const
{
	double m = -1e300;
	for (size_t i = 0; i < verts.size(); ++i) m = MaxT(m, a.Dot(verts[i]));
	return m;
}

bool Convex4::ClipSegment(const Vec4& p, const Vec4& d, double& t0, double& t1, int* enterPlane, int* exitPlane) const
{
	if (enterPlane) *enterPlane = -1;
	if (exitPlane) *exitPlane = -1;
	for (size_t i = 0; i < planes.size(); ++i)
	{
		const double v = planes[i].Dist(p);
		const double s = planes[i].a.Dot(d);
		if (std::fabs(s) < 1e-14)
		{
			if (v > 0.0) return false;
			continue;
		}
		const double t = -v / s;
		if (s > 0.0)
		{
			if (t < t1) { t1 = t; if (exitPlane) *exitPlane = (int)i; }
		}
		else
		{
			if (t > t0) { t0 = t; if (enterPlane) *enterPlane = (int)i; }
		}
		if (t0 > t1) return false;
	}
	return true;
}

static bool Solve4(const Vec4* rows, const double* rhs, Vec4& out)
{
	double m[4][5];
	for (int i = 0; i < 4; ++i)
	{
		for (int j = 0; j < 4; ++j) m[i][j] = rows[i].v[j];
		m[i][4] = rhs[i];
	}
	for (int k = 0; k < 4; ++k)
	{
		int piv = k;
		for (int i = k + 1; i < 4; ++i)
			if (std::fabs(m[i][k]) > std::fabs(m[piv][k])) piv = i;
		if (std::fabs(m[piv][k]) < 1e-9) return false;
		if (piv != k)
			for (int j = 0; j < 5; ++j) std::swap(m[piv][j], m[k][j]);
		for (int i = 0; i < 4; ++i)
		{
			if (i == k) continue;
			const double f = m[i][k] / m[k][k];
			for (int j = k; j < 5; ++j) m[i][j] -= f * m[k][j];
		}
	}
	for (int i = 0; i < 4; ++i) out.v[i] = m[i][4] / m[i][i];
	return true;
}

// Bodies with many faces: every facet is clipped inside its own hyperplane, the corners are then solved from all planes they touch.
static void FacetVertices(Convex4& c, double eps)
{
	const size_t n = c.planes.size();
	for (size_t i = 0; i < n; ++i)
	{
		const Vec4& a = c.planes[i].a;
		const Vec4 o = a * c.planes[i].b;
		Vec4 t[3];
		int k = 0, order[4] = {0, 1, 2, 3};
		std::sort(order, order + 4, [&a](int x, int y) { const double u = std::fabs(a.v[x]), v = std::fabs(a.v[y]); return u < v || (u == v && x < y); });
		for (int q = 0; q < 4 && k < 3; ++q)
		{
			Vec4 d;
			d.v[order[q]] = 1.0;
			for (int pass = 0; pass < 2; ++pass)
			{
				d -= a * d.Dot(a);
				for (int e = 0; e < k; ++e) d -= t[e] * d.Dot(t[e]);
			}
			if (d.Len2() < 1e-8) continue;
			t[k++] = d.Unit();
		}
		if (k < 3) continue;
		Poly3 f = Poly3::Cube(1000.0);
		bool alive = true;
		for (size_t j = 0; j < n && alive; ++j)
		{
			if (j == i) continue;
			const Vec4& b = c.planes[j].a;
			Vec3 m(b.Dot(t[0]), b.Dot(t[1]), b.Dot(t[2]));
			const double l = m.Len(), d = c.planes[j].b - b.Dot(o);
			if (l < 1e-7) { if (d < -eps) alive = false; continue; }
			Poly3 in;
			f.Split(m * (1.0 / l), d / l, 1e-9, &in, nullptr);
			f = in;
			alive = f.faces.size() >= 4;
		}
		if (!alive) continue;
		for (size_t q = 0; q < f.v.size(); ++q)
		{
			Vec4 x = o + t[0] * f.v[q].x + t[1] * f.v[q].y + t[2] * f.v[q].z;
			// least squares over every plane through the corner
			Vec4 rows[4];
			double rhs[4] = {0, 0, 0, 0};
			int active = 0;
			for (size_t j = 0; j < n; ++j)
			{
				const Plane4& p = c.planes[j];
				if (std::fabs(p.a.Dot(x) - p.b) > 1e-6) continue;
				++active;
				for (int r = 0; r < 4; ++r) { rows[r] += p.a * p.a.v[r]; rhs[r] += p.a.v[r] * p.b; }
			}
			Vec4 y;
			if (active >= 4 && Solve4(rows, rhs, y) && (y - x).Len2() < 1e-10) x = y;
			bool dup = false;
			for (size_t v = 0; v < c.verts.size() && !dup; ++v) dup = (c.verts[v] - x).Len2() < 1e-11;
			if (!dup && c.Contains(x, eps)) { c.verts.push_back(x); c.box.Add(x); }
		}
	}
}

void Convex4::BuildVertices(double eps)
{
	verts.clear();
	box = Aabb4();
	const int n = (int)planes.size();
	if (n > 26) { FacetVertices(*this, eps); return; }
	for (int i = 0; i < n; ++i)
		for (int j = i + 1; j < n; ++j)
		{
			if (std::fabs(planes[i].a.Dot(planes[j].a)) > 1.0 - 1e-12) continue;
			for (int k = j + 1; k < n; ++k)
				for (int l = k + 1; l < n; ++l)
				{
					const Vec4 rows[4] = {planes[i].a, planes[j].a, planes[k].a, planes[l].a};
					const double rhs[4] = {planes[i].b, planes[j].b, planes[k].b, planes[l].b};
					Vec4 x;
					if (!Solve4(rows, rhs, x)) continue;
					if (!Contains(x, eps)) continue;
					bool dup = false;
					for (size_t q = 0; q < verts.size() && !dup; ++q)
						dup = (verts[q] - x).Len2() < 1e-12;
					if (!dup) { verts.push_back(x); box.Add(x); }
				}
		}
}

Convex4 MakeBox(const Vec4& c, const Mat4& o, const Vec4& h)
{
	Convex4 r;
	for (int i = 0; i < 4; ++i)
	{
		const double d = o.c[i].Dot(c);
		r.planes.push_back(Plane4(o.c[i], h.v[i] + d));
		r.planes.push_back(Plane4(-o.c[i], h.v[i] - d));
	}
	for (int m = 0; m < 16; ++m)
	{
		Vec4 p = c;
		for (int i = 0; i < 4; ++i) p += o.c[i] * ((m >> i & 1) ? h.v[i] : -h.v[i]);
		r.verts.push_back(p);
		r.box.Add(p);
	}
	return r;
}

// ---------------------------------------------------------------------------

Poly3 Poly3::Cube(double s)
{
	Poly3 p;
	for (int i = 0; i < 8; ++i) p.v.push_back(Vec3((i & 1) ? s : -s, (i & 2) ? s : -s, (i & 4) ? s : -s));
	const int f[6][4] = {{0, 2, 6, 4}, {1, 5, 7, 3}, {0, 4, 5, 1}, {2, 3, 7, 6}, {0, 1, 3, 2}, {4, 6, 7, 5}};
	for (int i = 0; i < 6; ++i) p.faces.push_back(std::vector<int>(f[i], f[i] + 4));
	return p;
}

Vec3 Poly3::Centroid() const
{
	Vec3 c;
	for (size_t i = 0; i < v.size(); ++i) c += v[i];
	return v.empty() ? c : c * (1.0 / (double)v.size());
}

double Poly3::Volume() const
{
	if (Empty()) return 0.0;
	const Vec3 o = Centroid();
	double vol = 0.0;
	for (size_t f = 0; f < faces.size(); ++f)
	{
		const std::vector<int>& l = faces[f];
		double part = 0.0;
		for (size_t i = 1; i + 1 < l.size(); ++i)
			part += (v[l[0]] - o).Dot((v[l[i]] - o).Cross(v[l[i + 1]] - o));
		vol += std::fabs(part) / 6.0;
	}
	return vol;
}

void Poly3::Split(const Vec3& n, double d, double eps, Poly3* inside, Poly3* outside) const
{
	const size_t nv = v.size();
	std::vector<double> s(nv);
	std::vector<int> cls(nv);
	bool anyIn = false, anyOut = false;
	for (size_t i = 0; i < nv; ++i)
	{
		s[i] = n.Dot(v[i]) - d;
		cls[i] = s[i] > eps ? 1 : (s[i] < -eps ? -1 : 0);
		anyIn |= cls[i] < 0;
		anyOut |= cls[i] > 0;
	}
	if (inside) *inside = Poly3();
	if (outside) *outside = Poly3();
	if (!anyOut) { if (inside) *inside = *this; return; }
	if (!anyIn) { if (outside) *outside = *this; return; }

	std::vector<Vec3> nv3 = v;
	std::vector<int> ncls = cls;
	std::map<std::pair<int, int>, int> cut;
	std::vector<std::vector<int>> inF, outF;
	for (size_t f = 0; f < faces.size(); ++f)
	{
		const std::vector<int>& l = faces[f];
		std::vector<int> a, b;
		for (size_t i = 0; i < l.size(); ++i)
		{
			const int p = l[i], q = l[(i + 1) % l.size()];
			if (cls[p] <= 0) a.push_back(p);
			if (cls[p] >= 0) b.push_back(p);
			if (cls[p] * cls[q] < 0)
			{
				const std::pair<int, int> key(MinT(p, q), MaxT(p, q));
				std::map<std::pair<int, int>, int>::iterator it = cut.find(key);
				int id;
				if (it == cut.end())
				{
					const double t = s[key.first] / (s[key.first] - s[key.second]);
					nv3.push_back(v[key.first] + (v[key.second] - v[key.first]) * t);
					ncls.push_back(0);
					id = (int)nv3.size() - 1;
					cut[key] = id;
				}
				else id = it->second;
				a.push_back(id);
				b.push_back(id);
			}
		}
		bool aIn = false, bOut = false;
		for (size_t i = 0; i < a.size(); ++i) aIn |= ncls[a[i]] < 0;
		for (size_t i = 0; i < b.size(); ++i) bOut |= ncls[b[i]] > 0;
		if (a.size() >= 3 && aIn) inF.push_back(a);
		if (b.size() >= 3 && bOut) outF.push_back(b);
	}
	// Cap polygon: every vertex on the plane, ordered around its centre.
	std::vector<int> cap;
	for (size_t i = 0; i < nv3.size(); ++i)
		if (ncls[i] == 0) cap.push_back((int)i);
	if (cap.size() >= 3)
	{
		Vec3 c;
		for (size_t i = 0; i < cap.size(); ++i) c += nv3[cap[i]];
		c = c * (1.0 / (double)cap.size());
		const Vec3 un = n.Unit();
		Vec3 e1 = std::fabs(un.x) < 0.8 ? un.Cross(Vec3(1, 0, 0)) : un.Cross(Vec3(0, 1, 0));
		e1 = e1.Unit();
		const Vec3 e2 = un.Cross(e1);
		std::vector<std::pair<double, int>> ang;
		for (size_t i = 0; i < cap.size(); ++i)
		{
			const Vec3 r = nv3[cap[i]] - c;
			ang.push_back(std::make_pair(std::atan2(r.Dot(e2), r.Dot(e1)), cap[i]));
		}
		std::sort(ang.begin(), ang.end());
		std::vector<int> loop;
		for (size_t i = 0; i < ang.size(); ++i) loop.push_back(ang[i].second);
		inF.push_back(loop);
		std::reverse(loop.begin(), loop.end());
		outF.push_back(loop);
	}
	for (int side = 0; side < 2; ++side)
	{
		Poly3* out = side == 0 ? inside : outside;
		if (!out) continue;
		const std::vector<std::vector<int>>& src = side == 0 ? inF : outF;
		std::vector<int> remap(nv3.size(), -1);
		for (size_t f = 0; f < src.size(); ++f)
		{
			std::vector<int> l;
			for (size_t i = 0; i < src[f].size(); ++i)
			{
				int& r = remap[src[f][i]];
				if (r < 0) { r = (int)out->v.size(); out->v.push_back(nv3[src[f][i]]); }
				l.push_back(r);
			}
			out->faces.push_back(l);
		}
	}
}

// ---------------------------------------------------------------------------

void SliceConvexReference(const Convex4& c, const Vec4& p, const Mat4& m, std::vector<SlicePolygon>& out, double eps)
{
	out.clear();
	struct H { Vec3 a; double b; int src; };
	std::vector<H> hs;
	for (size_t i = 0; i < c.planes.size(); ++i)
	{
		Vec3 a(c.planes[i].a.Dot(m.c[0]), c.planes[i].a.Dot(m.c[1]), c.planes[i].a.Dot(m.c[2]));
		double b = c.planes[i].b - c.planes[i].a.Dot(p);
		const double l = a.Len();
		if (l < 1e-9)
		{
			if (b < 0.0) return; // empty section
			continue;
		}
		H h;
		h.a = a * (1.0 / l);
		h.b = b / l;
		h.src = (int)i;
		// Keep the tighter of two coincident planes.
		bool skip = false;
		for (size_t k = 0; k < hs.size(); ++k)
			if (hs[k].a.Dot(h.a) > 1.0 - 1e-12 && std::fabs(hs[k].b - h.b) < 1e-10) skip = true;
		if (!skip) hs.push_back(h);
	}
	const int n = (int)hs.size();
	std::vector<Vec3> verts;
	std::vector<std::vector<int>> on(n);
	for (int i = 0; i < n; ++i)
		for (int j = i + 1; j < n; ++j)
			for (int k = j + 1; k < n; ++k)
			{
				const Vec3 jk = hs[j].a.Cross(hs[k].a);
				const double det = hs[i].a.Dot(jk);
				if (std::fabs(det) < 1e-10) continue;
				const Vec3 x = (jk * hs[i].b + hs[k].a.Cross(hs[i].a) * hs[j].b + hs[i].a.Cross(hs[j].a) * hs[k].b) * (1.0 / det);
				bool ok = true;
				for (int q = 0; q < n && ok; ++q) ok = hs[q].a.Dot(x) <= hs[q].b + eps;
				if (!ok) continue;
				bool dup = false;
				for (size_t q = 0; q < verts.size() && !dup; ++q) dup = (verts[q] - x).Len2() < 1e-13;
				if (!dup) verts.push_back(x);
			}
	if (verts.size() < 4) return;
	for (int i = 0; i < n; ++i)
	{
		std::vector<Vec3> f;
		for (size_t q = 0; q < verts.size(); ++q)
			if (std::fabs(hs[i].a.Dot(verts[q]) - hs[i].b) < eps * 4) f.push_back(verts[q]);
		if (f.size() < 3) continue;
		Vec3 ctr;
		for (size_t q = 0; q < f.size(); ++q) ctr += f[q];
		ctr = ctr * (1.0 / (double)f.size());
		Vec3 e1 = std::fabs(hs[i].a.x) < 0.8 ? hs[i].a.Cross(Vec3(1, 0, 0)) : hs[i].a.Cross(Vec3(0, 1, 0));
		e1 = e1.Unit();
		const Vec3 e2 = hs[i].a.Cross(e1);
		std::vector<std::pair<double, int>> ang;
		for (size_t q = 0; q < f.size(); ++q) ang.push_back(std::make_pair(std::atan2((f[q] - ctr).Dot(e2), (f[q] - ctr).Dot(e1)), (int)q));
		std::sort(ang.begin(), ang.end());
		SlicePolygon sp;
		sp.normal = hs[i].a;
		sp.plane = hs[i].src;
		for (size_t q = 0; q < ang.size(); ++q) sp.pts.push_back(f[ang[q].second]);
		double area = 0.0;
		for (size_t q = 1; q + 1 < sp.pts.size(); ++q) area += (sp.pts[q] - sp.pts[0]).Cross(sp.pts[q + 1] - sp.pts[0]).Dot(sp.normal) * 0.5;
		if (area > 1e-12) out.push_back(sp);
	}
}

double PolygonSetVolume(const std::vector<SlicePolygon>& polys)
{
	double vol = 0.0;
	for (size_t i = 0; i < polys.size(); ++i)
		for (size_t q = 1; q + 1 < polys[i].pts.size(); ++q)
			vol += polys[i].pts[0].Dot(polys[i].pts[q].Cross(polys[i].pts[q + 1])) / 6.0;
	return vol;
}

uint64_t HashBytes(const void* data, size_t size, uint64_t seed)
{
	const unsigned char* p = (const unsigned char*)data;
	uint64_t h = seed;
	for (size_t i = 0; i < size; ++i) { h ^= p[i]; h *= 1099511628211ULL; }
	return h;
}

std::string HashHex(uint64_t h)
{
	static const char* digits = "0123456789abcdef";
	std::string s(16, '0');
	for (int i = 15; i >= 0; --i) { s[i] = digits[h & 15]; h >>= 4; }
	return s;
}

} // namespace to4
