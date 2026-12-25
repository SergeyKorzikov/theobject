// Offline light transport in R4. Radiance is integrated over the hemisphere of S3, so the result is a
// property of the hyperface and stays valid for every orientation of the section.
#include "tool.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <map>
#include <thread>
#include <xmmintrin.h>
#include <emmintrin.h>

using namespace to4;

namespace
{

struct Rng
{
	uint64_t s;
	explicit Rng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ULL + 0x1234567ULL) {}
	uint32_t U32()
	{
		s ^= s >> 12; s ^= s << 25; s ^= s >> 27;
		return (uint32_t)((s * 2685821657736338717ULL) >> 32);
	}
	float F() { return (float)(U32() >> 8) * (1.0f / 16777216.0f); }
};

struct P3 { float n[3], d; };

struct TracePiece
{
	float n[4], d;
	float t[3][4];
	float to[3];       // t_k . o
	int facet, mat;
	int first, count;  // side planes
	int sphere;
};

struct Node { float lo[4], hi[4]; int left, count; };

struct Tracer
{
	const World* w;
	std::vector<TracePiece> items;
	std::vector<P3> sides;
	std::vector<Node> nodes;
	std::vector<int> order;
	struct Sph { float c[4], r; int mat; };
	std::vector<Sph> spheres;

	struct Hit { float t; int item; int sphere; bool back; };

	void Build(const World& world)
	{
		w = &world;
		std::vector<Aabb4> boxes;
		for (size_t i = 0; i < world.pieces.size(); ++i)
		{
			const Piece& p = world.pieces[i];
			const Facet& f = world.facets[p.facet];
			const BodyDef& b = f.body >= 0 ? world.m.freeCells[f.body] : world.m.solids[~f.body];
			if (!b.light) continue;
			TracePiece t;
			for (int k = 0; k < 4; ++k) { t.n[k] = (float)f.n.v[k]; for (int j = 0; j < 3; ++j) t.t[j][k] = (float)f.t[j].v[k]; }
			t.d = (float)f.d;
			for (int j = 0; j < 3; ++j) t.to[j] = (float)f.t[j].Dot(f.o);
			t.facet = p.facet;
			t.mat = f.mat;
			t.sphere = -1;
			t.first = (int)sides.size();
			std::vector<Vec3> u(p.nv);
			Vec3 c;
			Aabb4 bx;
			for (int v = 0; v < p.nv; ++v)
			{
				const std::array<float, 4>& a = world.verts[p.vert + v];
				const Vec4 x(a[0], a[1], a[2], a[3]);
				bx.Add(x);
				const Vec4 r = x - f.o;
				u[v] = Vec3(r.Dot(f.t[0]), r.Dot(f.t[1]), r.Dot(f.t[2]));
				c += u[v];
			}
			c = c * (1.0 / p.nv);
			for (int fc = 0; fc < p.nf; ++fc)
			{
				std::vector<int> vs;
				for (int e = 0; e < p.ne; ++e)
				{
					const PieceEdge& pe = world.edges[p.edge + e];
					if (pe.f0 != fc && pe.f1 != fc) continue;
					if (std::find(vs.begin(), vs.end(), (int)pe.a) == vs.end()) vs.push_back(pe.a);
					if (std::find(vs.begin(), vs.end(), (int)pe.b) == vs.end()) vs.push_back(pe.b);
				}
				if (vs.size() < 3) continue;
				Vec3 best;
				for (size_t a = 1; a < vs.size(); ++a)
					for (size_t b2 = a + 1; b2 < vs.size(); ++b2)
					{
						const Vec3 cr = (u[vs[a]] - u[vs[0]]).Cross(u[vs[b2]] - u[vs[0]]);
						if (cr.Len2() > best.Len2()) best = cr;
					}
				if (best.Len() < 1e-14) continue;
				best = best.Unit();
				double d = best.Dot(u[vs[0]]);
				if (best.Dot(c) > d) { best = -best; d = -d; }
				P3 s;
				s.n[0] = (float)best.x; s.n[1] = (float)best.y; s.n[2] = (float)best.z;
				s.d = (float)d + 2e-5f;
				sides.push_back(s);
			}
			t.count = (int)sides.size() - t.first;
			items.push_back(t);
			boxes.push_back(bx);
		}
		for (size_t i = 0; i < world.m.spheres.size(); ++i)
		{
			Sph s;
			for (int k = 0; k < 4; ++k) s.c[k] = (float)world.m.spheres[i].c.v[k];
			s.r = (float)world.m.spheres[i].r;
			s.mat = world.m.spheres[i].mat;
			spheres.push_back(s);
		}
		std::vector<int> ids(items.size());
		for (size_t i = 0; i < ids.size(); ++i) ids[i] = (int)i;
		if (!ids.empty()) Split(ids, boxes, 0, (int)ids.size());
	}

	int Split(std::vector<int>& ids, const std::vector<Aabb4>& boxes, int first, int count)
	{
		const int id = (int)nodes.size();
		nodes.push_back(Node());
		Aabb4 bx, cb;
		for (int i = first; i < first + count; ++i) { bx.Add(boxes[ids[i]]); cb.Add(boxes[ids[i]].Center()); }
		Node n;
		for (int k = 0; k < 4; ++k) { n.lo[k] = (float)bx.lo.v[k] - 1e-3f; n.hi[k] = (float)bx.hi.v[k] + 1e-3f; }
		const Vec4 e = cb.Extent();
		int ax = 0;
		for (int k = 1; k < 4; ++k) if (e.v[k] > e.v[ax]) ax = k;
		if (count <= 2 || e.v[ax] < 1e-5)
		{
			n.left = ~(int)order.size();
			n.count = count;
			for (int i = first; i < first + count; ++i) order.push_back(ids[i]);
			nodes[id] = n;
			return id;
		}
		// Binned surface heuristic with a perimeter measure (sum of extents) is enough here.
		int mid = first + count / 2;
		{
			const int B = 12;
			double bestCost = 1e300;
			int bestAx = -1;
			double bestPos = 0;
			for (int a = 0; a < 4; ++a)
			{
				const double lo = cb.lo.v[a], hi = cb.hi.v[a];
				if (hi - lo < 1e-5) continue;
				Aabb4 bb[B];
				int cnt[B];
				for (int q = 0; q < B; ++q) cnt[q] = 0;
				for (int i = first; i < first + count; ++i)
				{
					const int q = ClampT((int)((boxes[ids[i]].Center().v[a] - lo) / (hi - lo) * B), 0, B - 1);
					bb[q].Add(boxes[ids[i]]);
					++cnt[q];
				}
				for (int q = 1; q < B; ++q)
				{
					Aabb4 l, r;
					int cl = 0, cr = 0;
					for (int z = 0; z < B; ++z)
					{
						if (!cnt[z]) continue;
						if (z < q) { l.Add(bb[z]); cl += cnt[z]; } else { r.Add(bb[z]); cr += cnt[z]; }
					}
					if (!cl || !cr) continue;
					const double cost = Measure(l) * cl + Measure(r) * cr;
					if (cost < bestCost) { bestCost = cost; bestAx = a; bestPos = lo + (hi - lo) * q / B; }
				}
			}
			if (bestAx >= 0)
			{
				std::vector<int>::iterator m = std::partition(ids.begin() + first, ids.begin() + first + count, [&](int i) { return boxes[i].Center().v[bestAx] < bestPos; });
				const int c = (int)(m - ids.begin()) - first;
				if (c > 0 && c < count) mid = first + c;
				else bestAx = -1;
			}
			if (bestAx < 0)
				std::nth_element(ids.begin() + first, ids.begin() + mid, ids.begin() + first + count, [&](int a, int b) { return boxes[a].Center().v[ax] < boxes[b].Center().v[ax]; });
		}
		n.left = Split(ids, boxes, first, mid - first);
		n.count = Split(ids, boxes, mid, first + count - mid);
		nodes[id] = n;
		return id;
	}
	static double Measure(const Aabb4& b)
	{
		const Vec4 e = b.Extent();
		return e.v[0] * e.v[1] * e.v[2] + e.v[0] * e.v[1] * e.v[3] + e.v[0] * e.v[2] * e.v[3] + e.v[1] * e.v[2] * e.v[3];
	}

	bool Trace(const float o[4], const float d[4], float tmax, Hit& h, bool any) const
	{
		h.t = tmax;
		h.item = -1;
		h.sphere = -1;
		h.back = false;
		const __m128 O = _mm_loadu_ps(o);
		float inv[4];
		for (int k = 0; k < 4; ++k) inv[k] = 1.0f / (std::fabs(d[k]) < 1e-12f ? (d[k] < 0 ? -1e-12f : 1e-12f) : d[k]);
		const __m128 I = _mm_loadu_ps(inv);
		int stack[96];
		int sp = 0;
		if (!nodes.empty()) stack[sp++] = 0;
		while (sp)
		{
			const Node& n = nodes[stack[--sp]];
			const __m128 a = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(n.lo), O), I);
			const __m128 b = _mm_mul_ps(_mm_sub_ps(_mm_loadu_ps(n.hi), O), I);
			__m128 mn = _mm_min_ps(a, b), mx = _mm_max_ps(a, b);
			mn = _mm_max_ps(mn, _mm_shuffle_ps(mn, mn, _MM_SHUFFLE(2, 3, 0, 1)));
			mn = _mm_max_ps(mn, _mm_shuffle_ps(mn, mn, _MM_SHUFFLE(1, 0, 3, 2)));
			mx = _mm_min_ps(mx, _mm_shuffle_ps(mx, mx, _MM_SHUFFLE(2, 3, 0, 1)));
			mx = _mm_min_ps(mx, _mm_shuffle_ps(mx, mx, _MM_SHUFFLE(1, 0, 3, 2)));
			const float t0 = _mm_cvtss_f32(mn), t1 = _mm_cvtss_f32(mx);
			if (t0 > t1 || t1 < 0.0f || t0 > h.t) continue;
			if (n.left >= 0)
			{
				if (sp < 94)
				{
					// Near child last so that it is visited first.
					const Node& l = nodes[n.left];
					const Node& r = nodes[n.count];
					float dl = 0, dr = 0;
					for (int k = 0; k < 4; ++k) { dl += (l.lo[k] + l.hi[k]) * d[k]; dr += (r.lo[k] + r.hi[k]) * d[k]; }
					if (dl < dr) { stack[sp++] = n.count; stack[sp++] = n.left; }
					else { stack[sp++] = n.left; stack[sp++] = n.count; }
				}
				continue;
			}
			for (int q = 0; q < n.count; ++q)
			{
				const int id = order[~n.left + q];
				const TracePiece& p = items[id];
				const float nd = p.n[0] * d[0] + p.n[1] * d[1] + p.n[2] * d[2] + p.n[3] * d[3];
				if (std::fabs(nd) < 1e-9f) continue;
				const float no = p.n[0] * o[0] + p.n[1] * o[1] + p.n[2] * o[2] + p.n[3] * o[3];
				const float t = (p.d - no) / nd;
				if (!(t > 1e-4f) || t >= h.t) continue;
				const float x[4] = {o[0] + d[0] * t, o[1] + d[1] * t, o[2] + d[2] * t, o[3] + d[3] * t};
				float u[3];
				for (int j = 0; j < 3; ++j) u[j] = p.t[j][0] * x[0] + p.t[j][1] * x[1] + p.t[j][2] * x[2] + p.t[j][3] * x[3] - p.to[j];
				bool in = true;
				for (int s = 0; s < p.count && in; ++s)
				{
					const P3& pl = sides[p.first + s];
					in = pl.n[0] * u[0] + pl.n[1] * u[1] + pl.n[2] * u[2] <= pl.d;
				}
				if (!in) continue;
				h.t = t;
				h.item = id;
				h.back = nd > 0.0f;
				if (any) return true;
			}
		}
		for (size_t i = 0; i < spheres.size(); ++i)
		{
			const Sph& s = spheres[i];
			float b = 0, c = -s.r * s.r;
			for (int k = 0; k < 4; ++k) { const float q = o[k] - s.c[k]; b += q * d[k]; c += q * q; }
			const float disc = b * b - c;
			if (disc <= 0.0f || c < 0.0f) continue;
			const float t = -b - std::sqrt(disc);
			if (t > 1e-4f && t < h.t) { h.t = t; h.item = -1; h.sphere = (int)i; h.back = false; if (any) return true; }
		}
		return h.item >= 0 || h.sphere >= 0;
	}
};

struct Emit { int facet; float n[4]; float o[4]; float t[3][4]; float lo[3], ext[3]; float L[3]; float vol; float c[4]; float rad; int first, count; float accept; };

struct Sample
{
	float x[4];     // position lifted from the face
	float n[4];     // shading normal (interpolated on curved surfaces)
	uint32_t node;  // global node index
	int facet;
};

struct Baker
{
	const World& w;
	Tracer tr;
	std::vector<uint32_t> start;        // first node per facet
	std::vector<float> D, I, I2;        // rgb per node
	std::vector<float> G, GD;           // gradient accumulators
	std::vector<uint8_t> valid;
	std::vector<Sample> samples;
	std::vector<Emit> emits;
	int threads;

	explicit Baker(const World& world) : w(world), threads(2) {}

	void Light(int facet, const float u[3], const std::vector<float>& buf, float rgb[3]) const
	{
		const Facet& f = w.facets[facet];
		int i0[3];
		float t[3];
		for (int k = 0; k < 3; ++k)
		{
			float g = (u[k] - f.gmin[k]) / f.gstep[k];
			g = ClampT(g, 0.0f, (float)(f.dim[k] - 1));
			int i = MinT((int)g, f.dim[k] - 2);
			i0[k] = i;
			t[k] = g - (float)i;
		}
		const float* b = &buf[(size_t)start[facet] * 3];
		const int sy = f.dim[0], sz = f.dim[0] * f.dim[1];
		rgb[0] = rgb[1] = rgb[2] = 0;
		for (int c = 0; c < 8; ++c)
		{
			const float wt = ((c & 1) ? t[0] : 1 - t[0]) * ((c & 2) ? t[1] : 1 - t[1]) * ((c & 4) ? t[2] : 1 - t[2]);
			const float* q = b + 3 * ((i0[0] + (c & 1)) + (i0[1] + ((c >> 1) & 1)) * sy + (i0[2] + ((c >> 2) & 1)) * sz);
			for (int k = 0; k < 3; ++k) rgb[k] += q[k] * wt;
		}
	}

	void PlaceSamples()
	{
		start.resize(w.facets.size());
		uint32_t n = 0;
		for (size_t i = 0; i < w.facets.size(); ++i)
		{
			const Facet& f = w.facets[i];
			if (f.grid != (int)i) continue;
			start[i] = n;
			n += (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
		}
		for (size_t i = 0; i < w.facets.size(); ++i) start[i] = start[w.facets[i].grid];
		D.assign((size_t)n * 3, 0.0f);
		I = D;
		I2 = D;
		G = D;
		GD = D;
		valid.assign(n, 0);
		std::vector<float> best(n, 1e30f);
		std::vector<std::array<float, 3>> pos(n);
		for (size_t q = 0; q < w.pieces.size(); ++q)
		{
			const Piece& p = w.pieces[q];
			const Facet& f = w.facets[p.facet];
			const MaterialDef& mt = w.m.materials[f.mat];
			if (mt.emissive.Len2() > 0.0) continue;
			std::vector<Vec3> u(p.nv);
			Vec3 lo(1e30, 1e30, 1e30), hi(-1e30, -1e30, -1e30), c;
			for (int v = 0; v < p.nv; ++v)
			{
				const std::array<float, 4>& a = w.verts[p.vert + v];
				const Vec4 r = Vec4(a[0], a[1], a[2], a[3]) - f.o;
				u[v] = Vec3(r.Dot(f.t[0]), r.Dot(f.t[1]), r.Dot(f.t[2]));
				c += u[v];
				for (int k = 0; k < 3; ++k) { lo[k] = MinT(lo[k], u[v][k]); hi[k] = MaxT(hi[k], u[v][k]); }
			}
			c = c * (1.0 / p.nv);
			std::vector<std::pair<Vec3, double>> pl;
			for (int fc = 0; fc < p.nf; ++fc)
			{
				std::vector<int> vs;
				for (int e = 0; e < p.ne; ++e)
				{
					const PieceEdge& pe = w.edges[p.edge + e];
					if (pe.f0 != fc && pe.f1 != fc) continue;
					vs.push_back(pe.a);
					vs.push_back(pe.b);
				}
				Vec3 bn;
				for (size_t a = 1; a < vs.size(); ++a)
					for (size_t b = a + 1; b < vs.size(); ++b)
					{
						const Vec3 cr = (u[vs[a]] - u[vs[0]]).Cross(u[vs[b]] - u[vs[0]]);
						if (cr.Len2() > bn.Len2()) bn = cr;
					}
				if (bn.Len() < 1e-14) continue;
				bn = bn.Unit();
				double d = bn.Dot(u[vs[0]]);
				if (bn.Dot(c) > d) { bn = -bn; d = -d; }
				pl.push_back(std::make_pair(bn, d));
			}
			int a0[3], a1[3];
			for (int k = 0; k < 3; ++k)
			{
				a0[k] = ClampT((int)std::floor((lo[k] - f.gmin[k]) / f.gstep[k] + 1e-4) , 0, f.dim[k] - 1);
				a1[k] = ClampT((int)std::ceil((hi[k] - f.gmin[k]) / f.gstep[k] - 1e-4) , 0, f.dim[k] - 1);
			}
			for (int z = a0[2]; z <= a1[2]; ++z)
				for (int y = a0[1]; y <= a1[1]; ++y)
					for (int x = a0[0]; x <= a1[0]; ++x)
					{
						const Vec3 g(f.gmin[0] + x * f.gstep[0], f.gmin[1] + y * f.gstep[1], f.gmin[2] + z * f.gstep[2]);
						Vec3 s = g;
						for (int it = 0; it < 12; ++it)
						{
							bool moved = false;
							for (size_t k = 0; k < pl.size(); ++k)
							{
								const double inset = MinT(0.02, 0.3 * (pl[k].second - pl[k].first.Dot(c)));
								const double v = pl[k].first.Dot(s) - (pl[k].second - inset);
								if (v > 1e-9) { s = s - pl[k].first * v; moved = true; }
							}
							if (!moved) break;
						}
						const float dist = (float)(s - g).Len2();
						const uint32_t id = start[p.facet] + (uint32_t)(x + y * f.dim[0] + z * f.dim[0] * f.dim[1]);
						if (dist < best[id])
						{
							best[id] = dist;
							pos[id][0] = (float)s.x; pos[id][1] = (float)s.y; pos[id][2] = (float)s.z;
							valid[id] = 1;
						}
					}
		}
		for (size_t i = 0; i < w.facets.size(); ++i)
		{
			const Facet& f = w.facets[i];
			if (f.grid != (int)i) continue;
			const uint32_t cnt = (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
			for (uint32_t k = 0; k < cnt; ++k)
			{
				if (!valid[start[i] + k]) continue;
				Sample s;
				const std::array<float, 3>& u = pos[start[i] + k];
				const Vec4 x = f.o + f.t[0] * u[0] + f.t[1] * u[1] + f.t[2] * u[2] + f.n * 0.004;
				Vec4 nn = f.n;
				if (f.smooth >= 0)
				{
					const SmoothDef& sd = w.m.smooths[f.smooth];
					// evaluate at the grid node itself so that neighbouring faces share edge normals
					const int ix = (int)(k % (uint32_t)f.dim[0]), iy = (int)((k / (uint32_t)f.dim[0]) % (uint32_t)f.dim[1]), iz = (int)(k / (uint32_t)(f.dim[0] * f.dim[1]));
					const Vec4 g = f.o + f.t[0] * (f.gmin[0] + ix * f.gstep[0]) + f.t[1] * (f.gmin[1] + iy * f.gstep[1]) + f.t[2] * (f.gmin[2] + iz * f.gstep[2]) - sd.c;
					Vec4 q;
					for (int a = 0; a < sd.axes; ++a) q += sd.a[a] * (g.Dot(sd.a[a]) / (sd.r[a] * sd.r[a]));
					q = (q * sd.sign).Unit();
					if (q.Dot(f.n) > 0.6) nn = q;
				}
				for (int c = 0; c < 4; ++c) { s.x[c] = (float)x.v[c]; s.n[c] = (float)nn.v[c]; }
				s.node = start[i] + k;
				s.facet = (int)i;
				samples.push_back(s);
			}
		}
	}

	void CollectEmitters()
	{
		for (size_t i = 0; i < tr.items.size(); ++i)
		{
			const TracePiece& t = tr.items[i];
			const MaterialDef& m = w.m.materials[t.mat];
			if (m.emissive.Len2() <= 0.0) continue;
			Emit e;
			const Facet& f = w.facets[t.facet];
			e.facet = t.facet;
			for (int k = 0; k < 4; ++k) { e.n[k] = t.n[k]; e.o[k] = (float)f.o.v[k]; for (int j = 0; j < 3; ++j) e.t[j][k] = t.t[j][k]; }
			e.first = t.first;
			e.count = t.count;
			Vec3 lo(1e30, 1e30, 1e30), hi(-1e30, -1e30, -1e30);
			// bounds from the side planes: re-derive from the piece vertices
			for (size_t q = 0; q < w.pieces.size(); ++q) (void)q;
			emitPiece.push_back((int)i);
			const Piece& p = w.pieces[pieceOf[i]];
			Poly3 dummy;
			for (int v = 0; v < p.nv; ++v)
			{
				const std::array<float, 4>& a = w.verts[p.vert + v];
				const Vec4 r = Vec4(a[0], a[1], a[2], a[3]) - f.o;
				for (int k = 0; k < 3; ++k) { const double u = r.Dot(f.t[k]); lo[k] = MinT(lo[k], u); hi[k] = MaxT(hi[k], u); }
			}
			double bv = 1.0;
			for (int k = 0; k < 3; ++k) { e.lo[k] = (float)lo[k]; e.ext[k] = (float)(hi[k] - lo[k]); bv *= hi[k] - lo[k]; }
			// acceptance ratio by a fixed lattice
			int in = 0, tot = 0;
			for (int a = 0; a < 12; ++a) for (int b = 0; b < 12; ++b) for (int c = 0; c < 12; ++c)
			{
				const float u[3] = {e.lo[0] + e.ext[0] * (a + .5f) / 12, e.lo[1] + e.ext[1] * (b + .5f) / 12, e.lo[2] + e.ext[2] * (c + .5f) / 12};
				++tot;
				if (Inside(e, u)) ++in;
			}
			e.accept = MaxT(0.02f, (float)in / (float)tot);
			e.vol = (float)(bv * e.accept);
			const Vec4 ctr = f.o + f.t[0] * ((lo.x + hi.x) * .5) + f.t[1] * ((lo.y + hi.y) * .5) + f.t[2] * ((lo.z + hi.z) * .5);
			for (int k = 0; k < 4; ++k) e.c[k] = (float)ctr.v[k];
			e.rad = 0.5f * std::sqrt(e.ext[0] * e.ext[0] + e.ext[1] * e.ext[1] + e.ext[2] * e.ext[2]);
			e.L[0] = (float)m.emissive.x; e.L[1] = (float)m.emissive.y; e.L[2] = (float)m.emissive.z;
			if (e.vol > 1e-7f) emits.push_back(e);
		}
	}
	std::vector<int> emitPiece, pieceOf;

	bool Inside(const Emit& e, const float u[3]) const
	{
		for (int s = 0; s < e.count; ++s)
		{
			const P3& pl = tr.sides[e.first + s];
			if (pl.n[0] * u[0] + pl.n[1] * u[1] + pl.n[2] * u[2] > pl.d) return false;
		}
		return true;
	}

	// Direct light of luminous faces at a point. Adds normalised irradiance and its tangential gradient.
	// Neighbouring nodes use the same pattern of points on an emitter: what is left of the error changes smoothly along a
	// surface and does not turn into spots.
	void Direct(const float x[4], const float n[4], int budget, Rng& rng, float out[3], float grad[4]) const
	{
		struct C { int e; float w; };
		C cand[512];
		int nc = 0;
		float total = 0;
		for (size_t i = 0; i < emits.size(); ++i)
		{
			const Emit& e = emits[i];
			float r2 = 0, cx = 0, cl = 0;
			for (int k = 0; k < 4; ++k) { const float q = e.c[k] - x[k]; r2 += q * q; cx += q * n[k]; cl -= q * e.n[k]; }
			if (cx < -e.rad || cl < -e.rad * 0.5f) continue;
			const float r = std::sqrt(r2);
			const float eff = MaxT(r - 0.5f * e.rad, 0.35f * e.rad + 0.15f);
			const float wt = e.vol * (e.L[0] + e.L[1] + e.L[2]) / (eff * eff * eff) * MinT(1.0f, (cx + e.rad) / (r + 1e-3f) + 0.05f);
			if (wt < 2e-4f) continue;
			if (nc < 512) { cand[nc].e = (int)i; cand[nc].w = wt; ++nc; total += wt; }
		}
		if (!nc) return;
		const float norm = 3.0f / (4.0f * 3.14159265f);
		for (int c = 0; c < nc; ++c)
		{
			const Emit& e = emits[cand[c].e];
			const float share = (float)budget * cand[c].w / total;
			const int cnt = MaxT(1, (int)(share + 0.5f));
			float scale = 1.0f / (float)cnt;
			// only sources that hardly matter are left to chance
			if (share < kRare) { const float keep = share / kRare; if (rng.F() > keep) continue; scale = 1.0f / keep; }
			// rank-1 lattice with a shift that belongs to the emitter
			Rng own((uint64_t)cand[c].e * 977 + 5);
			const float s0 = own.F(), s1 = own.F(), s2 = own.F();
			int made = 0, tries = 0;
			while (made < cnt && tries < cnt * 60)
			{
				const float a = (float)tries;
				++tries;
				float q0 = s0 + a * 0.8191725134f, q1 = s1 + a * 0.6710436067f, q2 = s2 + a * 0.5497004779f;
				q0 -= std::floor(q0); q1 -= std::floor(q1); q2 -= std::floor(q2);
				const float u[3] = {e.lo[0] + e.ext[0] * q0, e.lo[1] + e.ext[1] * q1, e.lo[2] + e.ext[2] * q2};
				if (e.accept < 0.999f && !Inside(e, u)) continue;
				++made;
				float y[4], d[4], r2 = 0;
				for (int k = 0; k < 4; ++k)
				{
					y[k] = e.o[k] + e.t[0][k] * u[0] + e.t[1][k] * u[1] + e.t[2][k] * u[2];
					d[k] = y[k] - x[k];
					r2 += d[k] * d[k];
				}
				const float r = std::sqrt(r2);
				if (r <= kNear) continue; // close faces are integrated by Near()
				float cx = 0, cl = 0;
				for (int k = 0; k < 4; ++k) { d[k] /= r; cx += d[k] * n[k]; cl -= d[k] * e.n[k]; }
				if (cx <= 0.0f || cl <= 0.0f) continue;
				Tracer::Hit h;
				if (tr.Trace(x, d, r * 0.9995f - 2e-3f, h, true)) continue;
				const float g = norm * e.vol * cx * cl / (r * r * r) * scale;
				for (int k = 0; k < 3; ++k) out[k] += g * e.L[k];
				const float l = g * (e.L[0] * .3f + e.L[1] * .55f + e.L[2] * .15f) / MaxT(cx, 0.4f);
				for (int k = 0; k < 4; ++k) grad[k] += l * d[k];
			}
		}
	}

	// The same direct light restricted to distances below kNear, where area sampling of a long thin source is useless:
	// cosine distributed rays of the hemisphere of S3 see it at its true angular size.
	static constexpr float kNear = 1.0f;
	static constexpr float kRare = 0.12f;
	void Near(const float x[4], const float fr[3][4], const float n[4], const float ng[4], int rays, float out[3], float grad[4]) const
	{
		bool close = false;
		for (size_t i = 0; i < emits.size() && !close; ++i)
		{
			float r2 = 0;
			for (int k = 0; k < 4; ++k) { const float q = emits[i].c[k] - x[k]; r2 += q * q; }
			const float reach = emits[i].rad + kNear;
			close = r2 < reach * reach;
		}
		if (!close) return;
		const float s0 = 0.31f, s1 = 0.57f, s2 = 0.83f;
		int used = 0;
		float sum[3] = {0, 0, 0}, g[4] = {0, 0, 0, 0};
		for (int r = 0; r < rays; ++r)
		{
			float d[4], up;
			Cosine(s0 + r * 0.8191725134f, s1 + r * 0.6710436067f, s2 + r * 0.5497004779f, fr, n, d, up);
			float below = 0;
			for (int k = 0; k < 4; ++k) below += d[k] * ng[k];
			if (below <= 0.0f) continue;
			++used;
			Tracer::Hit h;
			if (!tr.Trace(x, d, kNear, h, false) || h.back || h.sphere >= 0) continue;
			const Vec3& e = w.m.materials[tr.items[h.item].mat].emissive;
			if (e.x + e.y + e.z <= 0.0) continue;
			sum[0] += (float)e.x; sum[1] += (float)e.y; sum[2] += (float)e.z;
			const float l = (float)(e.x * .3 + e.y * .55 + e.z * .15) / MaxT(up, 0.4f);
			for (int k = 0; k < 4; ++k) g[k] += l * d[k];
		}
		if (!used) return;
		for (int k = 0; k < 3; ++k) out[k] += sum[k] / (float)used;
		for (int k = 0; k < 4; ++k) grad[k] += g[k] / (float)used;
	}

	// Uniform point of the unit ball lifted to S3: cosine weighted direction of the hemisphere in R4.
	static void Cosine(float q0, float q1, float q2, const float fr[3][4], const float n[4], float d[4], float& up)
	{
		q0 -= std::floor(q0); q1 -= std::floor(q1); q2 -= std::floor(q2);
		const float rad = std::cbrt(q0), cz = 1.0f - 2.0f * q1, sz = std::sqrt(MaxT(0.0f, 1.0f - cz * cz)), ph = 6.2831853f * q2;
		const float bx = rad * sz * std::cos(ph), by = rad * sz * std::sin(ph), bz = rad * cz;
		up = std::sqrt(MaxT(1e-6f, 1.0f - rad * rad));
		for (int k = 0; k < 4; ++k) d[k] = fr[0][k] * bx + fr[1][k] * by + fr[2][k] * bz + n[k] * up;
	}

	static void Frame(const Facet& f, const float n[4], float fr[3][4])
	{
		if (f.smooth >= 0)
		{
			// the shortest turn that brings the pole to the normal carries the fixed axes along
			static const float pole[4] = {0.31f, -0.64f, 0.48f, 0.515f};
			float p[4], l = 0, c = 0;
			for (int k = 0; k < 4; ++k) l += pole[k] * pole[k];
			l = 1.0f / std::sqrt(l);
			for (int k = 0; k < 4; ++k) { p[k] = pole[k] * l; c += p[k] * n[k]; }
			if (c > -0.98f)
			{
				// tangent axes at the pole
				float a[3][4];
				for (int j = 0; j < 3; ++j)
				{
					for (int k = 0; k < 4; ++k) a[j][k] = (k == j ? 1.0f : 0.0f);
					float d = p[j];
					for (int k = 0; k < 4; ++k) a[j][k] -= p[k] * d;
					for (int q = 0; q < j; ++q) { d = 0; for (int k = 0; k < 4; ++k) d += a[j][k] * a[q][k]; for (int k = 0; k < 4; ++k) a[j][k] -= a[q][k] * d; }
					d = 0;
					for (int k = 0; k < 4; ++k) d += a[j][k] * a[j][k];
					d = 1.0f / std::sqrt(d);
					for (int k = 0; k < 4; ++k) a[j][k] *= d;
					// rotation in the plane (p, n): v - (v.n)/(1+c) (p+n) for v orthogonal to p
					float vn = 0;
					for (int k = 0; k < 4; ++k) vn += a[j][k] * n[k];
					for (int k = 0; k < 4; ++k) fr[j][k] = a[j][k] - vn / (1.0f + c) * (p[k] + n[k]);
				}
				return;
			}
		}
		for (int j = 0; j < 3; ++j)
		{
			float dn = 0;
			for (int k = 0; k < 4; ++k) dn += (float)f.t[j].v[k] * n[k];
			for (int k = 0; k < 4; ++k) fr[j][k] = (float)f.t[j].v[k] - n[k] * dn;
			for (int q = 0; q < j; ++q) { float c = 0; for (int k = 0; k < 4; ++k) c += fr[j][k] * fr[q][k]; for (int k = 0; k < 4; ++k) fr[j][k] -= fr[q][k] * c; }
			float l = 0;
			for (int k = 0; k < 4; ++k) l += fr[j][k] * fr[j][k];
			l = 1.0f / std::sqrt(MaxT(l, 1e-12f));
			for (int k = 0; k < 4; ++k) fr[j][k] *= l;
		}
	}

	// Runtime (dynamic) lights, only used for their first bounce.
	void Dynamic(const float x[4], const float n[4], float out[3]) const
	{
		for (size_t i = 0; i < w.m.lights.size(); ++i)
		{
			const LightDef& l = w.m.lights[i];
			float d[4], r2 = 0;
			for (int k = 0; k < 4; ++k) { d[k] = (float)l.c.v[k] - x[k]; r2 += d[k] * d[k]; }
			const float r = std::sqrt(r2);
			if (r > l.radius || r < 1e-3f) continue;
			float c = 0, sc = 0;
			for (int k = 0; k < 4; ++k) { d[k] /= r; c += d[k] * n[k]; sc -= d[k] * (float)l.dir.v[k]; }
			if (c <= 0.0f) continue;
			float att = (float)(l.candela / MaxT(0.01f, r2));
			const float fr = r / (float)l.radius;
			att *= ClampT(1.0f - fr * fr * fr * fr, 0.0f, 1.0f) * ClampT(1.0f - fr * fr * fr * fr, 0.0f, 1.0f);
			if (l.dir.Len2() > 0.5)
			{
				const float ci = std::cos((float)(l.inner * kDeg)), co = std::cos((float)(l.outer * kDeg));
				const float q = ClampT((sc - co) / MaxT(1e-4f, ci - co), 0.0f, 1.0f);
				att *= q * q;
			}
			if (att <= 1e-5f) continue;
			Tracer::Hit h;
			if (tr.Trace(x, d, r - 0.02f, h, true)) continue;
			const float g = att * c / 3.14159265f;
			out[0] += g * (float)l.color.x; out[1] += g * (float)l.color.y; out[2] += g * (float)l.color.z;
		}
	}

	template <class F> void Parallel(size_t n, const F& fn)
	{
		std::atomic<size_t> next(0);
		std::vector<std::thread> ts;
		for (int t = 0; t < threads; ++t)
			ts.push_back(std::thread([&]() {
				for (;;)
				{
					const size_t a = next.fetch_add(256);
					if (a >= n) break;
					const size_t b = MinT(n, a + 256);
					for (size_t i = a; i < b; ++i) fn(i);
				}
			}));
		for (size_t t = 0; t < ts.size(); ++t) ts[t].join();
	}

	void Radiance(const Tracer::Hit& h, const float o[4], const float d[4], const std::vector<float>& total, float L[3]) const
	{
		L[0] = L[1] = L[2] = 0;
		if (h.back) return;
		float x[4];
		for (int k = 0; k < 4; ++k) x[k] = o[k] + d[k] * h.t;
		if (h.sphere >= 0)
		{
			const MaterialDef& m = w.m.materials[tr.spheres[h.sphere].mat];
			for (int k = 0; k < 3; ++k) L[k] = 0.25f * (float)m.albedo[k];
			return;
		}
		const TracePiece& p = tr.items[h.item];
		const MaterialDef& m = w.m.materials[p.mat];
		if (m.emissive.Len2() > 0.0) return; // sampled explicitly
		float u[3];
		for (int j = 0; j < 3; ++j) u[j] = p.t[j][0] * x[0] + p.t[j][1] * x[1] + p.t[j][2] * x[2] + p.t[j][3] * x[3] - p.to[j];
		float e[3];
		Light(p.facet, u, total, e);
		for (int k = 0; k < 3; ++k) L[k] = e[k] * (float)m.albedo[k];
	}

	void DirectNode(const Sample& s, int nee)
	{
		const Facet& f = w.facets[s.facet];
		const float* n = s.n;
		Rng rng(s.node + 77);
		float g[4] = {0, 0, 0, 0};
		Direct(s.x, n, nee, rng, &D[(size_t)s.node * 3], g);
		float fr[3][4], ng[4];
		Frame(f, n, fr);
		for (int k = 0; k < 4; ++k) ng[k] = (float)f.n.v[k];
		Near(s.x, fr, n, ng, MaxT(512, nee * 8), &D[(size_t)s.node * 3], g);
		for (int j = 0; j < 3; ++j)
		{
			float q = 0;
			for (int k = 0; k < 4; ++k) q += g[k] * (float)f.t[j].v[k];
			GD[(size_t)s.node * 3 + j] = q;
		}
	}

	// One bounce: what every node receives from the surfaces that carry the light `total`. The last one also finds directions.
	void Gather(const std::vector<float>& total, int b, int nr, bool last)
	{
		std::fill(I2.begin(), I2.end(), 0.0f);
		Parallel(samples.size(), [&](size_t i) {
			const Sample& s = samples[i];
			const Facet& f = w.facets[s.facet];
			Rng rng(1000003ULL * (uint64_t)(b + 1));
			float sum[3] = {0, 0, 0}, g[4] = {0, 0, 0, 0};
			const float s0 = rng.F(), s1 = rng.F(), s2 = rng.F();
			float fr[3][4];
			Frame(f, s.n, fr);
			int used = 0;
			for (int r = 0; r < nr; ++r)
			{
				float d[4], up, below = 0;
				Cosine(s0 + r * 0.8191725134f, s1 + r * 0.6710436067f, s2 + r * 0.5497004779f, fr, s.n, d, up);
				for (int k = 0; k < 4; ++k) below += d[k] * (float)f.n.v[k];
				if (below <= 0.0f) continue; // behind the flat facet that stands in for the curve
				++used;
				Tracer::Hit h;
				if (!tr.Trace(s.x, d, 1e6f, h, false)) continue;
				float L[3];
				Radiance(h, s.x, d, total, L);
				for (int k = 0; k < 3; ++k) sum[k] += L[k];
				if (last)
				{
					const float l = (L[0] * .3f + L[1] * .55f + L[2] * .15f) / MaxT(up, 0.4f);
					for (int j = 0; j < 3; ++j) for (int k = 0; k < 4; ++k) g[j] += l * d[k] * (float)f.t[j].v[k];
				}
			}
			for (int k = 0; k < 3; ++k) I2[(size_t)s.node * 3 + k] = sum[k] / (float)MaxT(used, 1);
			if (last) for (int k = 0; k < 3; ++k) G[(size_t)s.node * 3 + k] = g[k] / (float)MaxT(used, 1);
		});
		Weld(I2);
		SmoothCurves(I2, 3);
		Fill(I2, 2);
		if (last) Fill(G, 2);
		I.swap(I2);
	}

	void Run(int nee, int rays, int bounces, double& seconds)
	{
		BuildWelds();
		(void)seconds;
		std::vector<float> dyn((size_t)D.size(), 0.0f);
		Parallel(samples.size(), [&](size_t i) {
			DirectNode(samples[i], nee);
			if (!w.m.lights.empty()) Dynamic(samples[i].x, samples[i].n, &dyn[(size_t)samples[i].node * 3]);
		});
		Fill(D, 1);
		Fill(GD, 0);
		Fill(dyn, 0);
		std::vector<float> total(D.size());
		for (int b = 0; b < bounces; ++b)
		{
			const bool last = b == bounces - 1;
			for (size_t i = 0; i < total.size(); ++i) total[i] = D[i] + I[i] + dyn[i];
			Gather(total, b, last ? rays : MaxT(24, rays / 4), last);
		}
	}

	// New light for the nodes with a weight above zero; everything that they see keeps the finished light `total`, which is
	// updated by the weights. flow: main direction of the light on the axes of the facet, as it is stored.
	void Regather(const std::vector<float>& weight, std::vector<float>& total, std::vector<float>& flow, int nee, int rays)
	{
		std::vector<float> dyn(total.size(), 0.0f);
		if (!w.m.lights.empty())
		{
			BuildWelds();
			Parallel(samples.size(), [&](size_t i) { Dynamic(samples[i].x, samples[i].n, &dyn[(size_t)samples[i].node * 3]); });
			Fill(dyn, 0);
		}
		std::vector<Sample> part;
		std::fill(valid.begin(), valid.end(), (uint8_t)0);
		for (size_t i = 0; i < samples.size(); ++i) if (weight[samples[i].node] > 0.0f) { part.push_back(samples[i]); valid[samples[i].node] = 1; }
		samples.swap(part);
		BuildWelds();
		Parallel(samples.size(), [&](size_t i) { DirectNode(samples[i], nee); });
		Fill(D, 1);
		Fill(GD, 0);
		const std::vector<float> old = total, oldFlow = flow;
		std::vector<float> seen(total.size());
		for (int b = 0; b < 3; ++b)
		{
			for (size_t i = 0; i < seen.size(); ++i) seen[i] = total[i] + dyn[i];
			Gather(seen, b, b == 2 ? rays : MaxT(24, rays / 4), b == 2);
			for (size_t i = 0; i < weight.size(); ++i)
			{
				if (weight[i] <= 0.0f) continue;
				float e[3];
				for (int k = 0; k < 3; ++k) { e[k] = D[i * 3 + k] + I[i * 3 + k]; total[i * 3 + k] = old[i * 3 + k] + (e[k] - old[i * 3 + k]) * weight[i]; }
				if (b != 2) continue;
				float q[3];
				Flow(e, &G[i * 3], &GD[i * 3], q);
				for (int k = 0; k < 3; ++k) flow[i * 3 + k] = oldFlow[i * 3 + k] + (q[k] - oldFlow[i * 3 + k]) * weight[i];
			}
		}
	}

	static void Flow(const float e[3], const float g[3], const float gd[3], float q[3])
	{
		const float lum = e[0] * .3f + e[1] * .55f + e[2] * .15f + 1e-5f;
		float l = 0;
		for (int j = 0; j < 3; ++j) { q[j] = (g[j] + gd[j]) / lum / 2.5f; l += q[j] * q[j]; }
		l = std::sqrt(l);
		if (l > 1.0f) for (int j = 0; j < 3; ++j) q[j] /= l;
	}

	void BuildWelds()
	{
		std::map<std::array<int, 4>, std::vector<std::pair<uint32_t, int>>> at;
		for (size_t fi = 0; fi < w.facets.size(); ++fi)
		{
			const Facet& f = w.facets[fi];
			if (f.smooth < 0) continue;
			for (int iz = 0; iz < f.dim[2]; ++iz) for (int iy = 0; iy < f.dim[1]; ++iy) for (int ix = 0; ix < f.dim[0]; ++ix)
			{
				const uint32_t node = start[fi] + (uint32_t)(ix + f.dim[0] * (iy + f.dim[1] * iz));
				if (!valid[node]) continue;
				const Vec4 p = f.o + f.t[0] * (f.gmin[0] + ix * f.gstep[0]) + f.t[1] * (f.gmin[1] + iy * f.gstep[1]) + f.t[2] * (f.gmin[2] + iz * f.gstep[2]);
				std::array<int, 4> key;
				for (int k = 0; k < 4; ++k) key[k] = (int)std::floor(p.v[k] * 100.0 + .5);
				at[key].push_back(std::make_pair(node, (int)fi));
			}
		}
		welds.clear();
		weldFacet.clear();
		for (std::map<std::array<int, 4>, std::vector<std::pair<uint32_t, int>>>::iterator it = at.begin(); it != at.end(); ++it)
		{
			if (it->second.size() < 2) continue;
			std::vector<uint32_t> g;
			std::vector<int> gf;
			const Vec4 n0 = w.facets[it->second[0].second].n;
			for (size_t i = 0; i < it->second.size(); ++i) if (w.facets[it->second[i].second].n.Dot(n0) > .7) { g.push_back(it->second[i].first); gf.push_back(it->second[i].second); }
			if (g.size() > 1) { welds.push_back(g); weldFacet.push_back(gf); }
		}
	}
	// Averages along a curved surface, whose segments are only two nodes wide and share their edges.
	void SmoothCurves(std::vector<float>& buf, int times) const
	{
		std::vector<float> next(welds.size() * 3);
		for (int it = 0; it < times; ++it)
		{
			for (size_t i = 0; i < welds.size(); ++i)
			{
				float s[3] = {0, 0, 0}, c = 0;
				for (size_t j = 0; j < welds[i].size(); ++j)
				{
					const uint32_t node = welds[i][j];
					const Facet& f = w.facets[weldFacet[i][j]];
					const uint32_t k0 = node - start[weldFacet[i][j]];
					const int st[3] = {1, f.dim[0], f.dim[0] * f.dim[1]};
					for (int ax = 0; ax < 3; ++ax)
					{
						if (f.dim[ax] != 2) continue;
						const int at = (int)((k0 / (uint32_t)st[ax]) % 2u);
						const uint32_t o = at ? node - (uint32_t)st[ax] : node + (uint32_t)st[ax];
						if (!valid[o]) continue;
						for (int k = 0; k < 3; ++k) s[k] += buf[(size_t)o * 3 + k];
						c += 1;
					}
				}
				const float* v = &buf[(size_t)welds[i][0] * 3];
				for (int k = 0; k < 3; ++k) next[i * 3 + k] = c > 0 ? 0.5f * v[k] + 0.5f * s[k] / c : v[k];
			}
			for (size_t i = 0; i < welds.size(); ++i)
				for (size_t j = 0; j < welds[i].size(); ++j)
					for (int k = 0; k < 3; ++k) buf[(size_t)welds[i][j] * 3 + k] = next[i * 3 + k];
		}
	}
	void Weld(std::vector<float>& buf) const
	{
		for (size_t i = 0; i < welds.size(); ++i)
			for (int k = 0; k < 3; ++k)
			{
				float s = 0;
				for (size_t j = 0; j < welds[i].size(); ++j) s += buf[(size_t)welds[i][j] * 3 + k];
				s /= (float)welds[i].size();
				for (size_t j = 0; j < welds[i].size(); ++j) buf[(size_t)welds[i][j] * 3 + k] = s;
			}
	}
	std::vector<std::vector<uint32_t>> welds;
	std::vector<std::vector<int>> weldFacet;

	// Blur inside the hyperface and dilate into nodes without geometry.
	void Fill(std::vector<float>& buf, int blur)
	{
		Weld(buf);
		Parallel(w.facets.size(), [&](size_t fi) {
			const Facet& f = w.facets[fi];
			if (f.grid != (int)fi) return;
			const int nx = f.dim[0], ny = f.dim[1], nz = f.dim[2];
			const int cnt = nx * ny * nz;
			float* p = &buf[(size_t)start[fi] * 3];
			const uint8_t* v = &valid[start[fi]];
			std::vector<float> tmp(cnt * 3);
			for (int it = 0; it < blur; ++it)
			{
				for (int ax = 0; ax < 3; ++ax)
				{
					const int st = ax == 0 ? 1 : (ax == 1 ? nx : nx * ny);
					const int len = f.dim[ax];
					if (f.smooth >= 0 && len == 2) continue; // edge values are shared with the neighbouring segment
					for (int i = 0; i < cnt; ++i)
					{
						const int c = (i / st) % len;
						float w0 = v[i] ? 2.0f : 0.0f, s[3] = {p[i * 3] * w0, p[i * 3 + 1] * w0, p[i * 3 + 2] * w0};
						if (c > 0 && v[i - st]) { for (int k = 0; k < 3; ++k) s[k] += p[(i - st) * 3 + k]; w0 += 1; }
						if (c < len - 1 && v[i + st]) { for (int k = 0; k < 3; ++k) s[k] += p[(i + st) * 3 + k]; w0 += 1; }
						for (int k = 0; k < 3; ++k) tmp[i * 3 + k] = v[i] && w0 > 0 ? s[k] / w0 : p[i * 3 + k];
					}
					std::memcpy(p, tmp.data(), sizeof(float) * cnt * 3);
				}
			}
			std::vector<uint8_t> have(v, v + cnt), nxt;
			for (int it = 0; it < 64; ++it)
			{
				bool miss = false, changed = false;
				nxt = have;
				for (int i = 0; i < cnt; ++i)
				{
					if (have[i]) continue;
					miss = true;
					float s[3] = {0, 0, 0}, c = 0;
					for (int ax = 0; ax < 3; ++ax)
					{
						const int st = ax == 0 ? 1 : (ax == 1 ? nx : nx * ny);
						const int q = (i / st) % f.dim[ax];
						if (q > 0 && have[i - st]) { for (int k = 0; k < 3; ++k) s[k] += p[(i - st) * 3 + k]; c += 1; }
						if (q < f.dim[ax] - 1 && have[i + st]) { for (int k = 0; k < 3; ++k) s[k] += p[(i + st) * 3 + k]; c += 1; }
					}
					if (c > 0) { for (int k = 0; k < 3; ++k) p[i * 3 + k] = s[k] / c; nxt[i] = 1; changed = true; }
				}
				have.swap(nxt);
				if (!miss || !changed) break;
			}
		});
	}

	void Probe(const Vec4& c, double off, int rays, const std::vector<float>& total, Vec3 out[8])
	{
		for (int s = 0; s < 8; ++s)
		{
			float n[4] = {0, 0, 0, 0};
			n[s / 2] = (s & 1) ? 1.0f : -1.0f;
			float x[4];
			for (int k = 0; k < 4; ++k) x[k] = (float)(c.v[k] + n[k] * off);
			Rng rng(991 + s);
			float e[3] = {0, 0, 0}, g[4];
			Direct(x, n, rays, rng, e, g);
			const Mat4 fr = FrameFromDirection(Vec4(n[0], n[1], n[2], n[3]));
			float sum[3] = {0, 0, 0};
			for (int r = 0; r < rays; ++r)
			{
				const float rad = std::cbrt(rng.F()), cz = 1 - 2 * rng.F(), sz = std::sqrt(MaxT(0.0f, 1 - cz * cz)), ph = 6.2831853f * rng.F();
				const float b[3] = {rad * sz * std::cos(ph), rad * sz * std::sin(ph), rad * cz};
				const float up = std::sqrt(MaxT(1e-6f, 1 - rad * rad));
				float d[4];
				for (int k = 0; k < 4; ++k) d[k] = (float)(fr.c[0].v[k] * up + fr.c[1].v[k] * b[0] + fr.c[2].v[k] * b[1] + fr.c[3].v[k] * b[2]);
				Tracer::Hit h;
				if (!tr.Trace(x, d, 1e6f, h, false)) continue;
				float L[3];
				Radiance(h, x, d, total, L);
				for (int k = 0; k < 3; ++k) sum[k] += L[k];
			}
			out[s] = Vec3(e[0] + sum[0] / rays, e[1] + sum[1] / rays, e[2] + sum[2] / rays);
		}
	}
};

} // namespace

// Smooth deterministic noise in R4, about +-1.
static float Macro(const Vec4& x, double scale)
{
	double r = 0.0;
	int b[4];
	double f[4];
	for (int k = 0; k < 4; ++k)
	{
		const double q = x.v[k] / scale + 37.3 * k;
		b[k] = (int)std::floor(q);
		f[k] = q - b[k];
		f[k] = f[k] * f[k] * (3 - 2 * f[k]);
	}
	for (int c = 0; c < 16; ++c)
	{
		double wt = 1.0;
		uint32_t h = 2166136261u;
		for (int k = 0; k < 4; ++k)
		{
			const int q = (c >> k) & 1;
			wt *= q ? f[k] : 1 - f[k];
			h = (h ^ (uint32_t)(b[k] + q + 1000)) * 16777619u;
			h ^= h >> 13;
		}
		h *= 2654435761u;
		r += wt * ((double)(h >> 8) / 8388608.0 - 1.0);
	}
	return (float)r;
}

static bool Mineral(const MaterialDef& mt) { return mt.id.find("Concrete") == 0 || mt.id.find("Plaster") != std::string::npos || mt.id.find("Floor") == 0; }

static Vec4 NodePoint(const Facet& f, uint32_t k)
{
	const int ix = (int)(k % (uint32_t)f.dim[0]), iy = (int)((k / (uint32_t)f.dim[0]) % (uint32_t)f.dim[1]), iz = (int)(k / (uint32_t)(f.dim[0] * f.dim[1]));
	return f.o + f.t[0] * (f.gmin[0] + ix * f.gstep[0]) + f.t[1] * (f.gmin[1] + iy * f.gstep[1]) + f.t[2] * (f.gmin[2] + iz * f.gstep[2]);
}

// Slow variation of the tone of concrete, plaster and floors.
static float Tone(const Vec4& x) { return 1.0f + 0.075f * Macro(x, 4.3) + 0.05f * Macro(x, 1.9); }

static LightTexel Encode(const float e[3], float mx, const float q[3])
{
	LightTexel t;
	const float m = MaxT(e[0], MaxT(e[1], e[2])) / mx;
	const int a = ClampT((int)std::ceil(std::sqrt(m) * 255.0f - 1e-4f), 1, 255);
	const float inv = 1.0f / (mx * (float)a * (float)a / 65025.0f);
	t.r = (uint8_t)ClampT((int)(std::sqrt(ClampT(e[0] * inv, 0.0f, 1.0f)) * 255.0f + 0.5f), 0, 255);
	t.g = (uint8_t)ClampT((int)(std::sqrt(ClampT(e[1] * inv, 0.0f, 1.0f)) * 255.0f + 0.5f), 0, 255);
	t.b = (uint8_t)ClampT((int)(std::sqrt(ClampT(e[2] * inv, 0.0f, 1.0f)) * 255.0f + 0.5f), 0, 255);
	t.a = (uint8_t)a;
	int8_t* dd[3] = {&t.d0, &t.d1, &t.d2};
	for (int j = 0; j < 3; ++j) *dd[j] = (int8_t)ClampT((int)std::lround(q[j] * 127.0f), -127, 127);
	t.pad = 0;
	return t;
}

// Light near the gates of a finished chapter once more, after their luminous signs have changed.
static void RelightGates(World& w, double radius, int nee, int rays)
{
	Baker b(w);
	b.tr.Build(w);
	for (size_t i = 0; i < w.pieces.size(); ++i)
	{
		const Facet& f = w.facets[w.pieces[i].facet];
		const BodyDef& bd = f.body >= 0 ? w.m.freeCells[f.body] : w.m.solids[~f.body];
		if (bd.light) b.pieceOf.push_back((int)i);
	}
	b.CollectEmitters();
	b.PlaceSamples();
	const size_t nodes = b.valid.size();
	std::vector<float> total(nodes * 3, 0.0f), flow(nodes * 3, 0.0f), weight(nodes, 0.0f), tone(nodes, 1.0f);
	std::vector<Aabb4> box(w.m.gates.size());
	for (size_t i = 0; i < w.m.solids.size(); ++i) if (w.m.solids[i].gate >= 0) box[w.m.solids[i].gate].Add(w.solidGeo[i].box);
	for (size_t fi = 0; fi < w.facets.size(); ++fi)
	{
		const Facet& f = w.facets[fi];
		if (f.grid != (int)fi || f.texel == 0xffffffffu) continue;
		const bool mineral = Mineral(w.m.materials[f.mat]);
		const uint32_t n = (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
		for (uint32_t k = 0; k < n; ++k)
		{
			const size_t id = b.start[fi] + k;
			const Vec4 x = NodePoint(f, k);
			const LightTexel& t = w.texels[f.texel + k];
			if (mineral) tone[id] = Tone(x);
			const float a = f.lightMax * (float)t.a * (float)t.a / 65025.0f / tone[id];
			total[id * 3] = a * (float)t.r * (float)t.r / 65025.0f;
			total[id * 3 + 1] = a * (float)t.g * (float)t.g / 65025.0f;
			total[id * 3 + 2] = a * (float)t.b * (float)t.b / 65025.0f;
			flow[id * 3] = (float)t.d0 / 127.0f; flow[id * 3 + 1] = (float)t.d1 / 127.0f; flow[id * 3 + 2] = (float)t.d2 / 127.0f;
			double near = 1e30;
			for (size_t g = 0; g < box.size(); ++g)
			{
				double d2 = 0;
				for (int c = 0; c < 4; ++c) { const double e = MaxT(0.0, MaxT(box[g].lo.v[c] - x.v[c], x.v[c] - box[g].hi.v[c])); d2 += e * e; }
				near = MinT(near, d2);
			}
			const double q = ClampT((radius - std::sqrt(near)) / (0.45 * radius), 0.0, 1.0);
			weight[id] = (float)(q * q * (3 - 2 * q));
		}
	}
	const std::vector<float> before = total;
	b.Regather(weight, total, flow, nee, rays);
	int facets = 0;
	double was = 0, now = 0;
	for (size_t i = 0; i < nodes; ++i) if (weight[i] > 0.0f) { was += before[i * 3 + 1] * weight[i]; now += total[i * 3 + 1] * weight[i]; }
	for (size_t fi = 0; fi < w.facets.size(); ++fi)
	{
		Facet& f = w.facets[fi];
		if (f.grid != (int)fi || f.texel == 0xffffffffu) continue;
		const uint32_t n = (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
		const size_t s = b.start[fi];
		bool any = false;
		float mx = 1e-4f;
		for (uint32_t k = 0; k < n; ++k) { any |= weight[s + k] > 0.0f; for (int q = 0; q < 3; ++q) mx = MaxT(mx, total[(s + k) * 3 + q] * tone[s + k]); }
		if (!any) continue;
		++facets;
		f.lightMax = mx;
		f.texel = (uint32_t)w.texels.size();
		for (uint32_t k = 0; k < n; ++k)
		{
			float e[3];
			for (int q = 0; q < 3; ++q) e[q] = total[(s + k) * 3 + q] * tone[s + k];
			w.texels.push_back(Encode(e, mx, &flow[(s + k) * 3]));
		}
	}
	for (size_t fi = 0; fi < w.facets.size(); ++fi)
	{
		Facet& f = w.facets[fi];
		if (f.grid == (int)fi || f.grid < 0 || f.texel == 0xffffffffu) continue;
		f.texel = w.facets[f.grid].texel;
		f.lightMax = w.facets[f.grid].lightMax;
	}
	// drop the texels that nobody uses any more
	std::vector<LightTexel> kept;
	std::map<uint32_t, uint32_t> place;
	for (size_t fi = 0; fi < w.facets.size(); ++fi)
	{
		Facet& f = w.facets[fi];
		if (f.texel == 0xffffffffu) continue;
		std::map<uint32_t, uint32_t>::iterator it = place.find(f.texel);
		if (it == place.end())
		{
			it = place.insert(std::make_pair(f.texel, (uint32_t)kept.size())).first;
			const uint32_t n = (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
			kept.insert(kept.end(), w.texels.begin() + it->first, w.texels.begin() + it->first + n);
		}
		f.texel = it->second;
	}
	w.texels.swap(kept);
	std::printf("   new light on %d facets, %d nodes, mean %.3f -> %.3f\n", facets, (int)b.samples.size(), was / MaxT(1.0, (double)b.samples.size()), now / MaxT(1.0, (double)b.samples.size()));
}

bool BakeWorld(World& w, const BakeParams& bp, std::string& log)
{
	Baker b(w);
	b.threads = bp.threads;
	b.tr.Build(w);
	for (size_t i = 0; i < w.pieces.size(); ++i)
	{
		const Facet& f = w.facets[w.pieces[i].facet];
		const BodyDef& bd = f.body >= 0 ? w.m.freeCells[f.body] : w.m.solids[~f.body];
		if (bd.light) b.pieceOf.push_back((int)i);
	}
	b.CollectEmitters();
	b.PlaceSamples();
	double sec = 0;
	b.Run(bp.nee, bp.rays, bp.bounces, sec);
	std::vector<float> total(b.D.size());
	for (size_t i = 0; i < total.size(); ++i) total[i] = b.D[i] + b.I[i];
	w.texels.clear();
	double sum = 0, cnt = 0;
	for (size_t fi = 0; fi < w.facets.size(); ++fi)
	{
		Facet& f = w.facets[fi];
		const MaterialDef& mt = w.m.materials[f.mat];
		if (mt.emissive.Len2() > 0.0) { f.texel = 0xffffffffu; continue; }
		if (f.grid != (int)fi) continue;
		f.texel = (uint32_t)w.texels.size();
		const uint32_t n = (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
		float mx = 1e-4f;
		for (uint32_t k = 0; k < n * 3; ++k) mx = MaxT(mx, total[(size_t)b.start[fi] * 3 + k]);
		const bool mineral = Mineral(mt);
		if (mineral) mx *= 1.16f;
		f.lightMax = mx;
		for (uint32_t k = 0; k < n; ++k)
		{
			float ev[3];
			float tone = 1.0f;
			if (mineral) tone = Tone(NodePoint(f, k));
			for (int q = 0; q < 3; ++q) ev[q] = total[((size_t)b.start[fi] + k) * 3 + q] * tone;
			const float* e = ev;
			const float* g = &b.G[((size_t)b.start[fi] + k) * 3];
			const float* gd = &b.GD[((size_t)b.start[fi] + k) * 3];
			sum += e[0] * .3f + e[1] * .55f + e[2] * .15f + 1e-5f;
			cnt += 1;
			float q[3];
			Baker::Flow(e, g, gd, q);
			w.texels.push_back(Encode(e, mx, q));
		}
	}
	for (size_t fi = 0; fi < w.facets.size(); ++fi)
	{
		Facet& f = w.facets[fi];
		if (f.grid == (int)fi || f.grid < 0) continue;
		f.texel = w.facets[f.grid].texel;
		f.lightMax = w.facets[f.grid].lightMax;
	}
	// Exposure per space: log average of the outgoing radiance brought to the key of its mood.
	{
		const size_t ng = w.m.groups.size();
		std::vector<std::vector<std::pair<float, float>>> dist(ng); // irradiance, weight
		for (size_t i = 0; i < b.samples.size(); ++i)
		{
			const Facet& f = w.facets[b.samples[i].facet];
			const float* e = &total[(size_t)b.samples[i].node * 3];
			const float wt = (float)((double)f.gstep[0] * f.gstep[1] * f.gstep[2] * (f.body >= 0 ? 1.0 : 0.12));
			dist[f.group].push_back(std::make_pair(e[0] * .3f + e[1] * .55f + e[2] * .15f, wt));
		}
		std::vector<double> ex(ng, 1.0);
		for (size_t g = 0; g < ng; ++g)
		{
			const MoodDef& md = w.m.moods[ClampT(w.m.groups[g].mood, 0, (int)w.m.moods.size() - 1)];
			if (dist[g].empty()) continue;
			std::sort(dist[g].begin(), dist[g].end());
			double tot = 0, acc = 0, lg = 0, hi = 0;
			for (size_t i = 0; i < dist[g].size(); ++i) { tot += dist[g][i].second; lg += dist[g][i].second * std::log(1e-4 + dist[g][i].first * 0.35); }
			for (size_t i = 0; i < dist[g].size(); ++i) { acc += dist[g][i].second; hi = dist[g][i].first * 0.35; if (acc > tot * 0.88) break; }
			const double byMean = md.key / MaxT(std::exp(lg / tot), 1e-4), byHigh = (0.30 + 1.2 * md.key) / MaxT(hi, 1e-4);
			ex[g] = ClampT(MinT(byMean, byHigh), 0.3, 16.0);
		}
		// Neighbouring spaces stay within a factor of 2.2 of each other.
		for (int it = 0; it < 24; ++it)
			for (size_t g = 0; g < ng; ++g)
			{
				const GroupDef& gd = w.m.groups[g];
				if (gd.a.empty()) continue;
				const int nb[2] = {w.m.FindGroup(gd.a), w.m.FindGroup(gd.b)};
				for (int k = 0; k < 2; ++k)
				{
					if (nb[k] < 0) continue;
					double& x = ex[g];
					double& y = ex[nb[k]];
					const double r = x / y, lim = 2.2;
					if (r > lim) { const double c = std::sqrt(r / lim); x /= c; y *= c; }
					else if (r < 1 / lim) { const double c = std::sqrt(1 / lim / r); x *= c; y /= c; }
				}
			}
		for (size_t g = 0; g < ng; ++g) w.m.groups[g].exposure = ex[g];
	}
	for (size_t i = 0; i < w.m.spheres.size(); ++i) b.Probe(w.m.spheres[i].c, w.m.spheres[i].r * 1.02, 1024, total, w.m.spheres[i].probe);
	for (size_t i = 0; i < w.m.keys.size(); ++i) b.Probe(w.m.keys[i].home, 0.4, 1024, total, w.m.keys[i].probe);
	char buf[200];
	std::snprintf(buf, sizeof(buf), "bake: samples=%d emitters=%d texels=%d mean=%.3f", (int)b.samples.size(), (int)b.emits.size(), (int)w.texels.size(), cnt > 0 ? sum / cnt : 0.0);
	log = buf;
	for (size_t g = 0; g < w.m.groups.size(); ++g) { std::snprintf(buf, sizeof(buf), " %s=%.2f", w.m.groups[g].id.c_str(), w.m.groups[g].exposure); log += buf; }
	return true;
}

// Moves the finished light of a chapter to a new version of its manifest in which only luminous signs and similar small
// parts have changed. Facets that did not exist take the light of the old surface in the same hyperplane.
int RunRebase(const std::string& newJson, const std::string& oldJson, const std::string& oldBin, const std::string& out, double relight)
{
	std::string a, b, c, err;
	if (!ReadFile(newJson, a) || !ReadFile(oldJson, b) || !ReadFile(oldBin, c)) { std::printf("cannot read the files\n"); return 1; }
	World o, w;
	Manifest m;
	if (!o.LoadBinary(c, b, err)) { std::printf("old world: %s\n", err.c_str()); return 1; }
	if (!Manifest::Load(a, m, err) || !w.Compile(m, err)) { std::printf("new world: %s\n", err.c_str()); return 1; }
	if (o.m.groups.size() != w.m.groups.size() || o.m.spheres.size() != w.m.spheres.size() || o.m.keys.size() != w.m.keys.size()) { std::printf("the chapters differ in their rooms\n"); return 1; }
	for (size_t i = 0; i < w.m.groups.size(); ++i) w.m.groups[i].exposure = o.m.groups[i].exposure;
	for (size_t i = 0; i < w.m.spheres.size(); ++i) for (int k = 0; k < 8; ++k) w.m.spheres[i].probe[k] = o.m.spheres[i].probe[k];
	for (size_t i = 0; i < w.m.keys.size(); ++i) for (int k = 0; k < 8; ++k) w.m.keys[i].probe[k] = o.m.keys[i].probe[k];
	w.texels = o.texels;
	int same = 0, moved = 0, dark = 0;
	for (size_t i = 0; i < w.facets.size(); ++i)
	{
		Facet& f = w.facets[i];
		f.texel = 0xffffffffu;
		if (w.m.materials[f.mat].emissive.Len2() > 0.0) { ++dark; continue; }
		int exact = -1;
		std::vector<int> plane;
		for (size_t k = 0; k < o.facets.size(); ++k)
		{
			const Facet& q = o.facets[k];
			if (q.texel == 0xffffffffu || std::fabs(q.d - f.d) > 1e-5 || (q.n - f.n).Len2() > 1e-12) continue;
			plane.push_back((int)k);
			if (q.group != f.group || (q.o - f.o).Len2() > 1e-8 || q.dim[0] != f.dim[0] || q.dim[1] != f.dim[1] || q.dim[2] != f.dim[2]) continue;
			bool ok = true;
			for (int j = 0; j < 3; ++j) ok = ok && (q.t[j] - f.t[j]).Len2() < 1e-10 && std::fabs(q.gmin[j] - f.gmin[j]) < 1e-4f && std::fabs(q.gstep[j] - f.gstep[j]) < 1e-4f;
			if (ok && o.m.materials[q.mat].id == w.m.materials[f.mat].id) { exact = (int)k; break; }
		}
		if (exact >= 0) { f.texel = o.facets[exact].texel; f.lightMax = o.facets[exact].lightMax; ++same; continue; }
		if (plane.empty()) { std::printf("no light for a facet of %s\n", f.body >= 0 ? w.m.freeCells[f.body].name.c_str() : w.m.solids[~f.body].name.c_str()); return 1; }
		// resample
		const uint32_t n = (uint32_t)(f.dim[0] * f.dim[1] * f.dim[2]);
		f.texel = (uint32_t)w.texels.size();
		std::vector<float> rgb(n * 3), dir(n * 3);
		float mx = 1e-4f;
		for (uint32_t k = 0; k < n; ++k)
		{
			const int ix = (int)(k % (uint32_t)f.dim[0]), iy = (int)((k / (uint32_t)f.dim[0]) % (uint32_t)f.dim[1]), iz = (int)(k / (uint32_t)(f.dim[0] * f.dim[1]));
			const Vec4 x = f.o + f.t[0] * (f.gmin[0] + ix * f.gstep[0]) + f.t[1] * (f.gmin[1] + iy * f.gstep[1]) + f.t[2] * (f.gmin[2] + iz * f.gstep[2]);
			int best = -1;
			double bd = 1e30;
			double bu[3] = {0, 0, 0};
			for (size_t p = 0; p < plane.size(); ++p)
			{
				const Facet& q = o.facets[plane[p]];
				double u[3], out2 = 0;
				for (int j = 0; j < 3; ++j)
				{
					u[j] = q.t[j].Dot(x - q.o);
					const double lo = q.gmin[j], hi = q.gmin[j] + (q.dim[j] - 1) * q.gstep[j];
					out2 += u[j] < lo ? (lo - u[j]) * (lo - u[j]) : (u[j] > hi ? (u[j] - hi) * (u[j] - hi) : 0.0);
				}
				if (out2 < bd) { bd = out2; best = plane[p]; for (int j = 0; j < 3; ++j) bu[j] = u[j]; }
			}
			float d3[3];
			o.SampleLight(o.facets[best], bu, &rgb[k * 3], d3);
			const Vec4 flow = o.facets[best].t[0] * d3[0] + o.facets[best].t[1] * d3[1] + o.facets[best].t[2] * d3[2];
			for (int j = 0; j < 3; ++j) { dir[k * 3 + j] = (float)flow.Dot(f.t[j]); mx = MaxT(mx, rgb[k * 3 + j]); }
		}
		f.lightMax = mx;
		for (uint32_t k = 0; k < n; ++k)
		{
			const float* e = &rgb[k * 3];
			LightTexel t;
			std::memset(&t, 0, sizeof(t));
			const int al = ClampT((int)std::ceil(std::sqrt(MaxT(e[0], MaxT(e[1], e[2])) / mx) * 255.0f - 1e-4f), 1, 255);
			const float inv = 1.0f / (mx * (float)al * (float)al / 65025.0f);
			t.r = (uint8_t)ClampT((int)(std::sqrt(ClampT(e[0] * inv, 0.0f, 1.0f)) * 255.0f + 0.5f), 0, 255);
			t.g = (uint8_t)ClampT((int)(std::sqrt(ClampT(e[1] * inv, 0.0f, 1.0f)) * 255.0f + 0.5f), 0, 255);
			t.b = (uint8_t)ClampT((int)(std::sqrt(ClampT(e[2] * inv, 0.0f, 1.0f)) * 255.0f + 0.5f), 0, 255);
			t.a = (uint8_t)al;
			int8_t* dd[3] = {&t.d0, &t.d1, &t.d2};
			for (int j = 0; j < 3; ++j) *dd[j] = (int8_t)ClampT((int)std::lround(dir[k * 3 + j] * 127.0f), -127, 127);
			w.texels.push_back(t);
		}
		++moved;
	}
	std::printf("%s: %d facets keep their light, %d take it from the old surface, %d shine themselves\n", w.m.id.c_str(), same, moved, dark);
	if (relight > 0.0) RelightGates(w, relight, 128, 448);
	std::string bin;
	World check;
	if (!w.Save(bin) || !check.LoadBinary(bin, a, err)) { std::printf("cannot save: %s\n", err.c_str()); return 1; }
	return WriteFile(out, bin) ? 0 : 1;
}
