// Graph of walkable places of a chapter: a flood fill with the real rules of the body. The game uses it only to show a
// lost player the next place; the audit uses it to prove that no reachable place is a trap.
#include "tool.h"
#include "TO4Sim.h"

#include <cstdio>
#include <map>
#include <thread>
#include <unordered_map>

using namespace to4;

namespace
{

struct Builder
{
	const World& w;
	Sim sim;
	double g;
	bool shift;              // the player can move along the hidden axis
	std::vector<Vec4> open, closed;
	std::vector<Vec4> nodes;
	struct L { int from, to, gate; };
	std::vector<L> links;
	std::unordered_map<uint64_t, std::vector<int>> bins;

	Builder(const World& world, double grid) : w(world), g(grid)
	{
		sim.Enter(&w, AbilityMask(w.m.abilities));
		shift = (sim.abilities & AbMoveN) != 0;
		for (size_t i = 0; i < w.m.gates.size(); ++i) { open.push_back(w.m.gates[i].open); closed.push_back(Vec4()); }
	}
	static uint64_t Key(const int q[4]) { uint64_t k = 0; for (int i = 0; i < 4; ++i) k = k * 100003u + (uint64_t)(q[i] + 5000); return k; }
	void Bin(const Vec4& p, int q[4]) const { for (int i = 0; i < 4; ++i) q[i] = (int)std::floor(p.v[i]); }
	int Add(const Vec4& p) { int q[4]; Bin(p, q); bins[Key(q)].push_back((int)nodes.size()); nodes.push_back(p); return (int)nodes.size() - 1; }
	template <class F> void Near(const Vec4& p, double r, F f) const
	{
		int lo[4], hi[4], q[4];
		for (int i = 0; i < 4; ++i) { lo[i] = (int)std::floor(p.v[i] - r); hi[i] = (int)std::floor(p.v[i] + r); }
		for (q[0] = lo[0]; q[0] <= hi[0]; ++q[0]) for (q[1] = lo[1]; q[1] <= hi[1]; ++q[1]) for (q[2] = lo[2]; q[2] <= hi[2]; ++q[2]) for (q[3] = lo[3]; q[3] <= hi[3]; ++q[3])
		{
			const std::unordered_map<uint64_t, std::vector<int>>::const_iterator it = bins.find(Key(q));
			if (it == bins.end()) continue;
			for (size_t i = 0; i < it->second.size(); ++i) if ((nodes[it->second[i]] - p).Len() <= r) f(it->second[i]);
		}
	}
	int Same(const Vec4& p, double r) const
	{
		int best = -1;
		double bd = 1e9;
		Near(p, r, [&](int i) { const double l = (nodes[i] - p).Len(); if (l < bd) { bd = l; best = i; } });
		return best;
	}
	struct Reach { int from; Vec4 end; bool there, fell; int gate; };
	int GateOf(const Vec4& a, const Vec4& b, bool there, bool fell) const
	{
		if (open.empty()) return -1;
		bool t, f;
		Vec4 e = sim.Walk(a, b, closed, t, f, 0.12);
		if (t == there && f == fell && (!fell || (e - b).Len() < 0.5 || true)) return -1;
		for (size_t i = 0; i < open.size(); ++i)
		{
			std::vector<Vec4> o = open;
			o[i] = Vec4();
			e = sim.Walk(a, b, o, t, f, 0.12);
			if (t != there || f != fell) return (int)i;
		}
		return -2; // several barriers at once
	}
	void Expand(int from, std::vector<Reach>& out) const
	{
		const Vec4 p = nodes[from];
		static const int flat[10][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}, {1, 1, 0}, {1, -1, 0}, {-1, 1, 0}, {-1, -1, 0}};
		for (int k = 0; k < (w.m.free4 ? 8 : 10); ++k)
		{
			Vec4 t;
			if (w.m.free4)
			{
				t = p;
				t.v[k / 2] += (k & 1) ? -g : g;
				for (int i = 0; i < 4; ++i) t.v[i] = std::floor(t.v[i] / g + 0.5) * g;
			}
			else
			{
				if (!shift && flat[k][2]) continue;
				t = p + Vec4(flat[k][0], 0, flat[k][1], flat[k][2]) * g;
				t.v[0] = std::floor(t.v[0] / g + 0.5) * g;
				t.v[2] = std::floor(t.v[2] / g + 0.5) * g;
				t.v[3] = shift ? std::floor(t.v[3] / g + 0.5) * g : p.v[3];
			}
			Reach r;
			r.from = from;
			r.end = sim.Walk(p, t, open, r.there, r.fell, 0.12);
			Vec4 d = r.end - p;
			if (d.Len() < 0.3) continue;
			if (!r.there && !r.fell)
			{
				// stopped by a wall: the reached place counts when the way to it is an ordinary walk
				bool t2, f2;
				const double back = MinT(0.18, 0.5 * d.Len()); // not in contact with the wall
				const Vec4 e = sim.Walk(p, r.end - d * (back / d.Len()), open, t2, f2, 0.12);
				if (!t2 || f2) continue;
				r.end = e;
			}
			r.gate = GateOf(p, r.fell ? t : r.end, r.fell ? r.there : true, r.fell);
			out.push_back(r);
		}
	}
	void Fill(const std::vector<Vec4>& seeds, size_t limit)
	{
		for (size_t i = 0; i < seeds.size(); ++i) Add(seeds[i]);
		size_t head = 0;
		while (head < nodes.size() && nodes.size() < limit)
		{
			const size_t end = MinT(nodes.size(), head + 4096);
			std::vector<Reach> part[2];
			std::thread th([&]() { for (size_t i = head + 1; i < end; i += 2) Expand((int)i, part[1]); });
			for (size_t i = head; i < end; i += 2) Expand((int)i, part[0]);
			th.join();
			for (int q = 0; q < 2; ++q)
				for (size_t i = 0; i < part[q].size(); ++i)
				{
					const Reach& r = part[q][i];
					if (r.gate == -2) continue;
					int to = Same(r.end, 0.05);
					if (to < 0 && !r.there)
					{
						// a known place beside it does as well when it can be walked to
						const int o = Same(r.end, 0.45);
						if (o == r.from) continue;
						if (o >= 0 && !r.fell)
						{
							bool t, f;
							sim.Walk(nodes[r.from], nodes[o], open, t, f, 0.12);
							if (t && !f) to = o;
						}
					}
					if (to < 0) to = Add(r.end);
					if (to == r.from) continue;
					L l = {r.from, to, r.gate};
					links.push_back(l);
				}
			head = end;
		}
		if (nodes.size() >= limit) std::printf("  limit of places reached\n");
	}
	// ways into the places of the route and into those that were found at walls
	void Join(size_t count)
	{
		for (size_t k = 0; k < count; ++k)
			Near(nodes[k], 1.6 * g, [&](int i)
			{
				if (i == (int)k) return;
				bool t, f;
				sim.Walk(nodes[i], nodes[k], open, t, f, 0.12);
				if (!t || f) return;
				const int gate = GateOf(nodes[i], nodes[k], true, false);
				if (gate == -2) return;
				L l = {i, (int)k, gate};
				links.push_back(l);
			});
	}
	void Finish(NavGraph& n)
	{
		std::sort(links.begin(), links.end(), [](const L& a, const L& b) { return a.from != b.from ? a.from < b.from : (a.to != b.to ? a.to < b.to : a.gate < b.gate); });
		links.erase(std::unique(links.begin(), links.end(), [](const L& a, const L& b) { return a.from == b.from && a.to == b.to; }), links.end());
		n.nodes = nodes;
		n.room.assign(nodes.size(), 60);
		for (size_t i = 0; i < nodes.size(); ++i)
			for (int k = 0; k < 8; ++k)
			{
				if (!w.m.free4 && (k / 2 == AY || (k / 2 == AW && !shift))) continue;
				Vec4 d;
				d.v[k / 2] = (k & 1) ? -0.6 : 0.6;
				SweepHit h;
				sim.Collision().Sweep(nodes[i] + Vec4(0, w.m.free4 ? 0.0 : 0.21, 0, 0), d, open, h);
				n.room[i] = (uint8_t)MinT((double)n.room[i], 60.0 * h.t);
			}
		n.first.assign(nodes.size() + 1, 0);
		for (size_t i = 0; i < links.size(); ++i) ++n.first[links[i].from + 1];
		for (size_t i = 0; i < nodes.size(); ++i) n.first[i + 1] += n.first[i];
		n.links.resize(links.size());
		for (size_t i = 0; i < links.size(); ++i) { n.links[i].to = links[i].to; n.links[i].gate = links[i].gate; n.links[i].len = (float)(nodes[links[i].to] - nodes[links[i].from]).Len(); }
	}
};

struct StageAudit { std::string what; int reachable, traps; std::vector<std::pair<Vec4, int>> samples; bool goal; };

std::vector<StageAudit> Audit(const World& w, const NavGraph& n)
{
	std::vector<StageAudit> out;
	std::vector<uint8_t> gate(w.m.gates.size(), 0);
	std::vector<uint8_t> seen(n.nodes.size(), 0);
	std::vector<std::vector<std::pair<int, int>>> back(n.nodes.size());
	for (size_t i = 0; i < n.nodes.size(); ++i) for (int k = n.first[i]; k < n.first[i + 1]; ++k) back[n.links[k].to].push_back(std::make_pair((int)i, n.links[k].gate));
	Vec4 last = w.m.start;
	std::vector<std::pair<std::string, Vec4>> goals;
	std::vector<std::vector<int>> opens;
	auto GatesOf = [&](const std::string& id) { std::vector<int> r; for (size_t i = 0; i < w.m.gates.size(); ++i) if (w.m.gates[i].id == "G." + id) r.push_back((int)i); return r; };
	for (size_t i = 0; i < w.m.route.size(); ++i)
	{
		const RouteStep& s = w.m.route[i];
		if (s.op == "go") last = s.p;
		else if (s.op == "frame" || s.op == "compass" || s.op == "key")
		{
			Vec4 at = last;
			for (size_t k = 0; k < w.m.frames.size(); ++k) if (w.m.frames[k].id == s.arg) at = w.m.frames[k].dock;
			for (size_t k = 0; k < w.m.compasses.size(); ++k) if (w.m.compasses[k].id == s.arg) at = w.m.compasses[k].dock;
			if (!goals.empty() && goals.back().first == s.arg) continue;
			goals.push_back(std::make_pair(s.arg, at));
			opens.push_back(GatesOf(s.arg));
		}
	}
	Vec4 e = w.m.exit.center;
	if (!w.m.free4) e.v[1] = last.v[1];
	goals.push_back(std::make_pair(std::string("exit"), e));
	opens.push_back(std::vector<int>());
	std::vector<int> q(1, 0);
	seen[0] = 1; // the start is the first place
	for (size_t st = 0; st < goals.size(); ++st)
	{
		// reachable now
		if (st) { q.clear(); for (size_t i = 0; i < n.nodes.size(); ++i) if (seen[i]) q.push_back((int)i); }
		for (size_t h = 0; h < q.size(); ++h)
			for (int k = n.first[q[h]]; k < n.first[q[h] + 1]; ++k)
				if ((n.links[k].gate < 0 || gate[n.links[k].gate]) && !seen[n.links[k].to]) { seen[n.links[k].to] = 1; q.push_back(n.links[k].to); }
		// from where can the goal be reached
		std::vector<uint8_t> can(n.nodes.size(), 0);
		std::vector<int> b;
		double best = 1e9;
		for (size_t i = 0; i < n.nodes.size(); ++i) best = MinT(best, (n.nodes[i] - goals[st].second).Len());
		for (size_t i = 0; i < n.nodes.size(); ++i) if ((n.nodes[i] - goals[st].second).Len() <= MaxT(best + 0.05, 0.4)) { can[i] = 1; b.push_back((int)i); }
		bool goal = false;
		for (size_t i = 0; i < b.size(); ++i) goal = goal || seen[b[i]];
		for (size_t h = 0; h < b.size(); ++h)
			for (size_t k = 0; k < back[b[h]].size(); ++k)
			{
				const std::pair<int, int>& l = back[b[h]][k];
				if ((l.second < 0 || gate[l.second]) && !can[l.first]) { can[l.first] = 1; b.push_back(l.first); }
			}
		StageAudit a;
		a.what = goals[st].first;
		a.reachable = a.traps = 0;
		a.goal = goal;
		for (size_t i = 0; i < n.nodes.size(); ++i)
		{
			if (!seen[i]) continue;
			++a.reachable;
			if (can[i]) continue;
			++a.traps;
			if (a.samples.size() < 400) a.samples.push_back(std::make_pair(n.nodes[i], 0));
		}
		out.push_back(a);
		for (size_t i = 0; i < opens[st].size(); ++i) gate[opens[st][i]] = 1;
	}
	return out;
}

} // namespace

// nav ROOT OUTDIR [--level N] [--grid 1.0]
int RunNav(const std::string& root, const std::string& outDir, int only, double grid)
{
	int bad = 0;
	for (int i = 0; i < 13; ++i)
	{
		if (only >= 0 && i != only) continue;
		char id[8];
		std::snprintf(id, sizeof(id), "L%02d", i);
		std::string json, err;
		if (!ReadFile(root + "/Data/Production/" + id + ".json", json)) continue;
		Manifest m;
		World w;
		if (!Manifest::Load(json, m, err) || !w.Compile(m, err)) { std::printf("%s %s\n", id, err.c_str()); return 1; }
		Builder b(w, grid > 0 ? grid : (i == 8 || i >= 11 ? 2.0 : 1.0));
		std::vector<Vec4> seeds(1, b.sim.s.p);
		for (size_t k = 0; k < m.route.size(); ++k) if (m.route[k].op == "go") seeds.push_back(m.route[k].p);
		for (size_t k = 0; k < m.frames.size(); ++k) seeds.push_back(m.frames[k].dock);
		for (size_t k = 0; k < m.compasses.size(); ++k) seeds.push_back(m.compasses[k].dock);
		// the authored points may float above a stair
		for (size_t k = 0; k < seeds.size();)
		{
			Vec4 p = seeds[k] + Vec4(0, m.free4 ? 0.0 : 0.05, 0, 0);
			if (b.sim.Ground(p, b.open)) seeds[k++] = p;
			else seeds.erase(seeds.begin() + (long)k);
		}
		b.Fill(seeds, 400000);
		b.Join(seeds.size());
		NavGraph n;
		b.Finish(n);
		std::string data;
		n.Save(data);
		NavGraph back;
		if (!back.Load(data) || back.nodes.size() != n.nodes.size()) { std::printf("%s the graph does not survive saving\n", id); return 1; }
		if (!WriteFile(outDir + "/" + id + ".nav", data)) return 1;
		const std::vector<StageAudit> a = Audit(w, n);
		std::printf("%s places %d, links %d, %.2f MB\n", id, (int)n.nodes.size(), (int)n.links.size(), data.size() / 1048576.0);
		for (size_t k = 0; k < a.size(); ++k)
		{
			std::printf("   to %-5s reachable places %6d, goal %s, without a way to it %d\n", a[k].what.c_str(), a[k].reachable, a[k].goal ? "reachable" : "NOT REACHABLE", a[k].traps);
			if (!a[k].goal || a[k].traps) ++bad;
			std::map<int, std::pair<int, Vec4>> room;
			for (size_t q = 0; q < a[k].samples.size(); ++q) { const int r = b.sim.GroupAt(a[k].samples[q].first); if (!room.count(r)) room[r] = std::make_pair(0, a[k].samples[q].first); ++room[r].first; }
			for (std::map<int, std::pair<int, Vec4>>::const_iterator it = room.begin(); it != room.end(); ++it)
				std::printf("      %s: %d, for example (%.2f %.2f %.2f %.2f)\n", it->first >= 0 ? m.groups[it->first].id.c_str() : "?", it->second.first, it->second.second.v[0], it->second.second.v[1], it->second.second.v[2], it->second.second.v[3]);
		}
		std::fflush(stdout);
	}
	return bad ? 1 : 0;
}
