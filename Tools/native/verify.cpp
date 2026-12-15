// Replay of the authored route through the real simulation and exact cut proofs on the free cell graph.
#include "verify.h"

#include <cstdio>
#include <set>

using namespace to4;

namespace
{

struct Node { std::vector<Plane4> planes; Aabb4 box; int cell; int group; };

bool MakeNode(const std::vector<Plane4>& pl, int cell, int group, Node& n)
{
	Convex4 c;
	c.planes = pl;
	c.BuildVertices(1e-7);
	if (c.verts.size() < 5) return false;
	// full dimensional?
	double best = 0;
	for (size_t i = 1; i < c.verts.size(); ++i) best = MaxT(best, (c.verts[i] - c.verts[0]).Len());
	if (best < 1e-6) return false;
	n.planes = pl;
	n.box = c.box;
	n.cell = cell;
	n.group = group;
	return true;
}

bool Intersect(const Node& a, const Node& b)
{
	Aabb4 x = a.box;
	x.Grow(1e-6);
	if (!x.Overlaps(b.box)) return false;
	Convex4 c;
	c.planes = a.planes;
	c.planes.insert(c.planes.end(), b.planes.begin(), b.planes.end());
	c.BuildVertices(1e-6);
	return !c.verts.empty();
}

// Cells minus the union of the given gate bodies, as convex pieces.
std::vector<Node> Nodes(const World& w, const std::set<int>& closed, const double* fixedW)
{
	std::vector<Node> out;
	for (size_t i = 0; i < w.m.freeCells.size(); ++i)
	{
		std::vector<std::vector<Plane4>> parts;
		std::vector<Plane4> base;
		for (size_t k = 0; k < w.m.freeCells[i].planes.size(); ++k) base.push_back(w.m.freeCells[i].planes[k].p);
		if (fixedW)
		{
			base.push_back(Plane4(Vec4(0, 0, 0, 1), *fixedW + 1e-4));
			base.push_back(Plane4(Vec4(0, 0, 0, -1), -*fixedW + 1e-4));
		}
		parts.push_back(base);
		for (size_t s = 0; s < w.m.solids.size(); ++s)
		{
			if (w.m.solids[s].gate < 0 || !closed.count(w.m.solids[s].gate)) continue;
			if (!w.solidGeo[s].box.Overlaps(w.freeGeo[i].box)) continue;
			std::vector<std::vector<Plane4>> next;
			for (size_t q = 0; q < parts.size(); ++q)
			{
				std::vector<Plane4> in = parts[q];
				for (size_t k = 0; k < w.m.solids[s].planes.size(); ++k)
				{
					const Plane4& p = w.m.solids[s].planes[k].p;
					std::vector<Plane4> o = in;
					o.push_back(Plane4(-p.a, -p.b));
					Node n;
					if (MakeNode(o, (int)i, 0, n)) next.push_back(o);
					in.push_back(p);
				}
			}
			parts.swap(next);
		}
		for (size_t q = 0; q < parts.size(); ++q)
		{
			Node n;
			if (MakeNode(parts[q], (int)i, w.m.freeCells[i].group, n)) out.push_back(n);
		}
	}
	return out;
}

std::vector<uint8_t> Reach(const std::vector<Node>& nodes, const Vec4& from)
{
	std::vector<uint8_t> seen(nodes.size(), 0);
	std::vector<size_t> q;
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		bool in = true;
		for (size_t k = 0; k < nodes[i].planes.size() && in; ++k) in = nodes[i].planes[k].Dist(from) <= 1e-3;
		if (in) { seen[i] = 1; q.push_back(i); }
	}
	for (size_t h = 0; h < q.size(); ++h)
		for (size_t j = 0; j < nodes.size(); ++j)
			if (!seen[j] && Intersect(nodes[q[h]], nodes[j])) { seen[j] = 1; q.push_back(j); }
	return seen;
}

bool ReachesExit(const World& w, const std::vector<Node>& nodes, const std::vector<uint8_t>& seen)
{
	// any reachable point beyond the exit plane in the neighbourhood of the exit
	for (size_t i = 0; i < nodes.size(); ++i)
	{
		if (!seen[i]) continue;
		std::vector<Plane4> p = nodes[i].planes;
		p.push_back(Plane4(-w.m.exit.plane.a, -w.m.exit.plane.b));
		for (int k = 0; k < 4; ++k)
		{
			p.push_back(Plane4(Vec4::Axis(k), w.m.exit.center.v[k] + 2.5));
			p.push_back(Plane4(-Vec4::Axis(k), -w.m.exit.center.v[k] + 2.5));
		}
		Node n;
		if (MakeNode(p, 0, 0, n)) return true;
	}
	return false;
}

const char* kEv[] = {"footstep", "landing", "contact", "shift_start", "shift_stop", "rotate_start", "rotate_stop", "grab", "release", "frame_aligned", "frame_rejected", "compass_accept", "compass_reject", "fit_rejected", "socket_accept", "gate_commit", "gate_opened", "checkpoint", "reset", "discover", "exit"};

} // namespace

ReplayResult RunReplay(const World& w, bool verbose)
{
	ReplayResult r;
	Sim sim;
	sim.Enter(&w, AbilityMask(w.m.abilities));
	Autopilot ap(w);
	size_t lastStep = (size_t)-1;
	const std::vector<Vec4> none(w.m.gates.size());
	for (int t = 0; t < 60 * 900; ++t)
	{
		const InputFrame in = ap.Next(sim);
		if (ap.Done() || ap.Failed()) break;
		const Vec4 before = sim.s.p;
		sim.Step(in);
		r.length += (sim.s.p - before).Len();
		if (!sim.Collision().Inside(sim.s.p, sim.GateOffsets(), 1e-4)) ++r.outside;
		for (size_t i = 0; i < sim.events.size(); ++i)
		{
			const SimEvent& e = sim.events[i];
			if (verbose && e.type != EvFootstep) std::printf("  %7.2fs %-15s id=%d v=%.3f  p=(%.2f %.2f %.2f %.2f)\n", t * kTick, kEv[e.type], e.id, e.value, sim.s.p.v[0], sim.s.p.v[1], sim.s.p.v[2], sim.s.p.v[3]);
			if (e.type == EvFootstep) ++r.steps;
		}
		if (verbose && ap.StepIndex() != lastStep && ap.StepIndex() < w.m.route.size())
		{
			lastStep = ap.StepIndex();
			const RouteStep& s = w.m.route[lastStep];
			std::printf("  %7.2fs -> %s %s (%.1f %.1f %.1f %.1f) at (%.2f %.2f %.2f %.2f)\n", t * kTick, s.op.c_str(), s.arg.c_str(), s.p.v[0], s.p.v[1], s.p.v[2], s.p.v[3], sim.s.p.v[0], sim.s.p.v[1], sim.s.p.v[2], sim.s.p.v[3]);
		}
		r.seconds = (t + 1) * kTick;
		if (sim.s.finished) break;
	}
	r.ok = sim.s.finished;
	r.reason = ap.Failed() ? ap.Reason() : (r.ok ? "" : "route ended before the exit");
	r.step = (int)ap.StepIndex();
	r.p = sim.s.p;
	r.hash = sim.Hash();
	for (size_t i = 0; i < sim.s.discovered.size(); ++i) r.visited += sim.s.discovered[i];
	return r;
}

CutResult ProveCuts(const World& w)
{
	CutResult r;
	std::set<int> none;
	std::vector<Node> all = Nodes(w, none, nullptr);
	std::vector<uint8_t> seen = Reach(all, w.m.start + Vec4(0, 0.9, 0, 0) * (w.m.free4 ? 0.0 : 1.0));
	r.openReaches = ReachesExit(w, all, seen);
	for (size_t i = 0; i < all.size(); ++i) if (!seen[i]) ++r.unreached;
	for (size_t g = 0; g < w.m.gates.size(); ++g)
	{
		std::set<int> c;
		c.insert((int)g);
		std::vector<Node> n = Nodes(w, c, nullptr);
		std::vector<uint8_t> s = Reach(n, w.m.start + Vec4(0, 0.9, 0, 0) * (w.m.free4 ? 0.0 : 1.0));
		r.gateCuts.push_back(std::make_pair(w.m.gates[g].id, !ReachesExit(w, n, s)));
	}
	const double w0 = w.m.start.v[3];
	std::vector<Node> f = Nodes(w, none, &w0);
	std::vector<uint8_t> s = Reach(f, w.m.start + Vec4(0, 0.9, 0, 0) * (w.m.free4 ? 0.0 : 1.0));
	r.fixedWReaches = ReachesExit(w, f, s);
	// Overlap audit between spaces that are not neighbours in the authored graph.
	for (size_t i = 0; i < all.size(); ++i)
		for (size_t j = i + 1; j < all.size(); ++j)
		{
			const int ga = all[i].group, gb = all[j].group;
			if (ga == gb) continue;
			const GroupDef& a = w.m.groups[ga];
			const GroupDef& b = w.m.groups[gb];
			const bool ea = !a.a.empty(), eb = !b.a.empty();
			bool ok = false;
			if (ea != eb) { const GroupDef& e = ea ? a : b; const GroupDef& n = ea ? b : a; ok = e.a == n.id || e.b == n.id; }
			else if (ea && eb) ok = a.a == b.a || a.a == b.b || a.b == b.a || a.b == b.b;
			else // two nodes joined by an authored link
				for (size_t k = 0; k < w.m.groups.size() && !ok; ++k)
					ok = !w.m.groups[k].a.empty() && ((w.m.groups[k].a == a.id && w.m.groups[k].b == b.id) || (w.m.groups[k].a == b.id && w.m.groups[k].b == a.id));
			if (ok || !Intersect(all[i], all[j])) continue;
			const std::string t = a.id + "/" + b.id;
			if (std::find(r.overlaps.begin(), r.overlaps.end(), t) == r.overlaps.end()) r.overlaps.push_back(t);
		}
	return r;
}
