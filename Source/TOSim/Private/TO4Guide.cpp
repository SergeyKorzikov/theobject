// What a lost player needs to know next. Nothing here changes the simulation.
#include "TO4Sim.h"

#include <queue>

namespace to4
{

static double Deg(double r) { return r / kDeg; }

// ---------------------------------------------------------------------------
// Stations

// The normal of the section has to coincide with the normal of the goal, its sign does not matter for the light figure.
// A turn of the pair (f, n) by a changes the component of the goal normal along f to xf cos a + xn sin a: every pair can
// bring its own component to zero, one after the other, and does not disturb those that are finished.
void FrameTask(const Sim& sim, int frame, TurnTask& t)
{
	t = TurnTask();
	const FrameDef& f = sim.world->m.frames[frame];
	const Mat4& b = sim.s.b;
	Vec4 g = f.target.c[BN];
	if (g.Dot(b.c[BN]) < 0.0) g = -g;
	const double xr = g.Dot(b.c[BR]), xu = sim.Free4() ? g.Dot(b.c[BU]) : 0.0, xf = g.Dot(b.c[BF]), xn = MaxT(0.0, g.Dot(b.c[BN]));
	t.tilt = Deg(std::acos(ClampT(xn, -1.0, 1.0)));
	Vec4 goal = f.target.c[BF];
	Vec4 seen = goal - b.c[BN] * goal.Dot(b.c[BN]);
	t.dir = seen.Len() > 0.05 ? seen.Unit() : b.c[BF];
	t.usesRn = (sim.abilities & AbRotateRn) != 0;
	if (!t.usesRn && !sim.Free4())
	{
		// only the view and one hidden pair: the tilt has to lie straight ahead before the keys can remove it
		const double q = std::sqrt(xr * xr + xf * xf);
		if (q > std::sin(2.5 * kDeg))
		{
			const double sg = xf < 0.0 ? -1.0 : 1.0;
			t.dir = (b.c[BR] * xr + b.c[BF] * xf) * (sg / q);
			t.fn = -Deg(std::atan2(sg * q, xn));
			t.aimFirst = true;
		}
	}
	else
	{
		t.fn = -Deg(std::atan2(xf, xn));
		t.rn = -Deg(std::atan2(xr, std::sqrt(xn * xn + xf * xf)));
		if (sim.Free4()) t.un = -Deg(std::atan2(xu, std::sqrt(xn * xn + xf * xf + xr * xr)));
	}
	if (f.upTolDeg > 0)
	{
		const Vec4& up = f.target.c[BU];
		t.ru = Deg(std::atan2(-up.Dot(b.c[BR]), up.Dot(b.c[BU])));
	}
	t.miss = Deg(std::acos(ClampT(t.dir.Dot(b.c[BF]), -1.0, 1.0)));
}

// The view has to point to a place in R4: turn it to the visible part of the direction, then tilt it towards the hidden part.
void CompassTask(const Sim& sim, int compass, TurnTask& t)
{
	t = TurnTask();
	const CompassDef& c = sim.world->m.compasses[compass];
	const int k = MinT(sim.s.compassProgress[compass], (int)c.targets.size() - 1);
	Vec4 d = c.targets[k] - c.center;
	if (!sim.Free4()) d.v[1] = 0.0;
	if (d.Len() < 1e-9) return;
	d = d.Unit();
	const Mat4& b = sim.s.b;
	const double dn = d.Dot(b.c[BN]);
	const Vec4 seen = d - b.c[BN] * dn;
	const double v = seen.Len();
	t.dir = v > 0.04 ? seen * (1.0 / v) : b.c[BF];
	t.fn = Deg(std::atan2(dn, v));
	t.tilt = std::fabs(t.fn);
	t.miss = Deg(std::acos(ClampT(t.dir.Dot(b.c[BF]), -1.0, 1.0)));
	t.aimFirst = true;
}

void Mentor::Reset(const World* w)
{
	world = w;
	target = -1;
	gates = 0;
	dist.clear();
	next.clear();
	avoid.clear();
	cursor = -1;
	clock = tryClock = 0;
	ready = fromStart = false;
	stall = 0;
	bestGo = 1e300;
}

// Orientations of the body in which it goes into its socket: every way to lay its axes along the axes of the socket.
void Mentor::Key(const Sim& sim, Guide& g)
{
	const int k = sim.s.station;
	g.kind = Guide::Key;
	const std::vector<Mat4>& poses = sim.KeyPoses(k);
	const Mat4& o = sim.s.keys[k].o;
	int best = -1;
	double bt = -5.0;
	for (size_t i = 0; i < poses.size(); ++i)
	{
		double t = 0;
		for (int c = 0; c < 4; ++c) t += poses[i].c[c].Dot(o.c[c]);
		if (t > bt) { bt = t; best = (int)i; }
	}
	if (best < 0) return;
	// M = goal * pose^T; a turn G(i, j, a) from the left changes the trace of M^T G by the terms of the plane i, j only
	double m[4][4];
	for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) { m[i][j] = 0; for (int c = 0; c < 4; ++c) m[i][j] += poses[best].c[c].v[i] * o.c[c].v[j]; }
	static const int pi[6] = {AX, AY, AZ, AX, AY, AX}, pj[6] = {AZ, AZ, AW, AW, AW, AY};
	static const int act[6] = {-1, -1, ActObjZWPos, ActObjXWPos, ActObjYWPos, ActObjXYPos};
	double amount[6], gain[6];
	int lead = -1;
	for (int i = 0; i < 6; ++i)
	{
		const double a = m[pi[i]][pi[i]] + m[pj[i]][pj[i]], b = m[pj[i]][pi[i]] - m[pi[i]][pj[i]];
		amount[i] = Deg(std::atan2(b, a));
		gain[i] = std::sqrt(a * a + b * b) - a;
		if (i == 4 && !(sim.abilities & AbObjectYW)) gain[i] = 0;
		if (gain[i] > 1e-4 && (lead < 0 || gain[i] > gain[lead])) lead = i;
	}
	g.closeness = ClampT(1.0 - Deg(std::acos(ClampT((bt - 2.0) * 0.5, -1.0, 1.0))) / 90.0, 0.0, 1.0);
	if (sim.KeyReady(k)) { g.closeness = 1.0; g.click = true; lead = -1; }
	for (int i = 2; i < 6; ++i)
	{
		if (i == 4 && !(sim.abilities & AbObjectYW)) continue;
		g.Add(act[i], amount[i], 90.0, i == lead);
	}
	if (lead == 0 || lead == 1) { g.mouse = lead + 1; g.mouseAmount = amount[lead]; }
	// Turns that this player cannot undo one by one: take the key back to its first pose and begin again.
	double first = 0;
	for (int j = 0; j < 4; ++j) first += (o.c[j] - Vec4::Axis(j)).Len2();
	first = Deg(std::sqrt(first * 0.5));
	if (lead < 0 && !g.click && 4.0 - bt > 2.0 * 0.0049) fromStart = true;
	if (g.click || first < 1.0) fromStart = false;
	if (fromStart)
	{
		for (int i = 0; i < g.cues; ++i) g.cue[i].on = false;
		g.mouse = 0;
		g.Add(ActStraighten, first, 90.0, true);
	}
}

void Mentor::Station(const Sim& sim, Guide& g)
{
	const bool fr = sim.s.mode == ModeFrame;
	g.kind = fr ? Guide::Frame : Guide::Compass;
	TurnTask t;
	if (fr) FrameTask(sim, sim.s.station, t); else CompassTask(sim, sim.s.station, t);
	const double tolKey = fr ? 2.6 : 5.0, tolLook = fr ? 5.0 : 5.0;
	g.look = true;
	g.dir = t.dir;
	const bool keysNow = !t.aimFirst || t.miss < 6.5;
	const double left[4] = {t.fn, t.rn, t.un, t.ru};
	static const int act[4] = {ActRotFnPos, ActRotRnPos, ActRotUnPos, ActRotRuPos};
	const uint32_t need[4] = {AbRotateFn, AbRotateRn, AbRotateUn, AbRotateRu};
	bool busy = false;
	for (int k = 0; k < 4; ++k)
	{
		if (!(sim.abilities & need[k])) continue;
		if (k >= 2 && !sim.Free4()) continue;
		if (k == 1 && fr && !t.usesRn) continue;
		if (!fr && k > 0) continue; // one tilt straight ahead is enough for a direction
		// the roll is levelled last, together with the view
		const bool on = !busy && keysNow && std::fabs(left[k]) > (k == 3 ? 4.0 : tolKey);
		g.Add(act[k], left[k], 60.0, on);
		busy = busy || on;
	}
	g.lookOn = t.miss > tolLook && (t.aimFirst || !busy || t.miss > 25.0);
	const double miss = fr ? t.miss : (sim.CompassError(sim.s.station) / kDeg);
	const double e = fr ? MaxT(0.0, t.tilt - 3.0) + MaxT(0.0, miss - 5.0) * 0.6 : MaxT(0.0, miss - world->m.compasses[sim.s.station].tolDeg * 0.8);
	g.closeness = std::exp(-e / 22.0);
	g.click = fr ? sim.FrameAligned(sim.s.station) : std::cos(sim.CompassError(sim.s.station)) >= std::cos(world->m.compasses[sim.s.station].tolDeg * kDeg);
	if (g.click) g.closeness = 1.0;
}

// ---------------------------------------------------------------------------
// The way

// First unsolved station of the chapter or its exit. Returns a tag that changes with the objective.
int Mentor::Objective(const Sim& sim, Vec4& at) const
{
	const std::vector<RouteStep>& r = world->m.route;
	Vec4 last = world->m.start;
	for (size_t i = 0; i < r.size(); ++i)
	{
		if (r[i].op == "go") last = r[i].p;
		else if (r[i].op == "frame")
		{
			for (size_t k = 0; k < world->m.frames.size(); ++k)
				if (world->m.frames[k].id == r[i].arg && !sim.s.frameDone[k]) { at = world->m.frames[k].dock; return 1000 + (int)k; }
		}
		else if (r[i].op == "compass")
		{
			for (size_t k = 0; k < world->m.compasses.size(); ++k)
				if (world->m.compasses[k].id == r[i].arg && sim.s.compassProgress[k] < (int)world->m.compasses[k].targets.size()) { at = world->m.compasses[k].dock; return 2000 + (int)k; }
		}
		else if (r[i].op == "key")
		{
			for (size_t k = 0; k < world->m.keys.size(); ++k)
				if (world->m.keys[k].id == r[i].arg && !sim.s.keys[k].inserted) { at = last; return 3000 + (int)k; }
		}
	}
	at = world->m.exit.center;
	if (!sim.Free4()) at.v[1] = last.v[1];
	return 1;
}

void Mentor::Plan(const Sim& sim, const Vec4& at, uint64_t key)
{
	const NavGraph& n = world->nav;
	gates = key;
	cursor = -1;
	dist.assign(n.nodes.size(), 1e300);
	next.assign(n.nodes.size(), -1);
	if (n.Empty()) return;
	// links are directed, the search runs backwards from the objective
	std::vector<int> count(n.nodes.size() + 1, 0);
	for (size_t i = 0; i < n.links.size(); ++i) ++count[n.links[i].to + 1];
	for (size_t i = 0; i < n.nodes.size(); ++i) count[i + 1] += count[i];
	std::vector<int> from(n.links.size()), by(n.links.size()), fill = count;
	for (size_t i = 0; i < n.nodes.size(); ++i) for (int k = n.first[i]; k < n.first[i + 1]; ++k) { const int q = fill[n.links[k].to]++; from[q] = (int)i; by[q] = k; }
	typedef std::pair<double, int> Item;
	std::priority_queue<Item, std::vector<Item>, std::greater<Item>> open;
	double best = 1e300;
	for (size_t i = 0; i < n.nodes.size(); ++i) best = MinT(best, (n.nodes[i] - at).Len());
	for (size_t i = 0; i < n.nodes.size(); ++i)
	{
		const double l = (n.nodes[i] - at).Len();
		if (l <= MaxT(best + 0.05, 0.4)) { dist[i] = l; open.push(Item(l, (int)i)); }
	}
	while (!open.empty())
	{
		const Item it = open.top();
		open.pop();
		if (it.first > dist[it.second]) continue;
		for (int q = count[it.second]; q < count[it.second + 1]; ++q)
		{
			const NavLink& l = n.links[by[q]];
			if (l.gate >= 0 && l.gate < (int)sim.s.gateBits.size() && !sim.s.gateBits[l.gate]) continue;
			// a way over an edge is shown only when the stairs are much longer
			const double drop = sim.Free4() ? 0.0 : n.nodes[from[q]].v[1] - n.nodes[it.second].v[1];
			double w = it.first + l.len + 0.02 + (drop > 0.35 && drop > 0.62 * l.len ? 6.0 : 0.0);
			// the middle of a passage is easier to walk than its walls
			const double room = 0.01 * n.room[it.second];
			if (room < 0.45) w += (0.45 - room) * 1.6 * l.len;
			if (it.second < (int)avoid.size()) w += avoid[it.second];
			if (w < dist[from[q]] - 1e-9) { dist[from[q]] = w; next[from[q]] = it.second; open.push(Item(w, from[q])); }
		}
	}
}

int Mentor::Nearest(const Sim& sim) const
{
	const NavGraph& n = world->nav;
	std::vector<std::pair<double, int>> c;
	for (size_t i = 0; i < n.nodes.size(); ++i)
	{
		if (dist[i] >= 1e299) continue;
		const Vec4 d = n.nodes[i] - sim.s.p;
		if (!sim.Free4() && std::fabs(d.v[1]) > 1.2) continue;
		const double l = d.Len();
		if (l < 6.0) c.push_back(std::make_pair(l, (int)i));
	}
	std::sort(c.begin(), c.end());
	const std::vector<Vec4> go = sim.GateOffsets();
	int best = -1;
	double bd = 1e300;
	for (size_t i = 0, tried = 0; i < c.size() && tried < 14; ++i, ++tried)
	{
		if (c[i].first + dist[c[i].second] >= bd) continue;
		bool there, fell;
		sim.Walk(sim.s.p, n.nodes[c[i].second], go, there, fell, 0.16);
		if (there && !fell) { best = c[i].second; bd = c[i].first + dist[best]; }
	}
	return best;
}

double Mentor::Distance(const Sim& sim)
{
	Vec4 at;
	const int tag = Objective(sim, at);
	uint64_t key = 0;
	for (size_t i = 0; i < sim.s.gateBits.size() && i < 64; ++i) key |= (uint64_t)(sim.s.gateBits[i] ? 1 : 0) << i;
	if (tag != target || key != gates || dist.empty()) { target = tag; place = at; Plan(sim, at, key); }
	const int k = Nearest(sim);
	return k < 0 ? -1.0 : dist[k] + (world->nav.nodes[k] - sim.s.p).Len();
}

void Mentor::Way(const Sim& sim, Guide& g)
{
	g.kind = Guide::Walk;
	Vec4 at;
	const int tag = Objective(sim, at);
	uint64_t key = 0;
	for (size_t i = 0; i < sim.s.gateBits.size() && i < 64; ++i) key |= (uint64_t)(sim.s.gateBits[i] ? 1 : 0) << i;
	if (tag != target || key != gates || dist.empty()) { target = tag; place = at; avoid.clear(); stall = 0; bestGo = 1e300; Plan(sim, at, key); clock = 0; }
	const Mat4& b = sim.s.b;
	const Vec4 toPlace = place - sim.s.p;

	// close to a station: look at it and take it
	const bool near = tag >= 1000 && toPlace.Len() < (tag >= 3000 ? 0.9 : 3.2);
	if (!near) ready = false;
	else if (tryClock-- <= 0 && tag >= 3000)
	{
		tryClock = 12;
		ready = sim.AimAt(std::string(), tag - 3000, console);
	}
	else if (tryClock < 0)
	{
		// from here the body can be led to the place of the station
		tryClock = 12;
		const bool fr = tag < 2000;
		const Vec4& dock = fr ? world->m.frames[tag - 1000].dock : world->m.compasses[tag - 2000].dock;
		const std::string& id = fr ? world->m.frames[tag - 1000].id : world->m.compasses[tag - 2000].id;
		std::vector<Vec4> way;
		ready = sim.Docked(dock, fr ? world->m.frames[tag - 1000].dockRadius : world->m.compasses[tag - 2000].dockRadius)
			|| (sim.PlanApproach(dock, id, way) && sim.AimAt(id, -1, console));
	}
	if (near && ready)
	{
		const bool mine = (tag >= 3000 && sim.aim.kind == AimKey) || (tag >= 2000 && tag < 3000 && sim.aim.kind == AimCompass) || (tag < 2000 && sim.aim.kind == AimFrame);
		if (mine && sim.aim.usable) { g.click = true; cursor = -1; return; }
		g.look = true;
		g.dir = console;
		g.lookOn = sim.ViewDir().Dot(console) < std::cos(2.5 * kDeg);
		cursor = -1;
		return;
	}

	const double tilt = Deg(std::acos(ClampT(b.c[BN].v[AW], -1.0, 1.0)));
	if (tilt > 4.0 && (sim.abilities & (AbRotateFn | AbRotateRn | AbRotateUn))) g.Add(ActStraighten, tilt, 90.0, true);

	const NavGraph& n = world->nav;
	if (n.Empty()) return;
	if (clock-- <= 0)
	{
		clock = 12;
		const int k = Nearest(sim);
		if (k >= 0)
		{
			cursor = k;
			// the farthest place of the way that can be reached in a straight walk
			const std::vector<Vec4> go = sim.GateOffsets();
			std::vector<int> way(1, k);
			double l = (n.nodes[k] - sim.s.p).Len();
			while (next[way.back()] >= 0 && l < 7.0 && way.size() < 24) { l += (n.nodes[next[way.back()]] - n.nodes[way.back()]).Len(); way.push_back(next[way.back()]); }
			int lo = 0, hi = (int)way.size() - 1;
			while (lo < hi)
			{
				const int mid = (lo + hi + 1) / 2;
				bool there, fell;
				sim.Walk(sim.s.p, n.nodes[way[mid]], go, there, fell, 0.16);
				if (there && !fell) lo = mid; else hi = mid - 1;
			}
			cursor = way[lo];
			// standing on it already: go on to the following place, that may lie under an edge
			Vec4 off = n.nodes[cursor] - sim.s.p;
			if (!sim.Free4()) off.v[1] = 0.0;
			if (off.Len() < (stall > 90 ? 0.06 : 0.30) && next[cursor] >= 0) cursor = next[cursor];
			aimPoint = n.nodes[cursor];
			if (next[cursor] < 0 && (aimPoint - place).Len() < 1.2) aimPoint = place;
		}
	}
	if (cursor < 0) return;
	// no progress: the next place has to be met exactly
	const double togo = dist[cursor] + (n.nodes[cursor] - sim.s.p).Len();
	if (togo < bestGo - 0.25 || togo > bestGo + 3.0) { bestGo = togo; stall = 0; }
	else if (++stall > 300)
	{
		// five seconds without coming nearer: this way does not work from here, look for another one
		stall = 0;
		bestGo = 1e300;
		if (avoid.size() != n.nodes.size()) avoid.assign(n.nodes.size(), 0.f);
		for (size_t i = 0; i < n.nodes.size(); ++i) if ((n.nodes[i] - n.nodes[cursor]).Len() < 0.8) avoid[i] += 6.f;
		Plan(sim, place, gates);
		clock = 0;
		return;
	}
	// standing on the last place already
	Vec4 d = aimPoint - sim.s.p;
	if (!sim.Free4()) d.v[1] = 0.0;
	if (tag == 1 && next[cursor] < 0) d += world->m.exit.plane.a * 2.5;
	const double h = d.Dot(b.c[BN]);
	const Vec4 seen = d - b.c[BN] * h;
	g.go = true;
	g.point = sim.s.p + d;
	if (!sim.Free4()) g.point.v[1] = aimPoint.v[1];
	if (seen.Len() > (stall > 90 ? 0.08 : 0.30))
	{
		g.look = true;
		g.dir = seen.Unit();
		const Vec4 f = b.c[BF];
		g.lookOn = f.Dot(g.dir) < std::cos(12.0 * kDeg);
	}
	const double fine = stall > 90 || seen.Len() < 0.7 ? 0.06 : 0.22;
	// Pressed into a corner by both movements at once: ask for one after the other.
	const int one = stall < 90 || stall > 270 ? 0 : (stall < 180 ? 1 : 2);
	if (sim.abilities & AbMoveN) g.Add(ActMoveNPos, h, 5.0, std::fabs(h) > fine && one != 2);
	g.walk = g.look && !g.lookOn && !(one == 1 && std::fabs(h) > fine);
	for (int k = cursor, c = 0; k >= 0 && c < 40; k = next[k], ++c) g.path.push_back(n.nodes[k]);
}

void Mentor::Update(const Sim& sim, Guide& g)
{
	g = Guide();
	if (!world || world != sim.world) Reset(sim.world);
	if (!world) return;
	switch (sim.s.mode)
	{
	case ModeFrame:
	case ModeCompass: Station(sim, g); break;
	case ModeObject: Key(sim, g); break;
	case ModeNavigation: Way(sim, g); break;
	default: break;
	}
}

} // namespace to4
