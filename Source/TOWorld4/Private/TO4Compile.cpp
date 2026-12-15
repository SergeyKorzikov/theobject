// Offline four dimensional CSG: boundary of (union of free cells) minus (solids).
#include "TO4World.h"

#include <array>
#include <map>

#include <cstdio>
#include <map>

namespace to4
{

const char* PlaneName(int plane)
{
	static const char* names[6] = {"XY", "XZ", "XW", "YZ", "YW", "ZW"};
	return plane >= 0 && plane < 6 ? names[plane] : "?";
}

void PlaneAxes(int plane, int& a, int& b)
{
	static const int ax[6][2] = {{0, 1}, {0, 2}, {0, 3}, {1, 2}, {1, 3}, {2, 3}};
	plane = ClampT(plane, 0, 5);
	a = ax[plane][0];
	b = ax[plane][1];
}

void DefaultFrame(const Vec4& n, UvFrame& f)
{
	f.o = Vec4();
	int major = -1;
	for (int i = 0; i < 4; ++i) if (std::fabs(n.v[i]) > 1.0 - 1e-9) major = i;
	if (major >= 0)
	{
		// Horizontal first, vertical second, hidden axis last.
		static const int order[4][3] = {{2, 1, 3}, {0, 2, 3}, {0, 1, 3}, {0, 1, 2}};
		for (int k = 0; k < 3; ++k) f.t[k] = Vec4::Axis(order[major][k]);
		return;
	}
	Vec4 used[4];
	used[0] = n;
	int cnt = 1;
	Vec4 res[3];
	bool have[3] = {false, false, false};
	// Up projected to the face is the second tangent whenever it is not degenerate.
	if (std::fabs(n.v[1]) < 0.95)
	{
		Vec4 up(0, 1, 0, 0);
		up -= n * up.Dot(n);
		res[1] = up.Unit();
		have[1] = true;
		used[cnt++] = res[1];
	}
	const int pref[4] = {3, 0, 2, 1};
	int slotOrder[3] = {2, 0, 1};
	int slot = 0;
	for (int k = 0; k < 4 && cnt < 4; ++k)
	{
		Vec4 e = Vec4::Axis(pref[k]);
		for (int pass = 0; pass < 2; ++pass)
			for (int i = 0; i < cnt; ++i) e -= used[i] * e.Dot(used[i]);
		if (e.Len() < 0.2 && k < 3) continue;
		if (e.Len() < 1e-6) continue;
		while (slot < 3 && have[slotOrder[slot]]) ++slot;
		if (slot >= 3) break;
		res[slotOrder[slot]] = e.Unit();
		have[slotOrder[slot]] = true;
		used[cnt++] = e.Unit();
	}
	for (int k = 0; k < 3; ++k) f.t[k] = res[k];
}

namespace
{
const double kTol = 1e-6;

struct Half3 { Vec3 n; double d; };

struct FacetSpace
{
	Vec4 n;      // outward normal of the body
	double d;
	Vec4 o;      // point on the hyperplane
	Vec4 t[3];
	Vec4 At(const Vec3& u) const { return o + t[0] * u.x + t[1] * u.y + t[2] * u.z; }
};

// Expresses the planes of a body inside the facet, testing the point shifted by side*eps along n.
// Returns false when the shifted facet can not touch the body.
bool Restrict(const std::vector<BodyPlane>& planes, const FacetSpace& fs, double side, std::vector<Half3>& out, bool* coplanarSame = nullptr, bool* coplanarOpposite = nullptr)
{
	out.clear();
	if (coplanarSame) *coplanarSame = false;
	if (coplanarOpposite) *coplanarOpposite = false;
	for (size_t i = 0; i < planes.size(); ++i)
	{
		const Vec4& a = planes[i].p.a;
		const double b = planes[i].p.b;
		const double an = a.Dot(fs.n);
		if (std::fabs(an) > 1.0 - 1e-10)
		{
			const double v = a.Dot(fs.o) - b; // <= 0 means inside
			if (std::fabs(v) <= kTol)
			{
				// Coincident hyperplane: decide by the shifted point.
				if (an * side > 0.0) return false;
				if (coplanarSame && an > 0.0) *coplanarSame = true;
				if (coplanarOpposite && an < 0.0) *coplanarOpposite = true;
				continue;
			}
			if (v > 0.0) return false;
			continue;
		}
		Half3 h;
		h.n = Vec3(a.Dot(fs.t[0]), a.Dot(fs.t[1]), a.Dot(fs.t[2]));
		h.d = b - a.Dot(fs.o);
		const double l = h.n.Len();
		h.n = h.n * (1.0 / l);
		h.d /= l;
		out.push_back(h);
	}
	return true;
}

bool Touches(const Poly3& p, const std::vector<Half3>& hs)
{
	for (size_t i = 0; i < hs.size(); ++i)
	{
		double lo = 1e300;
		for (size_t k = 0; k < p.v.size(); ++k) lo = MinT(lo, hs[i].n.Dot(p.v[k]) - hs[i].d);
		if (lo >= -kTol) return false;
	}
	return true;
}

bool Solid3(const Poly3& p)
{
	if (p.Empty()) return false;
	return p.Volume() > 1e-9;
}

// list <- list minus body. When kept is given the intersection is appended to it.
void Subtract(std::vector<Poly3>& list, const std::vector<Half3>& hs, std::vector<Poly3>* kept = nullptr)
{
	std::vector<Poly3> res;
	for (size_t i = 0; i < list.size(); ++i)
	{
		if (!Touches(list[i], hs)) { res.push_back(list[i]); continue; }
		Poly3 cur = list[i];
		std::vector<Poly3> cutOff;
		std::vector<uint8_t> used(hs.size(), 0);
		bool alive = true;
		for (size_t step = 0; step < hs.size() && alive; ++step)
		{
			// Remove the largest outside part first: fewer fragments.
			int best = -1;
			double bestD = kTol;
			for (size_t k = 0; k < hs.size(); ++k)
			{
				if (used[k]) continue;
				double hi = -1e300;
				for (size_t q = 0; q < cur.v.size(); ++q) hi = MaxT(hi, hs[k].n.Dot(cur.v[q]) - hs[k].d);
				if (hi <= kTol) { used[k] = 1; continue; }
				if (hi > bestD) { bestD = hi; best = (int)k; }
			}
			if (best < 0) break;
			used[best] = 1;
			Poly3 in, out;
			cur.Split(hs[best].n, hs[best].d, kTol * 0.1, &in, &out);
			if (Solid3(out)) cutOff.push_back(out);
			cur = in;
			alive = Solid3(cur);
		}
		if (!alive && cutOff.empty()) { res.push_back(list[i]); continue; }
		if (!alive)
		{
			// Nothing of substance inside: keep the original polytope in one part.
			res.push_back(list[i]);
			continue;
		}
		for (size_t k = 0; k < cutOff.size(); ++k) res.push_back(cutOff[k]);
		if (kept) kept->push_back(cur);
	}
	list.swap(res);
}

FacetSpace MakeSpace(const Manifest& m, const BodyPlane& bp)
{
	FacetSpace fs;
	fs.n = bp.p.a;
	fs.d = bp.p.b;
	UvFrame f;
	if (bp.frame >= 0) f = m.uvFrames[bp.frame];
	else DefaultFrame(fs.n, f);
	// Origin moved to the hyperplane, tangents re-orthogonalised against the normal.
	fs.o = f.o - fs.n * (fs.n.Dot(f.o) - fs.d);
	Vec4 used[4];
	used[0] = fs.n;
	for (int k = 0; k < 3; ++k)
	{
		Vec4 t = f.t[k];
		for (int pass = 0; pass < 2; ++pass)
			for (int i = 0; i <= k; ++i) t -= used[i] * t.Dot(used[i]);
		fs.t[k] = t.Unit();
		used[k + 1] = fs.t[k];
	}
	return fs;
}

bool FacetPoly(const BodyDef& b, const Convex4& geo, size_t plane, const FacetSpace& fs, Poly3& out)
{
	const Vec3 c(fs.t[0].Dot(geo.box.Center() - fs.o), fs.t[1].Dot(geo.box.Center() - fs.o), fs.t[2].Dot(geo.box.Center() - fs.o));
	const double ext = geo.box.Extent().Len() + 1.0;
	out = Poly3::Cube(ext);
	for (size_t i = 0; i < out.v.size(); ++i) out.v[i] += c;
	for (size_t i = 0; i < b.planes.size(); ++i)
	{
		if (i == plane) continue;
		const Vec4& a = b.planes[i].p.a;
		const double an = a.Dot(fs.n);
		if (std::fabs(an) > 1.0 - 1e-12) continue;
		Vec3 n(a.Dot(fs.t[0]), a.Dot(fs.t[1]), a.Dot(fs.t[2]));
		double d = b.planes[i].p.b - a.Dot(fs.o);
		const double l = n.Len();
		n = n * (1.0 / l);
		d /= l;
		Poly3 in;
		out.Split(n, d, 1e-9, &in, nullptr);
		out = in;
		if (!Solid3(out)) return false;
	}
	return true;
}

// Extents of one light grid inside its hyperface.
struct GridBox
{
	double lo[3], hi[3], step[3];
	bool alive;
	int Nodes(int c) const { return ClampT((int)std::ceil(MaxT(hi[c] - lo[c], 1e-3) / step[c] - 1e-6) + 1, 2, 1000); }
	double Count() const { return (double)Nodes(0) * Nodes(1) * Nodes(2); }
};

// Adjacent coplanar facets of one space and one material are lit by a common grid: no seams between the parts of a wall.
void ShareGrids(const Manifest& m, std::vector<Facet>& facets, std::vector<GridBox>& grids)
{
	std::map<std::array<int, 7>, std::vector<int>> planes;
	for (size_t i = 0; i < facets.size(); ++i)
	{
		const Facet& f = facets[i];
		if (f.smooth >= 0 || f.gate >= 0 || m.materials[f.mat].emissive.Len2() > 0.0) continue;
		std::array<int, 7> k;
		for (int c = 0; c < 4; ++c) k[c] = (int)std::floor(f.n.v[c] * 10000.0 + 0.5);
		k[4] = (int)std::floor(f.d * 10000.0 + 0.5);
		k[5] = f.group;
		k[6] = f.mat;
		planes[k].push_back((int)i);
	}
	for (std::map<std::array<int, 7>, std::vector<int>>::iterator it = planes.begin(); it != planes.end(); ++it)
	{
		std::vector<int>& v = it->second;
		for (bool changed = v.size() > 1; changed;)
		{
			changed = false;
			for (size_t a = 0; a < v.size(); ++a)
				for (size_t b = a + 1; b < v.size(); ++b)
				{
					GridBox& x = grids[v[a]];
					const GridBox& y = grids[v[b]];
					const Facet &fx = facets[v[a]], &fy = facets[v[b]];
					GridBox u = x;
					bool ok = (fx.o - fy.o).Len2() < 1e-12;
					for (int c = 0; c < 3 && ok; ++c)
					{
						ok = fx.t[c].Dot(fy.t[c]) > 1.0 - 1e-9 && std::fabs(x.step[c] - y.step[c]) < 1e-6 && x.lo[c] - 0.12 < y.hi[c] && y.lo[c] - 0.12 < x.hi[c];
						u.lo[c] = MinT(x.lo[c], y.lo[c]);
						u.hi[c] = MaxT(x.hi[c], y.hi[c]);
					}
					if (!ok || u.Count() > 1.35 * (x.Count() + y.Count()) + 64.0) continue;
					x = u;
					grids[v[b]].alive = false;
					facets[v[b]].grid = v[a];
					v.erase(v.begin() + (std::ptrdiff_t)b);
					--b;
					changed = true;
				}
		}
	}
	for (size_t i = 0; i < facets.size(); ++i)
	{
		int g = (int)i;
		while (facets[g].grid != g) g = facets[g].grid;
		facets[i].grid = g;
		const GridBox& b = grids[g];
		for (int c = 0; c < 3; ++c)
		{
			const double ext = MaxT(b.hi[c] - b.lo[c], 1e-3);
			const int n = b.Nodes(c);
			facets[i].dim[c] = n;
			facets[i].gmin[c] = (float)b.lo[c];
			facets[i].gstep[c] = (float)(ext / (n - 1));
		}
	}
}

bool SeparatedBy(const std::vector<BodyPlane>& planes, const Convex4& other, double tol)
{
	for (size_t i = 0; i < planes.size(); ++i)
	{
		double lo = 1e300;
		for (size_t k = 0; k < other.verts.size(); ++k) lo = MinT(lo, planes[i].p.Dist(other.verts[k]));
		if (lo > tol) return true;
	}
	return false;
}
} // namespace

static bool BuildGeo(const BodyDef& b, Convex4& g, std::string& err)
{
	g = Convex4();
	for (size_t i = 0; i < b.planes.size(); ++i) g.planes.push_back(b.planes[i].p);
	g.BuildVertices();
	if (g.verts.size() < 5) { err = "degenerate body " + b.name; return false; }
	const Vec4 e = g.box.Extent();
	for (int i = 0; i < 4; ++i)
		if (!(e.v[i] < 400.0)) { err = "unbounded body " + b.name; return false; }
	return true;
}

void World::PrepareGeometry()
{
	std::string err;
	freeGeo.assign(m.freeCells.size(), Convex4());
	solidGeo.assign(m.solids.size(), Convex4());
	bounds = Aabb4();
	for (size_t i = 0; i < m.freeCells.size(); ++i) { BuildGeo(m.freeCells[i], freeGeo[i], err); bounds.Add(freeGeo[i].box); }
	for (size_t i = 0; i < m.solids.size(); ++i) BuildGeo(m.solids[i], solidGeo[i], err);
}

bool World::Compile(const Manifest& manifest, std::string& err, std::string* log)
{
	m = manifest;
	facets.clear();
	pieces.clear();
	verts.clear();
	edges.clear();
	texels.clear();
	const size_t nf = m.freeCells.size(), ns = m.solids.size();
	freeGeo.assign(nf, Convex4());
	solidGeo.assign(ns, Convex4());
	bounds = Aabb4();
	for (size_t i = 0; i < nf; ++i)
	{
		if (!BuildGeo(m.freeCells[i], freeGeo[i], err)) return false;
		bounds.Add(freeGeo[i].box);
	}
	for (size_t i = 0; i < ns; ++i)
		if (!BuildGeo(m.solids[i], solidGeo[i], err)) return false;

	// Neighbour lists.
	std::vector<std::vector<int>> ff(nf), fsn(nf), sf(ns), ss(ns);
	for (size_t i = 0; i < nf; ++i)
	{
		Aabb4 bi = freeGeo[i].box;
		bi.Grow(1e-5);
		for (size_t j = 0; j < nf; ++j)
			if (i != j && bi.Overlaps(freeGeo[j].box) && !SeparatedBy(m.freeCells[i].planes, freeGeo[j], 1e-5) && !SeparatedBy(m.freeCells[j].planes, freeGeo[i], 1e-5)) ff[i].push_back((int)j);
		for (size_t j = 0; j < ns; ++j)
			if (m.solids[j].gate < 0 && bi.Overlaps(solidGeo[j].box) && !SeparatedBy(m.freeCells[i].planes, solidGeo[j], 1e-5) && !SeparatedBy(m.solids[j].planes, freeGeo[i], 1e-5))
			{
				fsn[i].push_back((int)j);
				sf[j].push_back((int)i);
			}
	}
	for (size_t i = 0; i < ns; ++i)
	{
		if (m.solids[i].gate >= 0) continue;
		Aabb4 bi = solidGeo[i].box;
		bi.Grow(1e-5);
		for (size_t j = 0; j < ns; ++j)
			if (i != j && m.solids[j].gate < 0 && bi.Overlaps(solidGeo[j].box) && !SeparatedBy(m.solids[i].planes, solidGeo[j], 1e-5) && !SeparatedBy(m.solids[j].planes, solidGeo[i], 1e-5)) ss[i].push_back((int)j);
	}

	std::vector<Half3> hs;
	std::vector<GridBox> grids;
	for (int pass = 0; pass < 2; ++pass)
	{
		const std::vector<BodyDef>& bodies = pass == 0 ? m.freeCells : m.solids;
		const std::vector<Convex4>& geos = pass == 0 ? freeGeo : solidGeo;
		for (size_t bi = 0; bi < bodies.size(); ++bi)
		{
			const BodyDef& b = bodies[bi];
			if (m.materials[b.planes[0].mat].id == "Void") continue;
			for (size_t pi = 0; pi < b.planes.size(); ++pi)
			{
				const FacetSpace fs = MakeSpace(m, b.planes[pi]);
				Poly3 whole;
				if (!FacetPoly(b, geos[bi], pi, fs, whole)) continue;
				std::vector<Poly3> list;
				list.push_back(whole);
				if (pass == 0)
				{
					for (size_t k = 0; k < ff[bi].size() && !list.empty(); ++k)
					{
						const int j = ff[bi][k];
						// Free space continues on the other side.
						if (Restrict(m.freeCells[j].planes, fs, +1.0, hs)) Subtract(list, hs);
						// The same boundary owned by another cell.
						const bool owner = m.freeCells[j].priority < b.priority || (m.freeCells[j].priority == b.priority && j < (int)bi);
						bool same = false;
						if (owner && Restrict(m.freeCells[j].planes, fs, -1.0, hs, &same) && same) Subtract(list, hs);
					}
					for (size_t k = 0; k < fsn[bi].size() && !list.empty(); ++k)
					{
						const std::vector<BodyPlane>& sp = m.solids[fsn[bi][k]].planes;
						if (Restrict(sp, fs, -1.0, hs)) Subtract(list, hs);
						// A solid that ends exactly in this face: its own face is the visible one.
						bool opposite = false;
						if (Restrict(sp, fs, +1.0, hs, nullptr, &opposite) && opposite) Subtract(list, hs);
					}
				}
				else if (b.gate < 0)
				{
					std::vector<Poly3> vis;
					for (size_t k = 0; k < sf[bi].size() && !list.empty(); ++k)
						if (Restrict(m.freeCells[sf[bi][k]].planes, fs, +1.0, hs)) Subtract(list, hs, &vis);
					list.swap(vis);
					for (size_t k = 0; k < ss[bi].size() && !list.empty(); ++k)
					{
						const int j = ss[bi][k];
						if (Restrict(m.solids[j].planes, fs, +1.0, hs)) Subtract(list, hs);
						const bool owner = m.solids[j].priority < b.priority || (m.solids[j].priority == b.priority && j < (int)bi);
						bool same = false;
						if (owner && Restrict(m.solids[j].planes, fs, -1.0, hs, &same) && same) Subtract(list, hs);
					}
				}
				if (list.empty()) continue;

				Facet f;
				const double s = pass == 0 ? -1.0 : 1.0;
				f.n = fs.n * s;
				f.d = fs.d * s;
				f.o = fs.o;
				for (int k = 0; k < 3; ++k) f.t[k] = fs.t[k];
				f.mat = b.planes[pi].mat;
				f.smooth = b.planes[pi].smooth;
				f.group = b.group;
				f.body = pass == 0 ? (int)bi : ~(int)bi;
				f.gate = b.gate;
				Vec3 lo(1e30, 1e30, 1e30), hi(-1e30, -1e30, -1e30);
				const int facetIndex = (int)facets.size();
				for (size_t k = 0; k < list.size(); ++k)
				{
					const Poly3& q = list[k];
					if (q.v.size() > 250 || q.faces.size() > 250) { err = "facet too complex in " + b.name; return false; }
					Piece pc;
					pc.facet = facetIndex;
					pc.vert = (uint32_t)verts.size();
					pc.edge = (uint32_t)edges.size();
					pc.nv = (uint16_t)q.v.size();
					pc.nf = (uint16_t)q.faces.size();
					pc.pad = 0;
					for (size_t v = 0; v < q.v.size(); ++v)
					{
						const Vec4 x = fs.At(q.v[v]);
						std::array<float, 4> a;
						for (int c = 0; c < 4; ++c) a[c] = (float)x.v[c];
						verts.push_back(a);
						for (int c = 0; c < 3; ++c) { lo[c] = MinT(lo[c], q.v[v][c]); hi[c] = MaxT(hi[c], q.v[v][c]); }
					}
					std::map<std::pair<int, int>, int> em;
					for (size_t fi = 0; fi < q.faces.size(); ++fi)
						for (size_t e = 0; e < q.faces[fi].size(); ++e)
						{
							const int a = q.faces[fi][e], c = q.faces[fi][(e + 1) % q.faces[fi].size()];
							const std::pair<int, int> key(MinT(a, c), MaxT(a, c));
							std::map<std::pair<int, int>, int>::iterator it = em.find(key);
							if (it == em.end())
							{
								PieceEdge pe;
								pe.a = (uint8_t)key.first;
								pe.b = (uint8_t)key.second;
								pe.f0 = (uint8_t)fi;
								pe.f1 = 255;
								em[key] = (int)edges.size();
								edges.push_back(pe);
							}
							else edges[it->second].f1 = (uint8_t)fi;
						}
					pc.ne = (uint16_t)(edges.size() - pc.edge);
					pieces.push_back(pc);
				}
				// Light grid.
				GridBox gb;
				for (int c = 0; c < 3; ++c)
				{
					const double hidden = std::fabs(f.t[c].v[3]);
					gb.step[c] = LerpD(b.texel, MaxT(b.texel, b.texelW), m.free4 ? 0.0 : Smooth01((hidden - 0.6) / 0.35));
					gb.lo[c] = lo[c];
					gb.hi[c] = hi[c];
				}
				gb.alive = true;
				f.grid = facetIndex;
				grids.push_back(gb);
				facets.push_back(f);
			}
		}
	}
	ShareGrids(m, facets, grids);
	BuildBvh();
	BuildOutlines();
	if (log)
	{
		char buf[256];
		std::snprintf(buf, sizeof(buf), "%s: free=%d solids=%d facets=%d pieces=%d verts=%d", m.id.c_str(), (int)nf, (int)ns, (int)facets.size(), (int)pieces.size(), (int)verts.size());
		*log = buf;
	}
	return true;
}

// ---------------------------------------------------------------------------

namespace
{
struct BuildItem { Aabb4 b; Vec4 c; int id; };

int BuildNode(std::vector<BvhNode>& nodes, std::vector<int>& order, std::vector<BuildItem>& items, int first, int count)
{
	const int id = (int)nodes.size();
	nodes.push_back(BvhNode());
	Aabb4 box, cb;
	for (int i = first; i < first + count; ++i) { box.Add(items[i].b); cb.Add(items[i].c); }
	BvhNode n;
	for (int k = 0; k < 4; ++k) { n.lo[k] = (float)box.lo.v[k] - 1e-4f; n.hi[k] = (float)box.hi.v[k] + 1e-4f; }
	const Vec4 e = cb.Extent();
	int ax = 0;
	for (int k = 1; k < 4; ++k) if (e.v[k] > e.v[ax]) ax = k;
	if (count <= 4 || e.v[ax] < 1e-6)
	{
		n.left = ~(int)order.size();
		n.count = count;
		for (int i = first; i < first + count; ++i) order.push_back(items[i].id);
		nodes[id] = n;
		return id;
	}
	const int mid = first + count / 2;
	std::nth_element(items.begin() + first, items.begin() + mid, items.begin() + first + count, [ax](const BuildItem& a, const BuildItem& b) {
		return a.c.v[ax] < b.c.v[ax] || (a.c.v[ax] == b.c.v[ax] && a.id < b.id);
	});
	n.left = BuildNode(nodes, order, items, first, mid - first);
	n.count = BuildNode(nodes, order, items, mid, first + count - mid);
	nodes[id] = n;
	return id;
}
} // namespace

void World::BuildBvh()
{
	bvh.clear();
	bvhItems.clear();
	std::vector<BuildItem> items;
	for (size_t i = 0; i < pieces.size(); ++i)
	{
		if (facets[pieces[i].facet].gate >= 0) continue;
		BuildItem it;
		for (int k = 0; k < pieces[i].nv; ++k)
		{
			const std::array<float, 4>& a = verts[pieces[i].vert + k];
			it.b.Add(Vec4(a[0], a[1], a[2], a[3]));
		}
		it.c = it.b.Center();
		it.id = (int)i;
		items.push_back(it);
	}
	if (!items.empty()) BuildNode(bvh, bvhItems, items, 0, (int)items.size());
}

// ---------------------------------------------------------------------------
// Map outlines: projected convex hulls of the cells, interior edges removed.

static void Hull2(std::vector<Vec2> p, std::vector<Vec2>& out)
{
	out.clear();
	std::sort(p.begin(), p.end(), [](const Vec2& a, const Vec2& b) { return a.x < b.x || (a.x == b.x && a.y < b.y); });
	std::vector<Vec2> h;
	for (int pass = 0; pass < 2; ++pass)
	{
		const size_t start = h.size();
		for (size_t i = 0; i < p.size(); ++i)
		{
			const Vec2& q = pass == 0 ? p[i] : p[p.size() - 1 - i];
			while (h.size() >= start + 2 && (h[h.size() - 1] - h[h.size() - 2]).Cross(q - h[h.size() - 2]) <= 1e-9) h.pop_back();
			h.push_back(q);
		}
		if (!h.empty()) h.pop_back();
	}
	out = h;
}

void World::BuildOutlines()
{
	outlines.clear();
	for (int plane = 0; plane < 6; ++plane)
	{
		int ax, ay;
		PlaneAxes(plane, ax, ay);
		for (int g = 0; g < (int)m.groups.size(); ++g)
		{
			std::vector<std::vector<Vec2>> polys;
			for (size_t i = 0; i < m.freeCells.size(); ++i)
			{
				if (m.freeCells[i].group != g || !m.freeCells[i].map) continue;
				std::vector<Vec2> pts, h;
				for (size_t k = 0; k < freeGeo[i].verts.size(); ++k) pts.push_back(Vec2(freeGeo[i].verts[k].v[ax], freeGeo[i].verts[k].v[ay]));
				Hull2(pts, h);
				if (h.size() >= 3) polys.push_back(h);
			}
			MapOutline o;
			o.group = g;
			o.solid = -1;
			o.plane = plane;
			for (size_t i = 0; i < polys.size(); ++i)
				for (size_t e = 0; e < polys[i].size(); ++e)
				{
					const Vec2 a = polys[i][e], b = polys[i][(e + 1) % polys[i].size()];
					const Vec2 d = b - a;
					std::vector<std::pair<double, double>> cut;
					for (size_t j = 0; j < polys.size(); ++j)
					{
						if (i == j) continue;
						double t0 = 0.0, t1 = 1.0;
						bool ok = true;
						for (size_t q = 0; q < polys[j].size() && ok; ++q)
						{
							const Vec2 u = polys[j][q], w = polys[j][(q + 1) % polys[j].size()] - u;
							const double l = w.Len();
							if (l < 1e-9) continue;
							const double va = w.Cross(a - u) / l, vd = w.Cross(d) / l; // inside when positive
							const double eps = j < i ? -1e-6 : 1e-6;
							if (std::fabs(vd) < 1e-12) { if (va < eps) ok = false; continue; }
							const double t = (eps - va) / vd;
							if (vd > 0) t0 = MaxT(t0, t); else t1 = MinT(t1, t);
							if (t0 >= t1) ok = false;
						}
						if (ok && t1 - t0 > 1e-6) cut.push_back(std::make_pair(t0, t1));
					}
					std::sort(cut.begin(), cut.end());
					double t = 0.0;
					for (size_t q = 0; q <= cut.size(); ++q)
					{
						const double end = q < cut.size() ? cut[q].first : 1.0;
						if (end - t > 1e-6)
						{
							const Vec2 p0 = a + d * t, p1 = a + d * end;
							MapSegment s;
							s.a0 = (float)p0.x; s.a1 = (float)p0.y; s.b0 = (float)p1.x; s.b1 = (float)p1.y;
							if ((p1 - p0).Len() > 0.02) o.seg.push_back(s);
						}
						if (q < cut.size()) t = MaxT(t, cut[q].second);
					}
				}
			if (!o.seg.empty()) outlines.push_back(o);
		}
		for (size_t i = 0; i < m.solids.size(); ++i)
		{
			if (!m.solids[i].map) continue;
			std::vector<Vec2> pts, h;
			for (size_t k = 0; k < solidGeo[i].verts.size(); ++k) pts.push_back(Vec2(solidGeo[i].verts[k].v[ax], solidGeo[i].verts[k].v[ay]));
			Hull2(pts, h);
			MapOutline o;
			o.group = m.solids[i].group;
			o.solid = (int)i;
			o.plane = plane;
			for (size_t e = 0; e < h.size() && h.size() >= 3; ++e)
			{
				const Vec2 a = h[e], b = h[(e + 1) % h.size()];
				MapSegment s;
				s.a0 = (float)a.x; s.a1 = (float)a.y; s.b0 = (float)b.x; s.b1 = (float)b.y;
				o.seg.push_back(s);
			}
			if (!o.seg.empty()) outlines.push_back(o);
		}
	}
}

// ---------------------------------------------------------------------------
// Binary cache of the compiled world. The manifest JSON stays the source of truth.

namespace
{
template <class T> void PutVec(std::string& s, const std::vector<T>& v)
{
	const uint32_t n = (uint32_t)v.size();
	s.append((const char*)&n, 4);
	if (n) s.append((const char*)v.data(), sizeof(T) * v.size());
}
template <class T> bool TakeVec(const std::string& s, size_t& p, std::vector<T>& v)
{
	if (p + 4 > s.size()) return false;
	uint32_t n;
	std::memcpy(&n, s.data() + p, 4);
	p += 4;
	if ((uint64_t)n * sizeof(T) > s.size() - p) return false;
	v.resize(n);
	if (n) std::memcpy(v.data(), s.data() + p, sizeof(T) * n);
	p += sizeof(T) * n;
	return true;
}
struct FacetDisk
{
	double n[4], d, o[4], t[12];
	int32_t mat, group, smooth, body, gate;
	float gmin[3], gstep[3];
	int32_t dim[3];
	uint32_t texel;
	float lightMax;
	int32_t pad[2];
};
const char kMagic[8] = {'T', 'O', '4', 'W', '0', '0', '0', '4'};
} // namespace

bool World::Save(std::string& out) const
{
	out.assign(kMagic, 8);
	std::string h = m.sourceHash;
	h.resize(16, '0');
	out += h;
	std::vector<FacetDisk> fd(facets.size());
	for (size_t i = 0; i < facets.size(); ++i)
	{
		const Facet& f = facets[i];
		FacetDisk& q = fd[i];
		std::memset(&q, 0, sizeof(q));
		for (int k = 0; k < 4; ++k) { q.n[k] = f.n.v[k]; q.o[k] = f.o.v[k]; for (int j = 0; j < 3; ++j) q.t[j * 4 + k] = f.t[j].v[k]; }
		q.d = f.d;
		q.mat = f.mat; q.group = f.group; q.smooth = f.smooth; q.body = f.body; q.gate = f.gate;
		for (int k = 0; k < 3; ++k) { q.gmin[k] = f.gmin[k]; q.gstep[k] = f.gstep[k]; q.dim[k] = f.dim[k]; }
		q.texel = f.texel;
		q.lightMax = f.lightMax;
	}
	PutVec(out, fd);
	PutVec(out, pieces);
	PutVec(out, verts);
	PutVec(out, edges);
	PutVec(out, texels);
	std::vector<float> probes;
	for (size_t i = 0; i < m.spheres.size(); ++i) for (int k = 0; k < 8; ++k) for (int c = 0; c < 3; ++c) probes.push_back((float)m.spheres[i].probe[k][c]);
	for (size_t i = 0; i < m.keys.size(); ++i) for (int k = 0; k < 8; ++k) for (int c = 0; c < 3; ++c) probes.push_back((float)m.keys[i].probe[k][c]);
	for (size_t i = 0; i < m.groups.size(); ++i) probes.push_back((float)m.groups[i].exposure);
	PutVec(out, probes);
	const uint64_t sum = HashBytes(out.data(), out.size());
	out.append((const char*)&sum, 8);
	return true;
}

bool World::LoadBinary(const std::string& data, const std::string& manifestJson, std::string& err)
{
	if (data.size() < 32 || std::memcmp(data.data(), kMagic, 8) != 0) { err = "not a compiled world"; return false; }
	uint64_t sum;
	std::memcpy(&sum, data.data() + data.size() - 8, 8);
	if (sum != HashBytes(data.data(), data.size() - 8)) { err = "compiled world checksum"; return false; }
	if (!Manifest::Load(manifestJson, m, err)) return false;
	if (data.compare(8, 16, m.sourceHash) != 0) { err = "compiled world does not match its manifest"; return false; }
	size_t p = 24;
	std::vector<FacetDisk> fd;
	std::vector<float> probes;
	if (!TakeVec(data, p, fd) || !TakeVec(data, p, pieces) || !TakeVec(data, p, verts) || !TakeVec(data, p, edges) || !TakeVec(data, p, texels) || !TakeVec(data, p, probes))
	{
		err = "compiled world truncated";
		return false;
	}
	facets.assign(fd.size(), Facet());
	for (size_t i = 0; i < fd.size(); ++i)
	{
		Facet& f = facets[i];
		const FacetDisk& q = fd[i];
		for (int k = 0; k < 4; ++k) { f.n.v[k] = q.n[k]; f.o.v[k] = q.o[k]; for (int j = 0; j < 3; ++j) f.t[j].v[k] = q.t[j * 4 + k]; }
		f.d = q.d;
		f.mat = q.mat; f.group = q.group; f.smooth = q.smooth; f.body = q.body; f.gate = q.gate;
		for (int k = 0; k < 3; ++k) { f.gmin[k] = q.gmin[k]; f.gstep[k] = q.gstep[k]; f.dim[k] = q.dim[k]; }
		f.texel = q.texel;
		f.lightMax = q.lightMax;
		if (f.mat < 0 || f.mat >= (int)m.materials.size()) { err = "facet material"; return false; }
	}
	size_t q = 0;
	for (size_t i = 0; i < m.spheres.size(); ++i) for (int k = 0; k < 8; ++k) for (int c = 0; c < 3; ++c, ++q) if (q < probes.size()) m.spheres[i].probe[k][c] = probes[q];
	for (size_t i = 0; i < m.keys.size(); ++i) for (int k = 0; k < 8; ++k) for (int c = 0; c < 3; ++c, ++q) if (q < probes.size()) m.keys[i].probe[k][c] = probes[q];
	for (size_t i = 0; i < m.groups.size(); ++i, ++q) if (q < probes.size()) m.groups[i].exposure = probes[q];
	PrepareGeometry();
	BuildBvh();
	BuildOutlines();
	return true;
}

std::string World::HashString() const { return m.sourceHash; }

} // namespace to4
