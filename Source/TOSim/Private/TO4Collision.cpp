#include "TO4Sim.h"

namespace to4
{

static const double kPlaneTol = 1e-7;

void CollisionWorld::Build(const World& w, const BodyShape& body)
{
	shape = body;
	cells.clear();
	solids.clear();
	balls.clear();
	for (size_t i = 0; i < w.m.freeCells.size(); ++i)
	{
		Body b;
		b.source = (int)i;
		b.gate = -1;
		const std::vector<BodyPlane>& pl = w.m.freeCells[i].planes;
		for (size_t k = 0; k < pl.size(); ++k) b.planes.push_back(Plane4(pl[k].p.a, pl[k].p.b - body.Support(pl[k].p.a)));
		b.box = w.freeGeo[i].box;
		// Axis aligned shrink of the bounds; the planes stay authoritative.
		for (int k = 0; k < 4; ++k)
		{
			b.box.hi.v[k] -= body.Support(Vec4::Axis(k));
			b.box.lo.v[k] += body.Support(-Vec4::Axis(k));
		}
		b.box.Grow(1e-3);
		cells.push_back(b);
	}
	for (size_t i = 0; i < w.m.solids.size(); ++i)
	{
		const BodyDef& d = w.m.solids[i];
		if (!d.collide) continue;
		const Convex4& geo = w.solidGeo[i];
		Body b;
		b.source = (int)i;
		b.gate = d.gate;
		const std::vector<BodyPlane>& pl = d.planes;
		const int n = (int)pl.size();
		for (int k = 0; k < n; ++k) b.planes.push_back(Plane4(pl[k].p.a, pl[k].p.b + body.SupportNeg(pl[k].p.a)));
		// Bevels: tangent planes of the Minkowski sum along sharp edges, they only cut excess mitres.
		std::vector<std::vector<uint8_t>> on(n, std::vector<uint8_t>(geo.verts.size(), 0));
		for (int k = 0; k < n; ++k) for (size_t v = 0; v < geo.verts.size(); ++v) on[k][v] = std::fabs(pl[k].p.Dist(geo.verts[v])) < 1e-6;
		std::vector<Vec4> normals;
		for (int a = 0; a < n; ++a)
			for (int c = a + 1; c < n; ++c)
			{
				if (!body.sphere && (std::fabs(pl[a].p.a.v[1]) > 0.2 || std::fabs(pl[c].p.a.v[1]) > 0.2)) continue;
				int shared = 0;
				for (size_t v = 0; v < geo.verts.size(); ++v) shared += on[a][v] && on[c][v];
				if (shared < 3) continue;
				const double cs = pl[a].p.a.Dot(pl[c].p.a);
				if (cs > 0.9 || cs < -0.98) continue;
				normals.push_back((pl[a].p.a + pl[c].p.a).Unit());
				if (!body.sphere) continue;
				for (int e = c + 1; e < n; ++e)
				{
					int s3 = 0;
					for (size_t v = 0; v < geo.verts.size(); ++v) s3 += on[a][v] && on[c][v] && on[e][v];
					if (s3 < 2) continue;
					normals.push_back((pl[a].p.a + pl[c].p.a + pl[e].p.a).Unit());
					for (int g = e + 1; g < n; ++g)
					{
						int s4 = 0;
						for (size_t v = 0; v < geo.verts.size(); ++v) s4 += on[a][v] && on[c][v] && on[e][v] && on[g][v];
						if (s4 >= 1) normals.push_back((pl[a].p.a + pl[c].p.a + pl[e].p.a + pl[g].p.a).Unit());
					}
				}
			}
		for (size_t k = 0; k < normals.size(); ++k) b.planes.push_back(Plane4(normals[k], geo.Support(normals[k]) + body.SupportNeg(normals[k])));
		b.box = geo.box;
		for (int k = 0; k < 4; ++k)
		{
			b.box.hi.v[k] += body.SupportNeg(Vec4::Axis(k));
			b.box.lo.v[k] -= body.SupportNeg(-Vec4::Axis(k));
		}
		// The support planes of the axes belong to the sum as well: without them a mitre could stick out of the culling box.
		for (int k = 0; k < 8; ++k)
		{
			const Vec4 a = Vec4::Axis(k >> 1) * (k & 1 ? -1.0 : 1.0);
			bool have = false;
			for (size_t q = 0; q < b.planes.size() && !have; ++q) have = b.planes[q].a.Dot(a) > 1.0 - 1e-9;
			if (!have) b.planes.push_back(Plane4(a, k & 1 ? -b.box.lo.v[k >> 1] : b.box.hi.v[k >> 1]));
		}
		b.box.Grow(1e-3);
		solids.push_back(b);
	}
	for (size_t i = 0; i < w.m.spheres.size(); ++i)
	{
		if (!w.m.spheres[i].collide) continue;
		Ball s;
		s.c = w.m.spheres[i].c;
		s.r = w.m.spheres[i].r;
		s.source = (int)i;
		balls.push_back(s);
	}
}

static bool SegBox(const Aabb4& b, const Vec4& p, const Vec4& q)
{
	for (int k = 0; k < 4; ++k)
	{
		const double lo = MinT(p.v[k], q.v[k]), hi = MaxT(p.v[k], q.v[k]);
		if (hi < b.lo.v[k] || lo > b.hi.v[k]) return false;
	}
	return true;
}

// Entry of p + t d into the open set { x : dist(x, axis) < rho }, axis = vertical segment above/below c (or the point c).
static bool BallEntry(const BodyShape& s, const Vec4& c, double rad, const Vec4& p, const Vec4& d, double& tOut, Vec4& nOut)
{
	const double rho = rad + s.radius;
	const double y0 = s.sphere ? 0.0 : -(s.height - s.radius), y1 = s.sphere ? 0.0 : -s.radius;
	// centre of the forbidden vertical capsule: c + [y0, y1] * u
	double best = 2.0;
	Vec4 bn;
	for (int part = 0; part < 3; ++part)
	{
		Vec4 o = p - c, dd = d;
		if (part == 0) { if (s.sphere) continue; o.v[1] = 0; dd.v[1] = 0; }
		else if (part == 1) o.v[1] -= y0;
		else o.v[1] -= y1;
		const double a = dd.Len2(), b = o.Dot(dd), q = o.Len2() - rho * rho;
		if (a < 1e-18) continue;
		const double disc = b * b - a * q;
		if (disc <= 0.0) continue;
		const double t = (-b - std::sqrt(disc)) / a;
		if (t >= best) continue;
		double tt = t;
		if (t < 0.0)
		{
			if (q < -1e-7 && b < 0.0) tt = 0.0; // already touching and moving further in
			else continue;
		}
		const Vec4 x = p + d * tt;
		if (part == 0 && (x.v[1] - c.v[1] < y0 || x.v[1] - c.v[1] > y1)) continue;
		if (part == 1 && !s.sphere && x.v[1] - c.v[1] > y0 + 1e-9) continue;
		if (part == 2 && !s.sphere && x.v[1] - c.v[1] < y1 - 1e-9) continue;
		best = tt;
		Vec4 n = x - c;
		if (part == 0) n.v[1] = 0; else n.v[1] -= part == 1 ? y0 : y1;
		bn = -n.Unit();
	}
	if (best > 1.0) return false;
	tOut = best;
	nOut = bn;
	return true;
}

void CollisionWorld::Sweep(const Vec4& p, const Vec4& d, const std::vector<Vec4>& go, SweepHit& h) const
{
	h = SweepHit();
	const Vec4 q = p + d;
	struct Iv { double lo, hi; int cell, plane; };
	Iv iv[64];
	int cnt = 0;
	for (size_t i = 0; i < cells.size() && cnt < 64; ++i)
	{
		const Body& b = cells[i];
		if (!SegBox(b.box, p, q)) continue;
		double lo = -1e300, hi = 1e300;
		int ex = -1;
		bool ok = true;
		for (size_t k = 0; k < b.planes.size(); ++k)
		{
			double v = b.planes[k].Dist(p) - kPlaneTol;
			const double s = b.planes[k].a.Dot(d);
			// A body resting on two coplanar supports may sit one rounding error past the tolerance.
			if (v > 0.0 && v < kPlaneTol) v = 0.0;
			if (std::fabs(s) < 1e-15) { if (v > 0.0) { ok = false; break; } continue; }
			const double t = -v / s;
			if (s > 0.0) { if (t < hi) { hi = t; ex = (int)k; } }
			else if (t > lo) lo = t;
			if (lo > hi) { ok = false; break; }
		}
		if (!ok || hi < 0.0 || lo > 1.0) continue;
		Iv& x = iv[cnt++];
		x.lo = lo; x.hi = hi; x.cell = b.source; x.plane = ex;
	}
	double reach = 0.0;
	int last = -1;
	bool any = false;
	for (;;)
	{
		int best = -1;
		for (int i = 0; i < cnt; ++i)
			if (iv[i].lo <= reach + 1e-9 && iv[i].hi >= reach && (best < 0 || iv[i].hi > iv[best].hi)) best = i;
		if (best < 0) break;
		any = true;
		last = best;
		if (iv[best].hi <= reach + 1e-12) break;
		reach = iv[best].hi;
		if (reach >= 1.0) break;
	}
	if (!any)
	{
		h.t = 0.0;
		h.hit = true;
		return;
	}
	if (reach < 1.0)
	{
		h.hit = true;
		h.t = reach;
		h.cell = iv[last].cell;
		h.plane = iv[last].plane;
		for (size_t i = 0; i < cells.size(); ++i)
			if (cells[i].source == h.cell) { h.n = cells[i].planes[h.plane].a; break; }
	}
	for (size_t i = 0; i < solids.size(); ++i)
	{
		const Body& b = solids[i];
		Vec4 p0 = p;
		if (b.gate >= 0 && b.gate < (int)go.size()) p0 -= go[b.gate];
		if (!SegBox(b.box, p0, p0 + d)) continue;
		double lo = -1e300, hi = 1e300;
		int en = -1, shallow = -1;
		double depth = -1e300;
		bool ok = true;
		for (size_t k = 0; k < b.planes.size(); ++k)
		{
			const double v = b.planes[k].Dist(p0) + kPlaneTol, s = b.planes[k].a.Dot(d);
			if (v > depth) { depth = v; shallow = (int)k; }
			if (std::fabs(s) < 1e-15) { if (v >= 0.0) { ok = false; break; } continue; }
			const double t = -v / s;
			if (s > 0.0) { if (t < hi) hi = t; }
			else if (t > lo) { lo = t; en = (int)k; }
			if (lo >= hi) { ok = false; break; }
		}
		if (!ok || hi <= 0.0) continue;
		if (lo < 0.0)
		{
			// Already inside (numerical contact): block only motion that goes deeper.
			if (shallow < 0 || b.planes[shallow].a.Dot(d) >= 0.0) continue;
			lo = 0.0;
			en = shallow;
		}
		if (lo < h.t)
		{
			h.t = lo;
			h.hit = true;
			h.n = -b.planes[en].a;
			h.solid = b.source;
			h.cell = -1;
			h.sphere = -1;
			h.plane = en;
		}
	}
	for (size_t i = 0; i < balls.size(); ++i)
	{
		double t;
		Vec4 n;
		if (BallEntry(shape, balls[i].c, balls[i].r, p, d, t, n) && t < h.t)
		{
			h.t = t;
			h.hit = true;
			h.n = n;
			h.sphere = balls[i].source;
			h.cell = -1;
			h.solid = -1;
			h.plane = -1;
		}
	}
}

bool CollisionWorld::Inside(const Vec4& p, const std::vector<Vec4>& go, double eps) const
{
	bool in = false;
	for (size_t i = 0; i < cells.size() && !in; ++i)
	{
		bool ok = true;
		for (size_t k = 0; k < cells[i].planes.size() && ok; ++k) ok = cells[i].planes[k].Dist(p) <= eps;
		in = ok;
	}
	if (!in) return false;
	for (size_t i = 0; i < solids.size(); ++i)
	{
		Vec4 p0 = p;
		if (solids[i].gate >= 0 && solids[i].gate < (int)go.size()) p0 -= go[solids[i].gate];
		bool ins = true;
		for (size_t k = 0; k < solids[i].planes.size() && ins; ++k) ins = solids[i].planes[k].Dist(p0) < -eps;
		if (ins) return false;
	}
	for (size_t i = 0; i < balls.size(); ++i)
	{
		Vec4 o = p - balls[i].c;
		if (!shape.sphere) o.v[1] = o.v[1] - ClampT(o.v[1], -(shape.height - shape.radius), -shape.radius);
		if (o.Len() < balls[i].r + shape.radius - eps) return false;
	}
	return true;
}

bool CollisionWorld::Free(Vec4& p, const std::vector<Vec4>& go, double reach) const
{
	const double gap = 1e-6;
	Vec4 q = p;
	for (int it = 0; it < 16 && (q - p).Len() <= reach; ++it)
	{
		if (Inside(q, go, 1e-8)) { p = q; return true; }
		// into the cell that is missed by the least
		int best = -1;
		double least = 1e30;
		for (size_t i = 0; i < cells.size(); ++i)
		{
			double out = 0.0;
			for (size_t k = 0; k < cells[i].planes.size(); ++k) out = MaxT(out, cells[i].planes[k].Dist(q));
			if (out < least) { least = out; best = (int)i; }
		}
		if (best >= 0 && least > 0.0)
			for (size_t k = 0; k < cells[best].planes.size(); ++k)
			{
				const double t = cells[best].planes[k].Dist(q);
				if (t > 0.0) q -= cells[best].planes[k].a * (t + gap);
			}
		// out of the solids through their nearest faces
		for (size_t i = 0; i < solids.size(); ++i)
		{
			Vec4 p0 = q;
			if (solids[i].gate >= 0 && solids[i].gate < (int)go.size()) p0 -= go[solids[i].gate];
			double most = -1e30;
			int face = -1;
			for (size_t k = 0; k < solids[i].planes.size() && most < 0.0; ++k)
			{
				const double t = solids[i].planes[k].Dist(p0);
				if (t > most) { most = t; face = (int)k; }
			}
			if (face >= 0 && most < 0.0) q += solids[i].planes[face].a * (gap - most);
		}
		for (size_t i = 0; i < balls.size(); ++i)
		{
			Vec4 o = q - balls[i].c;
			if (!shape.sphere) o.v[1] = o.v[1] - ClampT(o.v[1], -(shape.height - shape.radius), -shape.radius);
			const double l = o.Len(), need = balls[i].r + shape.radius;
			if (l < need && l > 1e-6) q += o * ((need + gap - l) / l);
		}
	}
	// Between faces that push against each other: the nearest free place on growing distances, 80 directions.
	for (double r = 0.01; r <= reach; r += 0.01)
		for (int c = 1; c < 81; ++c)
		{
			Vec4 d(c % 3 - 1, c / 3 % 3 - 1, c / 9 % 3 - 1, c / 27 - 1);
			if (d.Len2() < 0.5) continue;
			q = p + d.Unit() * r;
			if (Inside(q, go, 1e-8)) { p = q; return true; }
		}
	return false;
}

double CollisionWorld::Ray(const World& w, const Vec4& o, const Vec4& dir, double maxDist, const std::vector<Vec4>& go, int& solid, int& cell, int& sphere) const
{
	solid = cell = sphere = -1;
	const Vec4 d = dir * maxDist;
	struct Iv { double lo, hi; int cell; };
	std::vector<Iv> iv;
	for (size_t i = 0; i < w.freeGeo.size(); ++i)
	{
		if (!SegBox(w.freeGeo[i].box, o, o + d)) continue;
		double a = -1e-9, b = 1.0;
		if (!w.freeGeo[i].ClipSegment(o, d, a, b)) continue;
		Iv x;
		x.lo = a; x.hi = b; x.cell = (int)i;
		iv.push_back(x);
	}
	double reach = 0.0;
	for (;;)
	{
		int best = -1;
		for (size_t i = 0; i < iv.size(); ++i) if (iv[i].lo <= reach + 1e-9 && iv[i].hi > reach + 1e-12 && (best < 0 || iv[i].hi > iv[best].hi)) best = (int)i;
		if (best < 0) break;
		reach = iv[best].hi;
		cell = iv[best].cell;
		if (reach >= 1.0) break;
	}
	for (size_t i = 0; i < w.solidGeo.size(); ++i)
	{
		const int g = w.m.solids[i].gate;
		Vec4 p0 = o;
		if (g >= 0 && g < (int)go.size()) p0 -= go[g];
		if (!SegBox(w.solidGeo[i].box, p0, p0 + d)) continue;
		double a = -1e300, b = 1.0;
		if (!w.solidGeo[i].ClipSegment(p0, d, a, b) || b < 0.0 || a >= b) continue;
		if (a < 0.0) a = 0.0;
		if (a < reach) { reach = a; solid = (int)i; cell = -1; sphere = -1; }
	}
	for (size_t i = 0; i < w.m.spheres.size(); ++i)
	{
		if (w.m.materials[w.m.spheres[i].mat].translucent) continue; // one can look and point through a glass veil
		const Vec4 q = o - w.m.spheres[i].c;
		const double b = q.Dot(dir), c = q.Len2() - w.m.spheres[i].r * w.m.spheres[i].r, disc = b * b - c;
		if (disc <= 0.0 || c < 0.0) continue;
		const double t = (-b - std::sqrt(disc)) / maxDist;
		if (t > 0.0 && t < reach) { reach = t; solid = cell = -1; sphere = (int)i; }
	}
	return reach * maxDist;
}

} // namespace to4
