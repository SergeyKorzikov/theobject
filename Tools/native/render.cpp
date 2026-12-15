#include "render.h"

#include <atomic>
#include <cstdio>
#include <map>
#include <thread>

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#include "third_party/stb_image.h"
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include "third_party/stb_image_write.h"

using namespace to4;

namespace
{

struct F3
{
	float x, y, z;
	F3() : x(0), y(0), z(0) {}
	F3(float a, float b, float c) : x(a), y(b), z(c) {}
	explicit F3(const Vec3& v) : x((float)v.x), y((float)v.y), z((float)v.z) {}
	F3 operator+(const F3& o) const { return F3(x + o.x, y + o.y, z + o.z); }
	F3 operator-(const F3& o) const { return F3(x - o.x, y - o.y, z - o.z); }
	F3 operator*(float s) const { return F3(x * s, y * s, z * s); }
	F3 operator*(const F3& o) const { return F3(x * o.x, y * o.y, z * o.z); }
	F3& operator+=(const F3& o) { x += o.x; y += o.y; z += o.z; return *this; }
	float operator[](int i) const { return (&x)[i]; }
};
inline float dot(const F3& a, const F3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline F3 cross(const F3& a, const F3& b) { return F3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline float len(const F3& a) { return std::sqrt(dot(a, a)); }
inline F3 norm(const F3& a) { const float l = len(a); return l > 1e-20f ? a * (1.0f / l) : F3(0, 0, 1); }
inline float sat(float v) { return v < 0 ? 0.0f : (v > 1 ? 1.0f : v); }
inline float mixf(float a, float b, float t) { return a + (b - a) * t; }
inline F3 mix3(const F3& a, const F3& b, float t) { return a + (b - a) * t; }
inline float sstep(float a, float b, float x) { const float t = sat((x - a) / (b - a)); return t * t * (3 - 2 * t); }

struct Image
{
	int w, h, n;
	std::vector<std::vector<uint8_t>> mip;
	std::vector<std::pair<int, int>> size;
	Image() : w(0), h(0), n(0) {}
	bool Load(const std::string& p)
	{
		int c;
		uint8_t* d = stbi_load(p.c_str(), &w, &h, &c, 3);
		if (!d) return false;
		mip.push_back(std::vector<uint8_t>(d, d + w * h * 3));
		stbi_image_free(d);
		size.push_back(std::make_pair(w, h));
		while (size.back().first > 1 && size.back().second > 1)
		{
			const int pw = size.back().first, ph = size.back().second, nw = pw / 2, nh = ph / 2;
			std::vector<uint8_t> m(nw * nh * 3);
			const std::vector<uint8_t>& s = mip.back();
			for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) for (int k = 0; k < 3; ++k)
				m[(y * nw + x) * 3 + k] = (uint8_t)((s[((y * 2) * pw + x * 2) * 3 + k] + s[((y * 2) * pw + x * 2 + 1) * 3 + k] + s[((y * 2 + 1) * pw + x * 2) * 3 + k] + s[((y * 2 + 1) * pw + x * 2 + 1) * 3 + k] + 2) / 4);
			mip.push_back(m);
			size.push_back(std::make_pair(nw, nh));
		}
		return true;
	}
	F3 Sample(float u, float v, float lod) const
	{
		int l = (int)(lod + 0.5f);
		if (l < 0) l = 0;
		if (l >= (int)mip.size()) l = (int)mip.size() - 1;
		const int mw = size[l].first, mh = size[l].second;
		u = (u - std::floor(u)) * mw - 0.5f;
		v = (v - std::floor(v)) * mh - 0.5f;
		const int x0 = (int)std::floor(u), y0 = (int)std::floor(v);
		const float fx = u - x0, fy = v - y0;
		const int xa = (x0 % mw + mw) % mw, xb = (xa + 1) % mw, ya = (y0 % mh + mh) % mh, yb = (ya + 1) % mh;
		const std::vector<uint8_t>& s = mip[l];
		F3 r;
		float* o = &r.x;
		for (int k = 0; k < 3; ++k)
		{
			const float a = s[(ya * mw + xa) * 3 + k] * (1 - fx) + s[(ya * mw + xb) * 3 + k] * fx;
			const float b = s[(yb * mw + xa) * 3 + k] * (1 - fx) + s[(yb * mw + xb) * 3 + k] * fx;
			o[k] = (a * (1 - fy) + b * fy) / 255.0f;
		}
		return r;
	}
};

struct MatVis
{
	std::string kind, tex, overlay, floorTile;
	float tile, rough, normal, metal, grout, groutRough, var, depth;
	F3 tint, albedo, emissive, groutColor, deep, absorb;
	bool mirror;
	MatVis() : tile(1), rough(.7f), normal(1), metal(0), grout(.004f), groutRough(.6f), var(.05f), depth(2), tint(1, 1, 1), mirror(false) {}
};

std::map<std::string, MatVis> gLib;
std::map<std::string, Image*> gTex;
std::string gRoot;

const Image* Tex(const std::string& n)
{
	std::map<std::string, Image*>::iterator it = gTex.find(n);
	if (it != gTex.end()) return it->second;
	Image* i = new Image();
	if (!i->Load(gRoot + "/SourceAssets/Textures/T_" + n + ".jpg")) { std::fprintf(stderr, "texture %s missing\n", n.c_str()); delete i; i = nullptr; }
	gTex[n] = i;
	return i;
}

inline float toLin(float c) { return c <= .04045f ? c / 12.92f : std::pow((c + .055f) / 1.055f, 2.4f); }
struct LinTable { float t[256]; LinTable() { for (int i = 0; i < 256; ++i) t[i] = toLin(i / 255.0f); } };
const LinTable gLin;
inline F3 Lin3(const F3& c)
{
	F3 r;
	float* o = &r.x;
	for (int k = 0; k < 3; ++k)
	{
		const float v = c[k] * 255.0f;
		const int i = MinT((int)v, 254);
		o[k] = mixf(gLin.t[i], gLin.t[i + 1], v - i);
	}
	return r;
}

struct Rng
{
	uint32_t s;
	explicit Rng(uint32_t a) : s(a * 747796405u + 2891336453u) {}
	float F()
	{
		s = s * 747796405u + 2891336453u;
		const uint32_t w = ((s >> ((s >> 28) + 4)) ^ s) * 277803737u;
		return (float)(((w >> 22) ^ w) >> 8) * (1.0f / 16777216.0f);
	}
};

struct Tri { F3 p0, e1, e2; int sec; uint32_t i; };
struct Node { F3 lo, hi; int left, count; };

struct Accel
{
	std::vector<Tri> tris;
	std::vector<Node> nodes;

	int Build(int first, int count)
	{
		const int id = (int)nodes.size();
		nodes.push_back(Node());
		F3 lo(1e30f, 1e30f, 1e30f), hi(-1e30f, -1e30f, -1e30f), cl = lo, ch = hi;
		for (int i = first; i < first + count; ++i)
		{
			const F3 a = tris[i].p0, b = a + tris[i].e1, c = a + tris[i].e2;
			const F3 pts[3] = {a, b, c};
			F3 ce;
			for (int k = 0; k < 3; ++k)
			{
				lo = F3(MinT(lo.x, pts[k].x), MinT(lo.y, pts[k].y), MinT(lo.z, pts[k].z));
				hi = F3(MaxT(hi.x, pts[k].x), MaxT(hi.y, pts[k].y), MaxT(hi.z, pts[k].z));
				ce += pts[k] * (1 / 3.0f);
			}
			cl = F3(MinT(cl.x, ce.x), MinT(cl.y, ce.y), MinT(cl.z, ce.z));
			ch = F3(MaxT(ch.x, ce.x), MaxT(ch.y, ce.y), MaxT(ch.z, ce.z));
		}
		Node n;
		n.lo = lo - F3(1e-4f, 1e-4f, 1e-4f);
		n.hi = hi + F3(1e-4f, 1e-4f, 1e-4f);
		const F3 e = ch - cl;
		const int ax = e.x > e.y ? (e.x > e.z ? 0 : 2) : (e.y > e.z ? 1 : 2);
		if (count <= 4 || e[ax] < 1e-6f) { n.left = ~first; n.count = count; nodes[id] = n; return id; }
		auto cen = [](const Tri& t, int a) { return (t.p0[a] * 3 + t.e1[a] + t.e2[a]) / 3; };
		int mid = first + count / 2;
		const int B = 16;
		F3 bl[B], bh[B];
		int bc[B];
		for (int q = 0; q < B; ++q) { bl[q] = F3(1e30f, 1e30f, 1e30f); bh[q] = F3(-1e30f, -1e30f, -1e30f); bc[q] = 0; }
		for (int i = first; i < first + count; ++i)
		{
			const int q = ClampT((int)((cen(tris[i], ax) - cl[ax]) / e[ax] * B), 0, B - 1);
			const F3 a = tris[i].p0, pts[3] = {a, a + tris[i].e1, a + tris[i].e2};
			for (int k = 0; k < 3; ++k)
			{
				bl[q] = F3(MinT(bl[q].x, pts[k].x), MinT(bl[q].y, pts[k].y), MinT(bl[q].z, pts[k].z));
				bh[q] = F3(MaxT(bh[q].x, pts[k].x), MaxT(bh[q].y, pts[k].y), MaxT(bh[q].z, pts[k].z));
			}
			++bc[q];
		}
		float best = 1e30f;
		int bs = -1;
		for (int s = 1; s < B; ++s)
		{
			F3 ll(1e30f, 1e30f, 1e30f), lh(-1e30f, -1e30f, -1e30f), rl = ll, rh = lh;
			int cL = 0, cR = 0;
			for (int q = 0; q < B; ++q)
			{
				if (!bc[q]) continue;
				F3& l = q < s ? ll : rl;
				F3& h = q < s ? lh : rh;
				l = F3(MinT(l.x, bl[q].x), MinT(l.y, bl[q].y), MinT(l.z, bl[q].z));
				h = F3(MaxT(h.x, bh[q].x), MaxT(h.y, bh[q].y), MaxT(h.z, bh[q].z));
				(q < s ? cL : cR) += bc[q];
			}
			if (!cL || !cR) continue;
			const F3 a = lh - ll, b = rh - rl;
			const float c = (a.x * a.y + a.y * a.z + a.z * a.x) * cL + (b.x * b.y + b.y * b.z + b.z * b.x) * cR;
			if (c < best) { best = c; bs = s; }
		}
		if (bs > 0)
		{
			const float pos = cl[ax] + e[ax] * bs / B;
			std::vector<Tri>::iterator m = std::partition(tris.begin() + first, tris.begin() + first + count, [&](const Tri& t) { return cen(t, ax) < pos; });
			const int c = (int)(m - tris.begin()) - first;
			if (c > 0 && c < count) mid = first + c;
			else bs = -1;
		}
		if (bs <= 0) std::nth_element(tris.begin() + first, tris.begin() + mid, tris.begin() + first + count, [&](const Tri& a, const Tri& b) { return cen(a, ax) < cen(b, ax); });
		n.left = Build(first, mid - first);
		n.count = Build(mid, first + count - mid);
		nodes[id] = n;
		return id;
	}
};

struct Hit { float t, u, v; int tri; int sphere; };

struct Renderer
{
	const PvScene& sc;
	Accel ac;
	std::vector<const MatVis*> vis;
	std::vector<uint8_t> glass;
	float pixAngle;

	explicit Renderer(const PvScene& s) : sc(s), pixAngle(0.001f)
	{
		for (size_t i = 0; i < sc.mats.size(); ++i)
		{
			std::map<std::string, MatVis>::const_iterator it = gLib.find(sc.mats[i].id);
			static const MatVis def;
			vis.push_back(it == gLib.end() ? &def : &it->second);
			glass.push_back(vis.back()->kind == "glass");
			if (!vis.back()->tex.empty()) { Tex(vis.back()->tex + "_BC"); Tex(vis.back()->tex + "_N"); Tex(vis.back()->tex + "_ORM"); }
			if (!vis.back()->overlay.empty()) { Tex(vis.back()->overlay + "_BC"); Tex(vis.back()->overlay + "_N"); Tex(vis.back()->overlay + "_ORM"); }
		}
		for (size_t s2 = 0; s2 < sc.sections.size(); ++s2)
			for (size_t i = 0; i + 2 < sc.sections[s2].i.size(); i += 3)
			{
				const MeshVertex& a = sc.sections[s2].v[sc.sections[s2].i[i]];
				const MeshVertex& b = sc.sections[s2].v[sc.sections[s2].i[i + 1]];
				const MeshVertex& c = sc.sections[s2].v[sc.sections[s2].i[i + 2]];
				Tri t;
				t.p0 = F3(a.p[0], a.p[1], a.p[2]);
				t.e1 = F3(b.p[0], b.p[1], b.p[2]) - t.p0;
				t.e2 = F3(c.p[0], c.p[1], c.p[2]) - t.p0;
				t.sec = (int)s2;
				t.i = (uint32_t)i;
				ac.tris.push_back(t);
			}
		if (!ac.tris.empty()) ac.Build(0, (int)ac.tris.size());
	}

	bool Trace(const F3& o, const F3& d, float tmax, Hit& h, bool any, bool skipGlass) const
	{
		h.t = tmax;
		h.tri = -1;
		h.sphere = -1;
		const F3 inv(1.0f / (std::fabs(d.x) < 1e-12f ? 1e-12f : d.x), 1.0f / (std::fabs(d.y) < 1e-12f ? 1e-12f : d.y), 1.0f / (std::fabs(d.z) < 1e-12f ? 1e-12f : d.z));
		int st[96], sp = 0;
		if (!ac.nodes.empty()) st[sp++] = 0;
		while (sp)
		{
			const Node& n = ac.nodes[st[--sp]];
			const float ax = (n.lo.x - o.x) * inv.x, bx = (n.hi.x - o.x) * inv.x, ay = (n.lo.y - o.y) * inv.y, by = (n.hi.y - o.y) * inv.y, az = (n.lo.z - o.z) * inv.z, bz = (n.hi.z - o.z) * inv.z;
			const float t0 = MaxT(MaxT(MinT(ax, bx), MinT(ay, by)), MinT(az, bz)), t1 = MinT(MinT(MaxT(ax, bx), MaxT(ay, by)), MaxT(az, bz));
			if (t0 > t1 || t1 < 0 || t0 > h.t) continue;
			if (n.left >= 0)
			{
				const Node& l = ac.nodes[n.left];
				const Node& r = ac.nodes[n.count];
				const float dl = dot(l.lo + l.hi, d), dr = dot(r.lo + r.hi, d);
				if (sp < 94) { if (dl < dr) { st[sp++] = n.count; st[sp++] = n.left; } else { st[sp++] = n.left; st[sp++] = n.count; } }
				continue;
			}
			for (int q = 0; q < n.count; ++q)
			{
				const Tri& t = ac.tris[~n.left + q];
				const F3 pv = cross(d, t.e2);
				const float det = dot(t.e1, pv);
				if (std::fabs(det) < 1e-12f) continue;
				const float id = 1.0f / det;
				const F3 tv = o - t.p0;
				const float u = dot(tv, pv) * id;
				if (u < -1e-5f || u > 1.00001f) continue;
				const F3 qv = cross(tv, t.e1);
				const float v = dot(d, qv) * id;
				if (v < -1e-5f || u + v > 1.00002f) continue;
				const float tt = dot(t.e2, qv) * id;
				if (tt <= 1e-4f || tt >= h.t) continue;
				if (skipGlass && glass[sc.sections[t.sec].mat]) continue;
				h.t = tt;
				h.u = u;
				h.v = v;
				h.tri = ~n.left + q;
				if (any) return true;
			}
		}
		for (size_t i = 0; i < sc.spheres.size(); ++i)
		{
			const F3 oc = o - F3(sc.spheres[i].p);
			const float b = dot(oc, d), c = dot(oc, oc) - sc.spheres[i].r * sc.spheres[i].r;
			const float disc = b * b - c;
			if (disc <= 0 || c < 0) continue;
			const float t = -b - std::sqrt(disc);
			if (t > 1e-4f && t < h.t) { h.t = t; h.tri = -1; h.sphere = (int)i; if (any) return true; }
		}
		return h.tri >= 0 || h.sphere >= 0;
	}

	struct Surf { F3 p, n, ng, base, E, flow, emissive; float rough, metal, ao; const MatVis* m; bool water; F3 wu; };

	void PairSample(const MatVis& m, const std::string& set, float tile, float a, float b, const F3& ga, const F3& gb, float fw, float w, float nstr, F3& col, F3& orm, F3& sg) const
	{
		const Image* bc = Tex(set + "_BC");
		const Image* nm = Tex(set + "_N");
		const Image* om = Tex(set + "_ORM");
		if (!bc || !nm || !om) return;
		const float lod = std::log(MaxT(fw / tile * bc->w, 1e-6f)) / std::log(2.0f);
		const float u = a / tile, v = -b / tile;
		col += Lin3(bc->Sample(u, v, lod)) * w;
		orm += om->Sample(u, v, lod) * w;
		const F3 n = nm->Sample(u, v, lod);
		const float nx = n.x * 2 - 1, ny = n.y * 2 - 1, nz = std::sqrt(MaxT(0.05f, 1 - nx * nx - ny * ny));
		// DirectX green: dh/db = ny / nz with b pointing to the top of the sheet
		sg += (ga * (-nx / nz) + gb * (ny / nz)) * (w * nstr * m.normal);
	}

	static float Hash(float a, float b) { const float s = std::sin(a * 127.1f + b * 311.7f) * 43758.5453f; return s - std::floor(s); }

	bool Fetch(const F3& o, const F3& d, const Hit& h, float dist, Surf& s) const
	{
		s.p = o + d * h.t;
		s.emissive = F3();
		s.water = false;
		s.ao = 1;
		if (h.sphere >= 0)
		{
			const PvSphere& sp = sc.spheres[h.sphere];
			s.m = vis[sp.mat];
			s.n = s.ng = norm(s.p - F3(sp.p));
			s.base = s.m->albedo;
			s.rough = s.m->rough;
			s.metal = s.m->metal;
			const Vec4 n4 = sp.m.c[0] * s.n.x + sp.m.c[1] * s.n.y + sp.m.c[2] * s.n.z;
			s.E = F3(ProbeIrradiance(sp.probe, n4));
			s.flow = F3();
			return true;
		}
		const Tri& t = ac.tris[h.tri];
		const MeshSection& sec = sc.sections[t.sec];
		const MeshVertex* vs[3] = {&sec.v[sec.i[t.i]], &sec.v[sec.i[t.i + 1]], &sec.v[sec.i[t.i + 2]]};
		const float bw[3] = {1 - h.u - h.v, h.u, h.v};
		F3 n, fl, rgb, uu;
		float alpha = 0, wt[2] = {0, 0};
		for (int k = 0; k < 3; ++k)
		{
			n += F3(vs[k]->n[0], vs[k]->n[1], vs[k]->n[2]) * bw[k];
			fl += F3(vs[k]->t[0], vs[k]->t[1], vs[k]->t[2]) * bw[k];
			rgb += F3(vs[k]->c[0] / 255.0f, vs[k]->c[1] / 255.0f, vs[k]->c[2] / 255.0f) * bw[k];
			alpha += vs[k]->c[3] / 255.0f * bw[k];
			uu += F3(vs[k]->uv[0], vs[k]->uv[1], vs[k]->uv[3]) * bw[k];
			wt[0] += vs[k]->uv[6] * bw[k];
			wt[1] += vs[k]->uv[7] * bw[k];
		}
		const MatVis& m = *vis[sec.mat];
		s.m = &m;
		s.ng = norm(n);
		s.n = s.ng;
		s.flow = fl;
		s.E = F3(rgb.x * rgb.x, rgb.y * rgb.y, rgb.z * rgb.z) * (alpha * alpha * kLightScale);
		s.base = m.albedo;
		s.rough = m.rough;
		s.metal = m.metal;
		if (m.kind == "emissive") { s.emissive = m.emissive; s.base = F3(); return true; }
		if (m.kind == "glass") return true;

		// Surface gradients of the facet coordinates.
		const F3 gn = cross(t.e1, t.e2);
		const float gd = dot(s.ng, gn);
		const float idet = std::fabs(gd) > 1e-14f ? 1.0f / gd : 0.0f;
		const F3 c2 = cross(t.e2, s.ng), c1 = cross(s.ng, t.e1);
		F3 G[3];
		const int src[3] = {0, 1, 3};
		for (int k = 0; k < 3; ++k)
		{
			const float d1 = vs[1]->uv[src[k]] - vs[0]->uv[src[k]], d2 = vs[2]->uv[src[k]] - vs[0]->uv[src[k]];
			G[k] = (c2 * d1 + c1 * d2) * idet;
		}
		const float cosv = MaxT(0.08f, std::fabs(dot(d, s.ng)));
		const float foot = dist * pixAngle / cosv;
		float w[3] = {wt[0], wt[1], MaxT(0.0f, 1 - wt[0] - wt[1])}; // pairs (0,1) (1,2) (2,0)
		const float m2[3] = {w[1], w[2], w[0]};                     // squared slice normal per axis
		float sw = 0;
		for (int k = 0; k < 3; ++k) { w[k] = w[k] * w[k] * w[k]; sw += w[k]; }
		for (int k = 0; k < 3; ++k) w[k] /= MaxT(sw, 1e-6f);
		if (m.kind == "water")
		{
			s.water = true;
			s.wu = uu;
			Water(m, s, G, d, dist);
			return true;
		}
		if (m.kind == "tile")
		{
			float cov = 0, var = 0;
			F3 sg;
			for (int k = 0; k < 3; ++k)
			{
				const float sn = std::sqrt(MaxT(0.0f, 1 - m2[k]));
				const float vis1 = sstep(.25f, .6f, sn);
				if (vis1 <= 0) continue;
				const float c = uu[k] / m.tile;
				const float fr = c - std::floor(c);
				const float dl = MinT(fr, 1 - fr) * m.tile;
				const float fw = MaxT(foot * sn * 0.7f, 1e-5f);
				float cv = sat((m.grout * .5f + .5f * fw - dl) / fw) * MinT(1.0f, m.grout / fw + (fw < m.grout ? 1.0f : 0.0f));
				cv = mixf(cv, m.grout / m.tile, sat(fw / m.tile * 2 - .5f));
				cov = 1 - (1 - cov) * (1 - cv * vis1);
				const float bev = .0028f;
				const float b = sat(1 - (dl - m.grout * .5f) / bev) * (dl > m.grout * .5f ? 1.0f : 0.0f) * sat(1 - fw / .004f);
				sg += G[k] * ((fr < .5f ? 1.0f : -1.0f) * .55f * b * vis1);
			}
			const int pr[3][2] = {{0, 1}, {1, 2}, {2, 0}};
			for (int k = 0; k < 3; ++k)
				if (w[k] > .01f) var += w[k] * (Hash(std::floor(uu[pr[k][0]] / m.tile) + 17, std::floor(uu[pr[k][1]] / m.tile) + 5) - .5f);
			const float far1 = sat(foot / m.tile * 1.5f - .4f);
			var *= 1 - far1;
			s.base = mix3(m.albedo * (1 + var * 2 * m.var), m.groutColor, cov);
			s.rough = mixf(m.rough * (1 + var * .35f), m.groutRough, cov);
			s.ao = 1 - .35f * cov;
			s.n = norm(s.ng - sg);
			return true;
		}
		F3 col, orm, sg;
		const int pr[3][2] = {{0, 1}, {2, 1}, {2, 0}};
		for (int k = 0; k < 3; ++k)
			if (w[k] > .02f) PairSample(m, m.tex, m.tile, uu[pr[k][0]], uu[pr[k][1]], G[pr[k][0]], G[pr[k][1]], foot, w[k], 1.0f, col, orm, sg);
		float rough = m.rough * orm.y / .5f;
		float ao = orm.x;
		col = col * m.tint;
		if (!m.overlay.empty())
		{
			F3 oc, oo;
			for (int k = 0; k < 3; ++k)
				if (w[k] > .02f) PairSample(m, m.overlay, 4.0f, uu[pr[k][0]], uu[pr[k][1]], G[pr[k][0]], G[pr[k][1]], foot, w[k], 1.0f, oc, oo, sg);
			// the overlay is stored as plain grey multiplier in sRGB space
			const float k = std::pow(MaxT(oc.x, 1e-4f), 1 / 2.2f) / .5f;
			col = col * k;
			rough *= oo.y / .5f;
			ao *= oo.x;
		}
		s.base = col;
		s.rough = ClampT(rough, .04f, 1.0f);
		s.ao = ao;
		s.n = norm(s.ng - sg * -1.0f * -1.0f);
		return true;
	}

	static F3 Hnorm(float x, float y, float t)
	{
		// two pairs of travelling waves, 0.8 m and 0.3 m
		const float a[6][4] = {{7.4f, 2.2f, 1.1f, .020f}, {-3.1f, 7.1f, .9f, .018f}, {5.2f, -5.9f, 1.3f, .014f}, {19.f, 8.f, 1.9f, .010f}, {-9.f, 18.5f, 1.7f, .010f}, {14.f, -15.5f, 2.2f, .008f}};
		float dx = 0, dy = 0;
		for (int i = 0; i < 6; ++i)
		{
			const float ph = a[i][0] * x + a[i][1] * y + a[i][2] * t + 1.7f * i + .6f * std::sin(x * 1.3f + i) + .5f * std::sin(y * 1.1f - i);
			const float c = std::cos(ph) * a[i][3];
			dx += c * a[i][0] * .35f;
			dy += c * a[i][1] * .35f;
		}
		return F3(dx, dy, 0);
	}

	void Water(const MatVis& m, Surf& s, const F3* G, const F3& d, float dist) const
	{
		const F3 h = Hnorm(s.p.x, s.p.z, (float)sc.time);
		const float calm = 1.0f / (1.0f + dist * .03f);
		s.n = norm(F3(-h.x * calm, 1, -h.y * calm));
		// refracted view ray to the floor of the basin
		const float eta = 1 / 1.33f;
		const float c = -dot(d, s.n);
		const float k = 1 - eta * eta * (1 - c * c);
		const F3 r = norm(d * eta + s.n * (eta * c - std::sqrt(MaxT(0.0f, k))));
		const float path = m.depth / MaxT(.15f, -r.y);
		const F3 off = r * path;
		float cov = 0;
		const float foot = (dist + path) * pixAngle / MaxT(.15f, -r.y);
		for (int q = 0; q < 3; ++q)
		{
			const float u = s.wu[q] + dot(G[q], off);
			const float sn = len(G[q]);
			const float v1 = sstep(.25f, .6f, sn);
			const float fr = u / .2f - std::floor(u / .2f);
			const float dl = MinT(fr, 1 - fr) * .2f;
			const float fw = MaxT(foot * sn, 1e-4f);
			float cv = sat((.005f + .5f * fw - dl) / fw) * MinT(1.0f, .010f / fw + (fw < .01f ? 1.0f : 0.0f));
			cv = mixf(cv, .05f, sat(fw / .2f * 2 - .5f));
			cov = 1 - (1 - cov) * (1 - cv * v1);
		}
		const F3 tile = m.floorTile == "TileWhite" ? F3(.64f, .665f, .60f) : (m.floorTile == "TileTeal" ? F3(.075f, .205f, .225f) : F3(.262f, .48f, .497f));
		const F3 fl = tile * (1 - .72f * cov);
		const float two = path + m.depth;
		const F3 tr(std::exp(-m.absorb.x * two * .5f), std::exp(-m.absorb.y * two * .5f), std::exp(-m.absorb.z * two * .5f));
		s.base = fl * tr + m.deep * (F3(1, 1, 1) - tr);
		s.rough = m.rough;
		s.metal = 0;
	}

	F3 Direct(const Surf& s, const F3& v, Rng& rng, const F3& diff, const F3& f0, bool shadows) const
	{
		F3 r;
		for (size_t i = 0; i < sc.lights.size(); ++i)
		{
			const PvLight& l = sc.lights[i];
			F3 lp(l.p);
			if (l.src > 0) lp += F3(rng.F() - .5f, rng.F() - .5f, rng.F() - .5f) * (2 * l.src);
			const F3 to = lp - s.p;
			const float d2 = dot(to, to), d = std::sqrt(d2);
			if (d > l.radius) continue;
			const F3 ld = to * (1 / MaxT(d, 1e-4f));
			const float nl = dot(s.n, ld);
			if (nl <= 0 || dot(s.ng, ld) <= 0) continue;
			const float fr = d / l.radius;
			float att = l.cd / MaxT(.01f, d2) * std::pow(sat(1 - fr * fr * fr * fr), 2.0f);
			if (l.co > -1) { const float q = sat((-dot(ld, F3(l.dir)) - l.co) / MaxT(1e-4f, l.ci - l.co)); att *= q * q; }
			if (att < 1e-4f) continue;
			if (shadows && l.shadow) { Hit h; if (Trace(s.p + s.ng * .004f, ld, d - .01f, h, true, true)) continue; }
			const F3 H = norm(ld + v);
			const float a = MaxT(.03f, s.rough * s.rough), nh = sat(dot(s.n, H)), nv = MaxT(.05f, dot(s.n, v)), vh = sat(dot(v, H));
			const float dd = nh * nh * (a * a - 1) + 1;
			const float D = a * a / (3.14159f * dd * dd);
			const float k = a * .5f;
			const float G = 1 / ((nl * (1 - k) + k) * (nv * (1 - k) + k) * 4);
			const float fc = std::pow(1 - vh, 5.0f);
			const F3 F = f0 + (F3(1, 1, 1) - f0) * fc;
			const F3 c = F3(l.color) * (att * nl);
			r += c * (diff * (1 / 3.14159f) + F * (D * G));
		}
		return r;
	}

	// Glossy response to the baked light: one spherical Gaussian around the dominant direction, energy equal to the irradiance.
	// The same closed form is used by the engine materials.
	static F3 BakedSpec(const Surf& s, const F3& v, const F3& F, float nv)
	{
		const F3 g = (s.flow - s.ng * dot(s.flow, s.ng)) * 2.5f;
		const float g2 = dot(g, g);
		const F3 w = norm(s.ng + g);
		const float l0 = .02f + 7.0f * g2 / (1 + g2);
		const float a = MaxT(.05f, s.rough * s.rough);
		const float lr = .5f / (a * a * MaxT(.12f, nv));
		const float l = l0 * lr / (l0 + lr);
		const float ct = mixf(.25f, dot(w, s.ng), l0 / (1 + l0));
		const float A = l0 / (6.28318f * (1 - std::exp(-2 * l0)) * ct) * lr / (l0 + lr);
		const F3 r = s.n * (2 * dot(s.n, v)) - v;
		const float horizon = sat(1 + 1.6f * dot(r, s.ng));
		return s.E * F * (A * std::exp(l * (dot(r, w) - 1)) * horizon * horizon);
	}

	F3 Shade(const F3& o, const F3& d, Rng& rng, int depth, float dist0) const
	{
		Hit h;
		if (!Trace(o, d, 1e6f, h, false, depth > 0)) return F3(.002f, .002f, .002f);
		const float dist = dist0 + h.t;
		Surf s;
		Fetch(o, d, h, dist, s);
		F3 out;
		if (s.m->kind == "glass")
		{
			const float c = std::fabs(dot(d, s.ng));
			const float f = .04f + .96f * std::pow(1 - c, 5.0f);
			const F3 through = Shade(o + d * (h.t + .002f), d, rng, depth, dist);
			F3 refl(.0f, .0f, .0f);
			if (depth == 0) refl = Shade(s.p + s.ng * .003f, d - s.ng * (2 * dot(d, s.ng)), rng, 1, dist);
			return through * F3(.88f, .93f, .925f) * (1 - f) + refl * f + s.E * F3(.016f, .020f, .020f);
		}
		if (dot(d, s.ng) > 0.02f && h.sphere < 0) return F3(0, 0, 0); // back side: solid matter
		if (s.emissive.x > 0) out = s.emissive;
		else
		{
			const F3 v = d * -1.0f;
			const F3 f0 = mix3(F3(.04f, .04f, .04f), s.base, s.metal);
			const F3 diff = s.base * (1 - s.metal);
			const float dirK = ClampT(1 + 2.5f * dot(s.n - s.ng * dot(s.n, s.ng), s.flow) + (dot(s.n, s.ng) - 1), .15f, 2.2f);
			float ao = s.ao;
			if (depth == 0)
			{
				// short range contact occlusion, stands in for SSAO
				const float r1 = 6.28318f * rng.F(), r2 = rng.F();
				const F3 t1 = norm(std::fabs(s.ng.x) < .8f ? cross(s.ng, F3(1, 0, 0)) : cross(s.ng, F3(0, 1, 0))), t2 = cross(s.ng, t1);
				const F3 ad = norm(t1 * (std::cos(r1) * std::sqrt(r2)) + t2 * (std::sin(r1) * std::sqrt(r2)) + s.ng * std::sqrt(1 - r2));
				Hit ah;
				if (Trace(s.p + s.ng * .004f, ad, .55f, ah, true, true)) ao *= .52f;
			}
			out = diff * s.E * (dirK * ao);
			out += Direct(s, v, rng, diff, f0, true);
			const float nv = sat(dot(s.n, v));
			const float gl = 1 - s.rough;
			const F3 F = f0 + (F3(MaxT(gl, f0.x), MaxT(gl, f0.y), MaxT(gl, f0.z)) - f0) * std::pow(1 - nv, 5.0f);
			const float fmax = MaxT(F.x, MaxT(F.y, F.z));
			if (depth < (s.m->mirror ? 2 : 1) && fmax > .02f && s.m->rough < .30f)
			{
				const float a = s.rough * s.rough;
				const float u1 = rng.F(), u2 = rng.F();
				const float ct = std::sqrt((1 - u1) / (1 + (a * a - 1) * u1)), st = std::sqrt(MaxT(0.0f, 1 - ct * ct)), ph = 6.28318f * u2;
				const F3 t1 = norm(std::fabs(s.n.x) < .8f ? cross(s.n, F3(1, 0, 0)) : cross(s.n, F3(0, 1, 0))), t2 = cross(s.n, t1);
				const F3 H = norm(t1 * (st * std::cos(ph)) + t2 * (st * std::sin(ph)) + s.n * ct);
				F3 rd = d - H * (2 * dot(d, H));
				if (dot(rd, s.ng) < .01f) rd = norm(rd + s.ng * (.02f - dot(rd, s.ng)));
				const F3 L = Shade(s.p + s.ng * .004f, norm(rd), rng, depth + 1, dist);
				const float cap = 30.0f;
				out += F3(MinT(L.x, cap), MinT(L.y, cap), MinT(L.z, cap)) * F * MixAo(ao, s.rough);
			}
			else out += BakedSpec(s, v, F, nv) * ao;
		}
		if (sc.fogDensity > 0)
		{
			const float f = 1 - std::exp(-(float)sc.fogDensity * h.t);
			out = mix3(out, F3(sc.fogColor), f);
		}
		return out;
	}
	static float MixAo(float ao, float rough) { return mixf(1.0f, ao, .4f + .6f * rough); }
};

// Filmic curve with the published UE4 default parameters (slope .88, toe .55, shoulder .26, white clip .04).
F3 Film(const F3& c)
{
	const F3 a(.6131f * c.x + .3395f * c.y + .0474f * c.z, .0702f * c.x + .9164f * c.y + .0134f * c.z, .0206f * c.x + .1096f * c.y + .8698f * c.z);
	const float Y = .2722f * a.x + .6741f * a.y + .0537f * a.z;
	F3 w = mix3(F3(Y, Y, Y), a, .96f);
	const float slope = .88f, toe = .55f, sh = .26f, bc = 0.f, wc = .04f;
	const float ts = 1 + bc - toe, ss = 1 + wc - sh;
	const float bt = (.18f + bc) / ts - 1;
	const float tm = std::log10(.18f) - .5f * std::log((1 + bt) / (1 - bt)) * (ts / slope);
	const float sm = (1 - toe) / slope - tm, shm = sh / slope - sm;
	F3 r;
	float* o = &r.x;
	for (int k = 0; k < 3; ++k)
	{
		const float l = std::log10(MaxT(w[k], 1e-10f));
		const float st = slope * (l + sm);
		const float tc = l < tm ? -bc + 2 * ts / (1 + std::exp(-2 * slope / ts * (l - tm))) : st;
		const float sc2 = l > shm ? 1 + wc - 2 * ss / (1 + std::exp(2 * slope / ss * (l - shm))) : st;
		float t = sat((l - tm) / (shm - tm));
		if (shm < tm) t = 1 - t;
		t = (3 - 2 * t) * t * t;
		o[k] = mixf(tc, sc2, t);
	}
	const float Y2 = .2722f * r.x + .6741f * r.y + .0537f * r.z;
	r = mix3(F3(Y2, Y2, Y2), r, .93f);
	return F3(MaxT(0.f, 1.7051f * r.x - .6218f * r.y - .0833f * r.z), MaxT(0.f, -.1303f * r.x + 1.1408f * r.y - .0105f * r.z), MaxT(0.f, -.0240f * r.x - .1290f * r.y + 1.1530f * r.z));
}

void Blur(std::vector<F3>& img, int w, int h, float sigma)
{
	const int r = MaxT(1, (int)(sigma * 2.6f));
	std::vector<float> k(r + 1);
	float s = 0;
	for (int i = 0; i <= r; ++i) { k[i] = std::exp(-.5f * i * i / (sigma * sigma)); s += i ? 2 * k[i] : k[i]; }
	for (int i = 0; i <= r; ++i) k[i] /= s;
	std::vector<F3> t(img.size());
	for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
	{
		F3 a = img[y * w + x] * k[0];
		for (int i = 1; i <= r; ++i) a += (img[y * w + ClampT(x - i, 0, w - 1)] + img[y * w + ClampT(x + i, 0, w - 1)]) * k[i];
		t[y * w + x] = a;
	}
	for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
	{
		F3 a = t[y * w + x] * k[0];
		for (int i = 1; i <= r; ++i) a += (t[ClampT(y - i, 0, h - 1) * w + x] + t[ClampT(y + i, 0, h - 1) * w + x]) * k[i];
		img[y * w + x] = a;
	}
}

F3 J3(const JsonValue& j, const F3& d) { const Vec3 v = j.V3(Vec3(d.x, d.y, d.z)); return F3(v); }

} // namespace

bool LoadMaterialLibrary(const std::string& root)
{
	gRoot = root;
	std::string s, err;
	if (!ReadFile(root + "/SourceAssets/materials.json", s)) return false;
	JsonValue j;
	if (!JsonValue::Parse(s.data(), s.size(), j, err)) return false;
	const JsonValue& m = j.Get("materials");
	for (size_t i = 0; i < m.keys.size(); ++i)
	{
		const JsonValue& q = m.items[i];
		MatVis v;
		v.kind = q.Get("kind").Str();
		v.tex = q.Get("tex").Str();
		v.overlay = q.Get("overlay").Str();
		v.floorTile = q.Get("floorTile").Str();
		v.tile = (float)q.Get("tile").Num(1);
		v.rough = (float)q.Get("rough").Num(.7);
		v.normal = (float)q.Get("normal").Num(1);
		v.metal = (float)q.Get("metal").Num(0);
		v.grout = (float)q.Get("grout").Num(.004);
		v.groutRough = (float)q.Get("groutRough").Num(.6);
		v.var = (float)q.Get("var").Num(.05);
		v.depth = (float)q.Get("depth").Num(2);
		v.tint = J3(q.Get("tint"), F3(1, 1, 1));
		v.albedo = J3(q.Get("albedo"), F3(.5f, .5f, .5f));
		v.emissive = J3(q.Get("emissive"), F3());
		v.groutColor = J3(q.Get("groutColor"), F3(.1f, .1f, .1f));
		v.deep = J3(q.Get("deep"), F3());
		v.absorb = J3(q.Get("absorb"), F3(1, 1, 1));
		v.mirror = q.Get("mirror").Flag();
		gLib[m.keys[i]] = v;
	}
	return true;
}

void RenderPreview(const PvScene& sc, int w, int h, int spp, std::vector<uint8_t>& rgb, int threads)
{
	Renderer r(sc);
	const float tx = std::tan((float)(sc.hfovDeg * .5 * kDeg));
	// the 16:9 horizontal angle is the reference, the vertical angle is kept for other aspects
	const float ty = tx * 9.0f / 16.0f;
	const float ax = ty * (float)w / (float)h;
	r.pixAngle = 2 * ty / (float)h;
	std::vector<F3> img(w * h);
	const F3 f(sc.fwd), rt(sc.right), up(sc.up), eye(sc.eye);
	std::atomic<int> next(0);
	std::vector<std::thread> ts;
	for (int t = 0; t < threads; ++t)
		ts.push_back(std::thread([&]() {
			for (;;)
			{
				const int y = next.fetch_add(1);
				if (y >= h) break;
				for (int x = 0; x < w; ++x)
				{
					F3 c;
					for (int s = 0; s < spp; ++s)
					{
						Rng rng((uint32_t)(y * w + x) * 131u + (uint32_t)s * 7919u);
						const float jx = (s + rng.F()) / spp, jy = rng.F();
						const float px = ((x + jx) / w * 2 - 1) * ax, py = (1 - (y + jy) / h * 2) * ty;
						F3 l = r.Shade(eye, norm(f + rt * px + up * py), rng, 0, 0);
						const float mx = MaxT(l.x, MaxT(l.y, l.z));
						if (mx > 24) l = l * (24 / mx);
						c += l;
					}
					img[y * w + x] = c * (1.0f / spp);
				}
			}
		}));
	for (size_t i = 0; i < ts.size(); ++i) ts[i].join();
	// Bloom at quarter size.
	const int bw = MaxT(1, w / 4), bh = MaxT(1, h / 4);
	std::vector<F3> b(bw * bh);
	for (int y = 0; y < bh; ++y) for (int x = 0; x < bw; ++x)
	{
		F3 a;
		for (int j = 0; j < 4; ++j) for (int i = 0; i < 4; ++i) a += img[MinT(h - 1, y * 4 + j) * w + MinT(w - 1, x * 4 + i)] * (1 / 16.0f);
		b[y * bw + x] = a * (float)sc.exposure;
	}
	std::vector<F3> b1 = b, b2 = b;
	Blur(b1, bw, bh, bw * .010f);
	Blur(b2, bw, bh, bw * .045f);
	rgb.resize(w * h * 3);
	for (int y = 0; y < h; ++y) for (int x = 0; x < w; ++x)
	{
		F3 c = img[y * w + x] * (float)sc.exposure;
		const float fx = ClampT((x + .5f) / 4 - .5f, 0.f, (float)bw - 1.001f), fy = ClampT((y + .5f) / 4 - .5f, 0.f, (float)bh - 1.001f);
		const int ix = (int)fx, iy = (int)fy;
		const float gx = fx - ix, gy = fy - iy;
		const int ix1 = MinT(ix + 1, bw - 1), iy1 = MinT(iy + 1, bh - 1);
		auto bl = [&](const std::vector<F3>& q) { return mix3(mix3(q[iy * bw + ix], q[iy * bw + ix1], gx), mix3(q[iy1 * bw + ix], q[iy1 * bw + ix1], gx), gy); };
		const float k = (float)sc.bloom;
		c = c * (1 - .16f * k) + bl(b1) * (.09f * k) + bl(b2) * (.07f * k);
		const float vx = (x + .5f) / w * 2 - 1, vy = (y + .5f) / h * 2 - 1;
		const float v2 = (vx * vx + vy * vy) * .5f;
		c = c * (1 - (float)sc.vignette * v2 * v2 * .9f);
		c = Film(c * F3(sc.tint));
		for (int q = 0; q < 3; ++q)
		{
			const float v = sat(c[q]);
			const float g = v <= .0031308f ? v * 12.92f : 1.055f * std::pow(v, 1 / 2.4f) - .055f;
			const float dth = (Renderer::Hash((float)x, (float)y * 1.37f + q) - .5f) / 255.0f;
			rgb[(y * w + x) * 3 + q] = (uint8_t)ClampT((int)((g + dth) * 255.0f + .5f), 0, 255);
		}
	}
}

bool WritePng(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb) { return stbi_write_png(path.c_str(), w, h, 3, rgb.data(), w * 3) != 0; }
bool WriteJpg(const std::string& path, int w, int h, const std::vector<uint8_t>& rgb, int q) { return stbi_write_jpg(path.c_str(), w, h, 3, rgb.data(), q) != 0; }
