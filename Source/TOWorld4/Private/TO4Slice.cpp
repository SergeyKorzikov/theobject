// Section of the compiled boundary by the hyperplane n.(X - anchor) = 0.
#include "TO4World.h"

namespace to4
{

void EncodeLight(const float rgb[3], uint8_t out[4])
{
	float m = MaxT(rgb[0], MaxT(rgb[1], rgb[2]));
	m = ClampT(m / kLightScale, 0.0f, 1.0f);
	int a = (int)std::ceil(std::sqrt(m) * 255.0f - 1e-4f);
	a = ClampT(a, 1, 255);
	const float af = (float)a / 255.0f;
	const float k = 1.0f / (af * af * kLightScale);
	for (int i = 0; i < 3; ++i)
	{
		const float v = std::sqrt(ClampT(rgb[i] * k, 0.0f, 1.0f));
		out[i] = (uint8_t)ClampT((int)(v * 255.0f + 0.5f), 0, 255);
	}
	out[3] = (uint8_t)a;
}

void DecodeLight(const uint8_t c[4], float rgb[3])
{
	const float a = (float)c[3] / 255.0f;
	for (int i = 0; i < 3; ++i)
	{
		const float v = (float)c[i] / 255.0f;
		rgb[i] = v * v * a * a * kLightScale;
	}
}

void World::SampleLight(const Facet& f, const double u[3], float rgb[3], float dir[3]) const
{
	rgb[0] = rgb[1] = rgb[2] = 0.0f;
	dir[0] = dir[1] = dir[2] = 0.0f;
	if (f.texel == 0xffffffffu || texels.empty()) { rgb[0] = rgb[1] = rgb[2] = 0.35f; return; }
	int i0[3];
	float w[3];
	for (int k = 0; k < 3; ++k)
	{
		float g = ((float)u[k] - f.gmin[k]) / f.gstep[k];
		g = ClampT(g, 0.0f, (float)(f.dim[k] - 1));
		int i = (int)g;
		if (i > f.dim[k] - 2) i = f.dim[k] - 2;
		i0[k] = i;
		w[k] = g - (float)i;
	}
	const LightTexel* base = &texels[f.texel];
	const int sx = 1, sy = f.dim[0], sz = f.dim[0] * f.dim[1];
	for (int c = 0; c < 8; ++c)
	{
		const float wt = ((c & 1) ? w[0] : 1 - w[0]) * ((c & 2) ? w[1] : 1 - w[1]) * ((c & 4) ? w[2] : 1 - w[2]);
		if (wt <= 0.0f) continue;
		const LightTexel& t = base[(i0[0] + (c & 1)) * sx + (i0[1] + ((c >> 1) & 1)) * sy + (i0[2] + ((c >> 2) & 1)) * sz];
		const float a = (float)t.a * (1.0f / 255.0f);
		const float s = wt * a * a * f.lightMax * (1.0f / (255.0f * 255.0f));
		rgb[0] += (float)t.r * (float)t.r * s;
		rgb[1] += (float)t.g * (float)t.g * s;
		rgb[2] += (float)t.b * (float)t.b * s;
		const float dw = wt * (1.0f / 127.0f);
		dir[0] += (float)t.d0 * dw;
		dir[1] += (float)t.d1 * dw;
		dir[2] += (float)t.d2 * dw;
	}
}

namespace
{

const int kMaxPoly = 48;

// Points live in the two tessellation axes of the facet, everything else is affine in them.
struct TV { double a, b; };

struct TPoly
{
	TV v[kMaxPoly];
	int n;
};

struct FacetCtx
{
	bool ready;
	bool skip;
	Vec3 n3;
	Vec3 t3[3];
	Vec3 mdir;      // slice normal in facet axes, unit
	int k, a, b;    // dominant axis and the two tessellation axes
	double planeC;
	Vec3 qa, qb;    // slice displacement per unit of the tessellation axes
	int section;
};

void ClipPoly(const TPoly& in, int axis, double value, double sign, TPoly& out)
{
	// axis 0 clips a, axis 1 clips b; keeps sign * (coordinate - value) <= 0
	out.n = 0;
	if (in.n < 3) return;
	const TV* p = &in.v[in.n - 1];
	double sp = sign * ((axis ? p->b : p->a) - value);
	for (int i = 0; i < in.n; ++i)
	{
		const TV* c = &in.v[i];
		const double sc = sign * ((axis ? c->b : c->a) - value);
		if ((sp < 0.0 && sc > 0.0) || (sp > 0.0 && sc < 0.0))
		{
			if (out.n < kMaxPoly)
			{
				const double t = sp / (sp - sc);
				TV& o = out.v[out.n++];
				o.a = p->a + (c->a - p->a) * t;
				o.b = p->b + (c->b - p->b) * t;
				if (axis) o.b = value; else o.a = value;
			}
		}
		if (sc <= 0.0 && out.n < kMaxPoly) out.v[out.n++] = *c;
		p = c;
		sp = sc;
	}
	if (out.n < 3) out.n = 0;
}

struct Emitter
{
	const World* w;
	const Facet* f;
	const FacetCtx* fc;
	MeshSection* sec;
	double period;
	double tol;
	bool lit;
	const SmoothDef* sm;
	Mat4 m;
	Vec3 q0;        // slice position of (baseA, baseB)
	double baseA, baseB;
	double grow;    // outward overlap that closes hairline gaps between neighbouring polygons

	struct Full { double u[3]; Vec3 q; };

	void Expand(const TV& t, Full& v) const
	{
		v.u[fc->a] = t.a;
		v.u[fc->b] = t.b;
		v.u[fc->k] = (fc->planeC - fc->mdir[fc->a] * t.a - fc->mdir[fc->b] * t.b) / fc->mdir[fc->k];
		v.q = q0 + fc->qa * (t.a - baseA) + fc->qb * (t.b - baseB);
	}

	void Vertex(const Full& v, const double off[3], MeshVertex& o) const
	{
		for (int k = 0; k < 3; ++k) o.p[k] = (float)v.q[k];
		Vec3 n = fc->n3;
		if (sm)
		{
			Vec4 x = f->o;
			for (int k = 0; k < 3; ++k) x += f->t[k] * v.u[k];
			Vec4 g;
			const Vec4 d = x - sm->c;
			for (int k = 0; k < sm->axes; ++k) g += sm->a[k] * (d.Dot(sm->a[k]) / (sm->r[k] * sm->r[k]));
			Vec3 s(g.Dot(m.c[0]), g.Dot(m.c[1]), g.Dot(m.c[2]));
			s = s * sm->sign;
			const double l = s.Len();
			if (l > 1e-9)
			{
				s = s * (1.0 / l);
				if (s.Dot(fc->n3) > 0.2) n = s;
			}
		}
		for (int k = 0; k < 3; ++k) o.n[k] = (float)n[k];
		float rgb[3], dir[3];
		if (lit) w->SampleLight(*f, v.u, rgb, dir);
		else { rgb[0] = rgb[1] = rgb[2] = 1.0f; dir[0] = dir[1] = dir[2] = 0.0f; }
		EncodeLight(rgb, o.c);
		for (int k = 0; k < 3; ++k) o.t[k] = (float)(fc->t3[0][k] * dir[0] + fc->t3[1][k] * dir[1] + fc->t3[2][k] * dir[2]);
		const float u0 = (float)(v.u[0] - off[0]), u1 = (float)(v.u[1] - off[1]), u2 = (float)(v.u[2] - off[2]);
		o.uv[0] = u0; o.uv[1] = u1;
		o.uv[2] = u1; o.uv[3] = u2;
		o.uv[4] = u2; o.uv[5] = u0;
		o.uv[6] = (float)(fc->mdir.z * fc->mdir.z);
		o.uv[7] = (float)(fc->mdir.x * fc->mdir.x);
	}

	void Emit(const TPoly& p) const
	{
		if (p.n < 3) return;
		// Offset every edge outwards by `grow` metres measured along the tessellation axes.
		Full f2[kMaxPoly];
		double ar = 0.0;
		for (int i = 0; i < p.n; ++i)
		{
			const TV& x = p.v[i];
			const TV& y = p.v[(i + 1) % p.n];
			ar += x.a * y.b - x.b * y.a;
		}
		const double sg = ar >= 0.0 ? 1.0 : -1.0;
		for (int i = 0; i < p.n; ++i)
		{
			const TV& pr = p.v[(i + p.n - 1) % p.n];
			const TV& c = p.v[i];
			const TV& nx = p.v[(i + 1) % p.n];
			double e0a = c.a - pr.a, e0b = c.b - pr.b, e1a = nx.a - c.a, e1b = nx.b - c.b;
			const double l0 = std::sqrt(e0a * e0a + e0b * e0b), l1 = std::sqrt(e1a * e1a + e1b * e1b);
			TV o = c;
			if (l0 > 1e-9 && l1 > 1e-9)
			{
				const double n0a = sg * e0b / l0, n0b = -sg * e0a / l0, n1a = sg * e1b / l1, n1b = -sg * e1a / l1;
				const double k = grow / MaxT(0.3, 1.0 + n0a * n1a + n0b * n1b);
				o.a += (n0a + n1a) * k;
				o.b += (n0b + n1b) * k;
			}
			Expand(o, f2[i]);
		}
		double off[3];
		for (int k = 0; k < 3; ++k)
		{
			double lo = 1e300;
			for (int i = 0; i < p.n; ++i) lo = MinT(lo, f2[i].u[k]);
			off[k] = std::floor((lo + 0.01) / period) * period;
		}
		const uint32_t base = (uint32_t)sec->v.size();
		sec->v.resize(base + p.n);
		for (int i = 0; i < p.n; ++i) Vertex(f2[i], off, sec->v[base + i]);
		for (int i = 1; i + 1 < p.n; ++i)
		{
			sec->i.push_back(base);
			sec->i.push_back(base + i);
			sec->i.push_back(base + i + 1);
		}
	}

	double Lum(double a, double b) const
	{
		double u[3];
		u[fc->a] = a;
		u[fc->b] = b;
		u[fc->k] = (fc->planeC - fc->mdir[fc->a] * a - fc->mdir[fc->b] * b) / fc->mdir[fc->k];
		float rgb[3], dir[3];
		w->SampleLight(*f, u, rgb, dir);
		return rgb[0] * 0.3 + rgb[1] * 0.55 + rgb[2] * 0.15;
	}

	bool Flat(double a0, double a1, double b0, double b1) const
	{
		if (!lit) return true;
		const double am = (a0 + a1) * 0.5, bm = (b0 + b1) * 0.5;
		const double c00 = Lum(a0, b0), c10 = Lum(a1, b0), c01 = Lum(a0, b1), c11 = Lum(a1, b1);
		const double avg = (c00 + c10 + c01 + c11) * 0.25;
		const double lim = tol * (avg + 0.015);
		if (std::fabs(Lum(am, bm) - avg) > lim) return false;
		if (std::fabs(Lum(am, b0) - (c00 + c10) * 0.5) > lim) return false;
		if (std::fabs(Lum(am, b1) - (c01 + c11) * 0.5) > lim) return false;
		if (std::fabs(Lum(a0, bm) - (c00 + c01) * 0.5) > lim) return false;
		return std::fabs(Lum(a1, bm) - (c10 + c11) * 0.5) <= lim;
	}

	void Cell(const TPoly& p, double a0, double a1, double b0, double b1, int level) const
	{
		if (p.n < 3) return;
		if (level <= 0 || Flat(a0, a1, b0, b1)) { Emit(p); return; }
		const double am = (a0 + a1) * 0.5, bm = (b0 + b1) * 0.5;
		TPoly lo, hi, q;
		ClipPoly(p, 0, am, 1.0, lo);
		ClipPoly(p, 0, am, -1.0, hi);
		if (lo.n)
		{
			ClipPoly(lo, 1, bm, 1.0, q);
			Cell(q, a0, am, b0, bm, level - 1);
			ClipPoly(lo, 1, bm, -1.0, q);
			Cell(q, a0, am, bm, b1, level - 1);
		}
		if (hi.n)
		{
			ClipPoly(hi, 1, bm, 1.0, q);
			Cell(q, am, a1, b0, bm, level - 1);
			ClipPoly(hi, 1, bm, -1.0, q);
			Cell(q, am, a1, bm, b1, level - 1);
		}
	}
};

// Ordered loop of the plane crossing of one convex piece. Returns the number of points.
int CrossPiece(const World& w, const Piece& pc, const Vec4& n, double d0, const Vec4& shift, Vec4* out, int maxOut)
{
	double s[256];
	bool neg = false, pos = false;
	const std::array<float, 4>* v = &w.verts[pc.vert];
	for (int i = 0; i < pc.nv; ++i)
	{
		s[i] = n.v[0] * v[i][0] + n.v[1] * v[i][1] + n.v[2] * v[i][2] + n.v[3] * v[i][3] - d0;
		if (s[i] < 0.0) neg = true; else pos = true;
	}
	if (!neg || !pos) return 0;
	const PieceEdge* e = &w.edges[pc.edge];
	short fa[256], fb[256];
	for (int i = 0; i < pc.nf; ++i) fa[i] = fb[i] = -1;
	int first = -1, cnt = 0;
	for (int i = 0; i < pc.ne; ++i)
	{
		if ((s[e[i].a] < 0.0) == (s[e[i].b] < 0.0)) continue;
		if (first < 0) first = i;
		++cnt;
		const int f0 = e[i].f0, f1 = e[i].f1;
		if (f0 < pc.nf) { if (fa[f0] < 0) fa[f0] = (short)i; else fb[f0] = (short)i; }
		if (f1 < pc.nf) { if (fa[f1] < 0) fa[f1] = (short)i; else fb[f1] = (short)i; }
	}
	if (cnt < 3) return 0;
	int cur = first, face = e[first].f0, num = 0;
	for (int guard = 0; guard < cnt && num < maxOut; ++guard)
	{
		const int a = e[cur].a, b = e[cur].b;
		const double t = s[a] / (s[a] - s[b]);
		Vec4 x;
		for (int k = 0; k < 4; ++k) x.v[k] = v[a][k] + ((double)v[b][k] - v[a][k]) * t + shift.v[k];
		if (num == 0 || (x - out[num - 1]).Len2() > 1e-14) out[num++] = x;
		const int nx = fa[face] == cur ? fb[face] : fa[face];
		if (nx < 0 || nx == first) break;
		face = e[nx].f0 == face ? e[nx].f1 : e[nx].f0;
		if (face >= pc.nf) break;
		cur = nx;
	}
	if (num > 2 && (out[0] - out[num - 1]).Len2() <= 1e-14) --num;
	return num;
}

void PrepareFacet(const Facet& f, const SliceRequest& rq, FacetCtx& c)
{
	c.ready = true;
	const Vec4& n = rq.m.c[3];
	const double nn = f.n.Dot(n);
	const double s = std::sqrt(MaxT(0.0, 1.0 - nn * nn));
	c.skip = s < 1e-5;
	if (c.skip) return;
	c.n3 = Vec3(f.n.Dot(rq.m.c[0]), f.n.Dot(rq.m.c[1]), f.n.Dot(rq.m.c[2])) * (1.0 / s);
	for (int k = 0; k < 3; ++k)
	{
		c.t3[k] = Vec3(f.t[k].Dot(rq.m.c[0]), f.t[k].Dot(rq.m.c[1]), f.t[k].Dot(rq.m.c[2]));
		c.mdir[k] = n.Dot(f.t[k]) / s;
	}
	c.k = 0;
	for (int k = 1; k < 3; ++k) if (std::fabs(c.mdir[k]) > std::fabs(c.mdir[c.k]) + 1e-9) c.k = k;
	if (std::fabs(c.mdir[2]) >= std::fabs(c.mdir[c.k]) - 1e-9) c.k = 2;
	c.a = (c.k + 1) % 3;
	c.b = (c.k + 2) % 3;
	c.qa = c.t3[c.a] - c.t3[c.k] * (c.mdir[c.a] / c.mdir[c.k]);
	c.qb = c.t3[c.b] - c.t3[c.k] * (c.mdir[c.b] / c.mdir[c.k]);
}

} // namespace

void Slicer::BuildRaw(const SliceRequest& rq, std::vector<RawPolygon>& out)
{
	out.clear();
	const double d0 = rq.m.c[3].Dot(rq.anchor);
	std::vector<FacetCtx> ctx(world.facets.size());
	for (size_t i = 0; i < ctx.size(); ++i) ctx[i].ready = false;
	Vec4 pts[kMaxPoly];
	for (size_t i = 0; i < world.pieces.size(); ++i)
	{
		const Piece& pc = world.pieces[i];
		const Facet& f = world.facets[pc.facet];
		Vec4 shift;
		if (f.gate >= 0 && f.gate < (int)rq.gateOffset.size()) shift = rq.gateOffset[f.gate];
		const int n = CrossPiece(world, pc, rq.m.c[3], d0 - rq.m.c[3].Dot(shift), shift, pts, kMaxPoly);
		if (n < 3) continue;
		FacetCtx& c = ctx[pc.facet];
		if (!c.ready) PrepareFacet(f, rq, c);
		if (c.skip) continue;
		RawPolygon r;
		r.facet = pc.facet;
		for (int k = 0; k < n; ++k)
		{
			const Vec4 d = pts[k] - rq.anchor;
			r.pts.push_back(Vec3(d.Dot(rq.m.c[0]), d.Dot(rq.m.c[1]), d.Dot(rq.m.c[2])));
		}
		double ar = 0.0;
		for (int k = 1; k + 1 < n; ++k) ar += (r.pts[k] - r.pts[0]).Cross(r.pts[k + 1] - r.pts[0]).Dot(c.n3);
		if (ar < 0.0) std::reverse(r.pts.begin(), r.pts.end());
		out.push_back(r);
	}
}

void Slicer::Build(const SliceRequest& rq, std::vector<MeshSection>& out, SliceStats* stats)
{
	// Buffers are reused by the caller: sections keep their capacity.
	for (size_t i = 0; i < out.size(); ++i) { out[i].v.clear(); out[i].i.clear(); out[i].mat = -1; out[i].group = -1; }
	size_t used = 0;
	SliceStats st;
	st.pieces = st.polygons = st.tris = st.verts = 0;
	const Vec4& n = rq.m.c[3];
	const double d0 = n.Dot(rq.anchor);
	const int groups = (int)world.m.groups.size();
	std::vector<int> table(world.m.materials.size() * MaxT(groups, 1), -1);
	std::vector<FacetCtx> ctx(world.facets.size());
	for (size_t i = 0; i < ctx.size(); ++i) ctx[i].ready = false;

	// Local view of the anchor for distance culling.
	const Vec4 eye4 = rq.anchor + rq.m.c[0] * rq.eye.x + rq.m.c[1] * rq.eye.y + rq.m.c[2] * rq.eye.z;
	std::vector<int> cand;
	cand.reserve(4096);
	if (!world.bvh.empty())
	{
		int stack[128];
		int sp = 0;
		stack[sp++] = 0;
		const float nf[4] = {(float)n.v[0], (float)n.v[1], (float)n.v[2], (float)n.v[3]};
		const float an[4] = {std::fabs(nf[0]), std::fabs(nf[1]), std::fabs(nf[2]), std::fabs(nf[3])};
		while (sp)
		{
			const BvhNode& b = world.bvh[stack[--sp]];
			float mid = 0.0f, rad = 0.0f, dist2 = 0.0f;
			for (int k = 0; k < 4; ++k)
			{
				mid += nf[k] * (b.lo[k] + b.hi[k]) * 0.5f;
				rad += an[k] * (b.hi[k] - b.lo[k]) * 0.5f;
				const float e = (float)eye4.v[k];
				const float dd = e < b.lo[k] ? b.lo[k] - e : (e > b.hi[k] ? e - b.hi[k] : 0.0f);
				dist2 += dd * dd;
			}
			if (std::fabs(mid - (float)d0) > rad + 1e-3f) continue;
			if (dist2 > (float)(rq.maxDistance * rq.maxDistance)) continue;
			if (b.left < 0)
			{
				for (int k = 0; k < b.count; ++k) cand.push_back(world.bvhItems[~b.left + k]);
			}
			else if (sp < 126) { stack[sp++] = b.left; stack[sp++] = b.count; }
		}
	}
	for (size_t i = 0; i < world.pieces.size(); ++i)
		if (world.facets[world.pieces[i].facet].gate >= 0) cand.push_back((int)i);
	std::sort(cand.begin(), cand.end());

	Vec4 pts[kMaxPoly];
	TPoly poly, strip, cell;
	Emitter em;
	em.w = &world;
	em.m = rq.m;
	for (size_t ci = 0; ci < cand.size(); ++ci)
	{
		const Piece& pc = world.pieces[cand[ci]];
		const Facet& f = world.facets[pc.facet];
		if (!rq.groupVisible.empty() && f.group < (int)rq.groupVisible.size() && !rq.groupVisible[f.group]) continue;
		Vec4 shift;
		if (f.gate >= 0 && f.gate < (int)rq.gateOffset.size()) shift = rq.gateOffset[f.gate];
		const int cnt = CrossPiece(world, pc, n, d0 - n.Dot(shift), shift, pts, kMaxPoly - 4);
		if (cnt < 3) continue;
		++st.pieces;
		FacetCtx& c = ctx[pc.facet];
		if (!c.ready)
		{
			PrepareFacet(f, rq, c);
			if (!c.skip)
			{
				const int key = f.mat * groups + f.group;
				if (table[key] < 0)
				{
					if (used == out.size()) out.push_back(MeshSection());
					out[used].mat = f.mat;
					out[used].group = f.group;
					table[key] = (int)used++;
				}
				c.section = table[key];
			}
		}
		if (c.skip) continue;
		poly.n = cnt;
		double area = 0.0;
		Vec3 q0, qp;
		Vec3 centre;
		double lo[2] = {1e300, 1e300}, hi[2] = {-1e300, -1e300};
		for (int k = 0; k < cnt; ++k)
		{
			const Vec4 d = pts[k] - rq.anchor;
			const Vec3 q(d.Dot(rq.m.c[0]), d.Dot(rq.m.c[1]), d.Dot(rq.m.c[2]));
			const Vec4 l = pts[k] - shift - f.o;
			TV& t = poly.v[k];
			t.a = l.Dot(f.t[c.a]);
			t.b = l.Dot(f.t[c.b]);
			if (k == 0)
			{
				q0 = q;
				c.planeC = c.mdir[c.k] * l.Dot(f.t[c.k]) + c.mdir[c.a] * t.a + c.mdir[c.b] * t.b;
				em.baseA = t.a;
				em.baseB = t.b;
			}
			else if (k > 1) area += (qp - q0).Cross(q - q0).Dot(c.n3);
			qp = q;
			centre += q;
			lo[0] = MinT(lo[0], t.a); hi[0] = MaxT(hi[0], t.a);
			lo[1] = MinT(lo[1], t.b); hi[1] = MaxT(hi[1], t.b);
		}
		if (std::fabs(area) < 1e-9) continue;
		if (area < 0.0) std::reverse(poly.v, poly.v + poly.n);
		++st.polygons;
		centre = centre * (1.0 / poly.n);
		em.q0 = q0;

		const MaterialDef& mat = world.m.materials[f.mat];
		em.f = &f;
		em.fc = &c;
		em.sec = &out[c.section];
		em.period = mat.period;
		em.tol = rq.tolerance;
		em.lit = f.texel != 0xffffffffu;
		em.sm = f.smooth >= 0 ? &world.m.smooths[f.smooth] : nullptr;
		em.grow = mat.translucent || mat.water ? 0.0 : 0.0006;

		// Root cells: light grid cells merged to patches of at most ~4 m (2 m for fine periodic materials).
		const double maxPatch = mat.period <= 1.0 ? 2.0 : 4.0;
		const double ga = f.gstep[c.a], gb = f.gstep[c.b];
		int la = 0, lb = 0;
		while (ga * (double)(1 << la) < maxPatch * 0.5 && la < 8) ++la;
		while (gb * (double)(1 << lb) < maxPatch * 0.5 && lb < 8) ++lb;
		const int levels = MaxT(la, lb);
		const double ra = ga * (double)(1 << levels) > maxPatch ? ga * (double)(1 << la) : ga * (double)(1 << levels);
		const double rb = gb * (double)(1 << levels) > maxPatch ? gb * (double)(1 << lb) : gb * (double)(1 << levels);
		const double oa = f.gmin[c.a], ob = f.gmin[c.b];
		const int ia0 = (int)std::floor((lo[0] - oa) / ra + 1e-7), ia1 = (int)std::ceil((hi[0] - oa) / ra - 1e-7);
		const int ib0 = (int)std::floor((lo[1] - ob) / rb + 1e-7), ib1 = (int)std::ceil((hi[1] - ob) / rb - 1e-7);
		const int na = MaxT(1, ia1 - ia0), nb = MaxT(1, ib1 - ib0);
		for (int i = 0; i < na; ++i)
		{
			const double a0 = oa + (ia0 + i) * ra, a1 = a0 + ra;
			const TPoly* sp = &poly;
			if (na > 1)
			{
				TPoly tmp;
				ClipPoly(poly, 0, a0, -1.0, tmp);
				ClipPoly(tmp, 0, a1, 1.0, strip);
				sp = &strip;
			}
			if (sp->n < 3) continue;
			for (int j = 0; j < nb; ++j)
			{
				const double b0 = ob + (ib0 + j) * rb, b1 = b0 + rb;
				const TPoly* cp = sp;
				if (nb > 1)
				{
					TPoly tmp;
					ClipPoly(*sp, 1, b0, -1.0, tmp);
					ClipPoly(tmp, 1, b1, 1.0, cell);
					cp = &cell;
				}
				if (cp->n < 3) continue;
				double ca = 0.0, cb = 0.0;
				for (int k = 0; k < cp->n; ++k) { ca += cp->v[k].a; cb += cp->v[k].b; }
				const Vec3 cc = q0 + c.qa * (ca / cp->n - em.baseA) + c.qb * (cb / cp->n - em.baseB);
				const double dist = (cc - rq.eye).Len();
				const int drop = (int)std::floor(std::log(MaxT(1.0, dist / rq.lodDistance)) / std::log(2.0) + (1.0 - rq.lod));
				em.Cell(*cp, a0, a1, b0, b1, ClampT(levels - MaxT(0, drop), 0, 8));
			}
		}
	}
	out.resize(used);
	for (size_t i = 0; i < out.size(); ++i) { st.tris += (int)out[i].i.size() / 3; st.verts += (int)out[i].v.size(); }
	if (stats) *stats = st;
}

Vec3 ProbeIrradiance(const Vec3* p, const Vec4& n)
{
	Vec3 r;
	for (int k = 0; k < 4; ++k)
	{
		const double w = n.v[k] * n.v[k];
		r += p[k * 2 + (n.v[k] > 0.0 ? 1 : 0)] * w;
	}
	return r;
}

void AppendConvexSection(const Convex4& body, const Vec4& anchor, const Mat4& m, const Vec4& uvOrigin, const Mat4& uvAxes,
	const Vec3* probes8, MeshSection& out)
{
	std::vector<SlicePolygon> polys;
	SliceConvexReference(body, anchor, m, polys);
	for (size_t i = 0; i < polys.size(); ++i)
	{
		const SlicePolygon& sp = polys[i];
		const Vec4& n4 = body.planes[sp.plane].a;
		// Material axes: the three body axes least aligned with the face normal.
		int skip = 0;
		for (int k = 1; k < 4; ++k) if (std::fabs(uvAxes.c[k].Dot(n4)) > std::fabs(uvAxes.c[skip].Dot(n4))) skip = k;
		Vec4 t[3];
		int c = 0;
		for (int k = 0; k < 4; ++k) if (k != skip) t[c++] = uvAxes.c[k];
		Vec3 md(m.c[3].Dot(t[0]), m.c[3].Dot(t[1]), m.c[3].Dot(t[2]));
		md = md.Len() > 1e-9 ? md.Unit() : Vec3(0, 0, 1);
		float rgb[3] = {0.4f, 0.4f, 0.4f};
		if (probes8)
		{
			const Vec3 e = ProbeIrradiance(probes8, n4);
			rgb[0] = (float)e.x; rgb[1] = (float)e.y; rgb[2] = (float)e.z;
		}
		const uint32_t base = (uint32_t)out.v.size();
		for (size_t k = 0; k < sp.pts.size(); ++k)
		{
			const Vec4 x = anchor + m.c[0] * sp.pts[k].x + m.c[1] * sp.pts[k].y + m.c[2] * sp.pts[k].z - uvOrigin;
			const float u[3] = {(float)x.Dot(t[0]), (float)x.Dot(t[1]), (float)x.Dot(t[2])};
			MeshVertex v;
			for (int q = 0; q < 3; ++q) { v.p[q] = (float)sp.pts[k][q]; v.n[q] = (float)sp.normal[q]; v.t[q] = 0.0f; }
			v.uv[0] = u[0]; v.uv[1] = u[1]; v.uv[2] = u[1]; v.uv[3] = u[2]; v.uv[4] = u[2]; v.uv[5] = u[0];
			v.uv[6] = (float)(md.z * md.z);
			v.uv[7] = (float)(md.x * md.x);
			EncodeLight(rgb, v.c);
			out.v.push_back(v);
		}
		for (size_t k = 1; k + 1 < sp.pts.size(); ++k)
		{
			out.i.push_back(base);
			out.i.push_back(base + (uint32_t)k);
			out.i.push_back(base + (uint32_t)k + 1);
		}
	}
}

} // namespace to4
