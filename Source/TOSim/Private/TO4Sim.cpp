#include "TO4Sim.h"

namespace to4
{

static const double kWalk = 2.4, kSlow = 1.2, kAccel = 10.0, kGravity = 9.81, kStep = 0.20, kSkin = 0.005;
static const double kFloorNormal = 0.69;

const char* ActionName(int a)
{
	static const char* n[ActCount] = {
		"move_f_pos", "move_f_neg", "move_r_pos", "move_r_neg", "move_n_pos", "move_n_neg", "move_u_pos", "move_u_neg",
		"rotate_fn_pos", "rotate_fn_neg", "rotate_rn_pos", "rotate_rn_neg", "rotate_un_pos", "rotate_un_neg", "rotate_ru_pos", "rotate_ru_neg",
		"object_zw_pos", "object_zw_neg", "object_xw_pos", "object_xw_neg", "object_yw_pos", "object_yw_neg", "object_xy_pos", "object_xy_neg",
		"slow", "fine", "interact", "cancel", "reset", "straighten", "hint"};
	return a >= 0 && a < ActCount ? n[a] : "";
}

uint32_t AbilityMask(const std::vector<std::string>& names)
{
	uint32_t m = 0;
	for (size_t i = 0; i < names.size(); ++i)
	{
		const std::string& s = names[i];
		if (s == "move_n") m |= AbMoveN;
		else if (s == "rotate_fn") m |= AbRotateFn;
		else if (s == "rotate_rn") m |= AbRotateRn;
		else if (s == "object") m |= AbObject;
		else if (s == "move_u") m |= AbMoveU;
		else if (s == "rotate_un") m |= AbRotateUn;
		else if (s == "rotate_ru") m |= AbRotateRu;
		else if (s == "pitch_basis") m |= AbPitchBasis;
		else if (s == "object_YW") m |= AbObjectYW;
	}
	return m;
}

Sim::Sim() : world(nullptr), abilities(0), surface(0), aimPathFor(-1), aimPathTick(0), posesFor(-1), shifting(false), rotating(false), shiftQuiet(0), rotateQuiet(0), contactQuiet(0), exitSide(-1)
{
	for (int i = 0; i < 6; ++i) activeTurn[i] = activeObj[i] = 0;
	for (int i = 0; i < 12; ++i) snapLeft[i] = 0;
}

void Sim::Enter(const World* w, uint32_t ab, const Mat4* basis)
{
	world = w;
	abilities = ab;
	s = SimState();
	body = BodyShape();
	body.sphere = w->m.free4;
	col.Build(*w, body);
	s.p = w->m.start;
	if (basis) s.b = *basis;
	else RotateColumns(s.b, BR, BF, -w->m.startYawDeg * kDeg);
	s.keys.assign(w->m.keys.size(), KeyState());
	s.gateBits.assign(w->m.gates.size(), 0);
	s.gateOpen.assign(w->m.gates.size(), 0.0);
	s.frameDone.assign(w->m.frames.size(), 0);
	s.compassProgress.assign(w->m.compasses.size(), 0);
	s.discovered.assign(w->m.groups.size(), 0);
	s.grounded = !body.sphere;
	if (!body.sphere) Drop(s.p, 0.5, GateOffsets(), &surface);
	s.checkpoint = 0;
	s.checkpointP = s.p;
	s.checkpointB = s.b;
	saved.keys = s.keys;
	saved.gateBits = s.gateBits;
	saved.frameDone = s.frameDone;
	saved.discovered = s.discovered;
	saved.compassProgress = s.compassProgress;
	events.clear();
	exitSide = w->m.exit.plane.Dist(s.p);
	shifting = rotating = false;
	aimPath.clear();
	aimPathFor = -1;
	aimPathTick = 0;
	posesFor = -1;
	poses.clear();
	for (int i = 0; i < 12; ++i) snapLeft[i] = 0;
	UpdateProgress();
	events.clear();
	UpdateAim();
}

Vec4 Sim::Eye() const { return body.sphere ? s.p : s.p + Vec4(0, body.eye, 0, 0); }

Vec4 Sim::ViewDir() const
{
	if (body.sphere) return s.b.c[BF];
	return s.b.c[BF] * std::cos(s.pitch) + s.b.c[BU] * std::sin(s.pitch);
}

std::vector<Vec4> Sim::GateOffsets() const
{
	std::vector<Vec4> r(world->m.gates.size());
	for (size_t i = 0; i < r.size(); ++i) r[i] = world->m.gates[i].open * Smooth01(s.gateOpen[i]);
	return r;
}

double Sim::Rate(double normal, const InputFrame& in) const
{
	double r = settings.comfort ? MinT(normal, settings.comfortDegS) : normal;
	if (in.Held(ActFine)) r = MinT(r, settings.fineDegS);
	return r;
}

// Discrete comfort mode: a key edge queues one snap that is played at the rotation rate. Every intermediate pose is valid.
double Sim::SnapStep(int slot, double axis, double rate)
{
	if (std::fabs(snapLeft[slot]) < 1e-9 && axis != 0.0) snapLeft[slot] = axis * settings.snapDeg;
	const double d = ClampT(snapLeft[slot], -rate * kTick * 2.0, rate * kTick * 2.0);
	snapLeft[slot] -= d;
	if (std::fabs(snapLeft[slot]) < 1e-9) snapLeft[slot] = 0.0;
	return d;
}

void Sim::Turn(const InputFrame& in, bool)
{
	for (int i = 0; i < 6; ++i) activeTurn[i] = 0;
	const double my = settings.invertY ? -in.mouseY : in.mouseY;
	const double yaw = -in.mouseX * settings.mouseSensitivity;
	if (yaw != 0.0) { RotateColumns(s.b, BR, BF, yaw * kDeg); activeTurn[0] = yaw; }
	if (body.sphere)
	{
		if ((abilities & AbPitchBasis) && my != 0.0)
		{
			const double a = -my * settings.mouseSensitivity;
			RotateColumns(s.b, BU, BF, a * kDeg);
			activeTurn[1] = a;
		}
	}
	else s.pitch = ClampT(s.pitch + my * settings.mouseSensitivity * kDeg, -85 * kDeg, 85 * kDeg);

	static const int pos[4] = {ActRotFnPos, ActRotRnPos, ActRotUnPos, ActRotRuPos};
	static const int ci[4] = {BF, BR, BU, BR}, cj[4] = {BN, BN, BN, BU};
	const uint32_t need[4] = {AbRotateFn, AbRotateRn, AbRotateUn, AbRotateRu};
	const double rate = Rate(settings.rotationDegS, in);
	double left[4] = {0, 0, 0, 0};
	bool near = false;
	if (s.mode == ModeFrame || s.mode == ModeCompass)
	{
		TurnTask t;
		if (s.mode == ModeFrame) FrameTask(*this, s.station, t); else CompassTask(*this, s.station, t);
		left[0] = t.fn; left[1] = t.rn; left[2] = t.un; left[3] = t.ru;
		near = true;
	}
	for (int k = 0; k < 4; ++k)
	{
		if (!(abilities & need[k])) continue;
		if (k >= 2 && !body.sphere) continue;
		const double ax = in.Axis(pos[k]);
		// Close to the goal of a station the turn becomes slower, so that a hand can stop there. The goal itself never moves
		// and nothing turns without a key.
		const double slow = near && ax * left[k] > 0.0 ? ClampT(std::fabs(left[k]) / 14.0, 0.28, 1.0) : 1.0;
		const double a = settings.snap && !in.Held(ActFine) ? SnapStep(k, ax, rate) : ax * rate * slow * kTick;
		if (a == 0.0) continue;
		RotateColumns(s.b, ci[k], cj[k], a * kDeg);
		activeTurn[2 + k] = a;
	}
	if (in.Held(ActStraighten)) Straighten(in);
	if (body.sphere) Orthonormalize(s.b); else OrthonormalizeGravity(s.b);
}

// The section returns to the ordinary directions along the shortest way, as long as the key is held. Only what the player
// could do with single turns: without the ability to tilt there is nothing to return from.
void Sim::Straighten(const InputFrame& in)
{
	if (!(abilities & (AbRotateFn | AbRotateRn | AbRotateUn))) return;
	const double step = Rate(MaxT(70.0, settings.rotationDegS), in) * kDeg * kTick;
	const Vec4 e = Vec4::Axis(AW), n = s.b.c[BN];
	const double c = ClampT(n.Dot(e), -1.0, 1.0), a = std::acos(c);
	if (a > 1e-7)
	{
		// direction of the turn inside the plane of both normals; opposite normals turn through the view direction
		Vec4 t = e - n * c;
		if (t.Len() < 1e-6) t = s.b.c[BF];
		t = t.Unit();
		const double q = MinT(a, step);
		const Vec4 to = q >= a ? e : (n * std::cos(q) + t * std::sin(q)).Unit();
		const double along[3] = {t.Dot(s.b.c[BF]), t.Dot(s.b.c[BR]), t.Dot(s.b.c[BU])};
		ParallelTransport(s.b, n, to);
		s.b.c[BN] = to;
		// the indicators show the pairs of axes that really took part
		for (int k = 0; k < 3; ++k) if (std::fabs(along[k]) > 0.05) activeTurn[2 + k] += -along[k] * q / kDeg;
	}
	else s.b.c[BN] = e;
	if (!body.sphere) return;
	const Vec4 y = Vec4::Axis(AY), u = s.b.c[BU];
	const double cu = ClampT(u.Dot(y), -1.0, 1.0), au = std::acos(cu);
	if (a <= 1e-7 && au > 1e-7)
	{
		Vec4 t = y - u * cu;
		if (t.Len() < 1e-6) t = s.b.c[BF];
		t = t.Unit();
		const double q = MinT(au, step);
		const Vec4 to = q >= au ? y : (u * std::cos(q) + t * std::sin(q)).Unit();
		ParallelTransport(s.b, u, to);
		s.b.c[BU] = to;
		s.b.c[BN] = e;
	}
}

// One horizontal displacement by the rules of the feet: slide along walls, climb a step of 0.20 m.
Vec4 Sim::Stride(const Vec4& from, const Vec4& d, const std::vector<Vec4>& go, bool grounded, bool& blocked, Vec4& n, int& mat) const
{
	blocked = false;
	Vec4 p = Slide(from, d, go, blocked, n, true);
	const double want2 = d.Len();
	if (grounded && blocked && want2 > 1e-9 && n.v[1] > -kFloorNormal)
	{
		// Try the same motion 0.20 m higher, every segment is swept. A wall that leans over the stairs moves the body
		// aside while it rises.
		Vec4 q = from, n2;
		bool b2 = false;
		for (int i = 0; i < 3 && from.v[1] + kStep + 1e-4 - q.v[1] > 1e-3; ++i) q = Slide(q, Vec4(0, from.v[1] + kStep + 1e-4 - q.v[1], 0, 0), go, b2, n2, false);
		const Vec4 lifted = q;
		b2 = false;
		q = Slide(q, d, go, b2, n2, true);
		const double flatGain = (q - lifted).Dot(d) - (p - from).Dot(d);
		if (Drop(q, kStep + 0.03, go, &mat) && q.v[1] - from.v[1] <= kStep + 1e-3 && flatGain > 1e-7 * want2)
		{
			p = q;
			blocked = b2;
			n = n2;
		}
	}
	return p;
}

// A body that is held by less than three centimetres of an edge glides past it: such a lip is invisible for the player.
// Returns the step to the side for this tick, nothing when there is no free way beside the edge.
Vec4 Sim::PassEdge(const Vec4& from, const Vec4& dir, const std::vector<Vec4>& go) const
{
	const double reach = 0.03, ahead = 0.12;
	// orthogonal directions across the motion, horizontal ones in the chapters with gravity
	Vec4 side[3];
	int n = 0;
	const int need = body.sphere ? 3 : 2;
	bool used[4] = {false, !body.sphere, false, false};
	while (n < need)
	{
		int best = -1;
		double most = -1.0;
		Vec4 v;
		for (int a = 0; a < 4; ++a)
		{
			if (used[a]) continue;
			Vec4 x = Vec4::Axis(a);
			x -= dir * dir.v[a];
			for (int k = 0; k < n; ++k) x -= side[k] * side[k].v[a];
			if (x.Len() > most) { most = x.Len(); best = a; v = x; }
		}
		used[best] = true;
		side[n++] = v.Unit();
	}
	for (int pass = 0; pass < 2; ++pass)             // the axes first, then the diagonals
		for (int c = 0; c < 27; ++c)
		{
			const int k[3] = {c % 3 - 1, c / 3 % 3 - 1, c / 9 - 1};
			const int sum = std::abs(k[0]) + std::abs(k[1]) + std::abs(k[2]);
			if (sum == 0 || (n < 3 && k[2] != 0) || (pass == 0) != (sum == 1)) continue;
			Vec4 e = side[0] * k[0] + side[1] * k[1];
			if (n == 3) e += side[2] * k[2];
			e = e.Unit();
			SweepHit h;
			col.Sweep(from, e * reach, go, h);
			const double free = reach * h.t - (h.hit ? 1e-4 : 0.0);
			if (free < 5e-4) continue;
			const Vec4 q = from + e * free;
			bool b = false;
			Vec4 m;
			int mat = 0;
			Vec4 t = body.sphere ? Slide(q, dir * ahead, go, b, m, false) : Stride(q, dir * ahead, go, true, b, m, mat);
			if ((t - q).Dot(dir) < 0.8 * ahead || (!body.sphere && !Drop(t, kStep + 0.02, go, &mat))) continue;
			return e * MinT(free, 0.6 * kTick);
		}
	return Vec4();
}

Vec4 Sim::Walk(const Vec4& from, const Vec4& to, const std::vector<Vec4>& go, bool& arrived, bool& fell, double step) const
{
	arrived = fell = false;
	Vec4 p = from;
	if (body.sphere)
	{
		SweepHit h;
		col.Sweep(from, to - from, go, h);
		arrived = !h.hit;
		return from + (to - from) * MaxT(0.0, h.t - (h.hit ? 1e-3 : 0.0));
	}
	double best = 1e300;
	int stuck = 0;
	for (int it = 0; it < 4000; ++it)
	{
		Vec4 d = to - p;
		d.v[1] = 0.0;
		const double l = d.Len();
		if (l < 1e-4) break;
		if (l > best - step * 0.1) { if (++stuck > 6) return p; } else { best = l; stuck = 0; }
		bool blocked = false;
		Vec4 n;
		int mat = 0;
		Vec4 q = Stride(p, d * MinT(1.0, step / l), go, true, blocked, n, mat);
		if (!Drop(q, kStep + 0.02, go, &mat))
		{
			// nothing under the feet: straight down to the next floor
			SweepHit h;
			col.Sweep(q, Vec4(0, -60.0, 0, 0), go, h);
			q.v[1] -= 60.0 * h.t;
			Drop(q, 0.05, go, &mat);
			fell = p.v[1] - q.v[1] > kStep + 0.02;
			if (fell) return q;
		}
		p = q;
	}
	arrived = std::fabs(p.v[1] - to.v[1]) < 0.35;
	return p;
}

bool Sim::Ground(Vec4& p, const std::vector<Vec4>& go, double depth) const
{
	if (!col.Inside(p, go, 1e-4)) return false;
	return body.sphere || Drop(p, depth, go, nullptr);
}

bool Sim::PlanApproach(const Vec4& dock, const std::string& station, std::vector<Vec4>& path) const
{
	path.clear();
	Vec4 d;
	int k = 0;
	for (size_t i = 0; i < world->m.solids.size(); ++i)
		if (world->m.solids[i].station == station && world->m.solids[i].collide) { d += world->solidGeo[i].box.Center() - dock; ++k; }
	if (!body.sphere) d.v[1] = 0.0;
	if (!k || d.Len() < 1e-3) return false;
	d = d.Unit();
	const std::vector<Vec4> go = GateOffsets();
	const Vec4 off = s.p - dock;
	const double a = off.Dot(d), front = body.sphere ? 1.7 : 1.3, side = 1.3;
	Vec4 lat = off - d * a;
	if (!body.sphere) lat.v[1] = 0.0;
	const Vec4 m = dock - d * front;
	// ways around the console, the shorter ones first
	std::vector<std::vector<Vec4>> ways;
	std::vector<Vec4> w;
	w.push_back(dock); ways.push_back(w);
	w.clear(); w.push_back(m); w.push_back(dock); ways.push_back(w);
	w.clear(); w.push_back(m + lat); w.push_back(m); w.push_back(dock); ways.push_back(w);
	std::vector<Vec4> out;
	if (lat.Len() > 0.05) out.push_back(lat.Unit());
	for (int i = 0; i < 4; ++i)
	{
		if (!body.sphere && i == AY) continue;
		Vec4 e = Vec4::Axis(i);
		e -= d * e.Dot(d);
		if (e.Len() > 0.5) { out.push_back(e.Unit()); out.push_back(-e.Unit()); }
	}
	for (size_t i = 0; i < out.size(); ++i)
	{
		const Vec4 q = out[i] * side + lat * (lat.Len() > 0.05 && out[i].Dot(lat.Unit()) > 0.999 ? 0.0 : 1.0);
		w.clear();
		if (a > -front) w.push_back(dock + d * a + q);
		w.push_back(m + q); w.push_back(m); w.push_back(dock);
		ways.push_back(w);
	}
	for (size_t i = 0; i < ways.size(); ++i)
	{
		Vec4 p = s.p;
		bool ok = true;
		double len = 0;
		for (size_t q = 0; q < ways[i].size() && ok; ++q)
		{
			bool there, fell;
			const Vec4 e = Walk(p, ways[i][q], go, there, fell);
			ok = there && !fell;
			len += (e - p).Len();
			p = e;
		}
		Vec4 miss = p - dock;
		if (ok && len < 9.0 && miss.Len() < 0.05) { path = ways[i]; return true; }
	}
	return false;
}

// The motion nearest to d that enters none of the half spaces; n points into them. Every subset of the planes is tried,
// so wedges between walls at any angle are passed along their common direction.
static Vec4 Clip(const Vec4& d, const Vec4* n, int count)
{
	Vec4 best;
	double most = 0.0;
	const double eps = 1e-10 * d.Len() + 1e-16;
	for (int set = 0; set < (1 << count); ++set)
	{
		Vec4 e[4], q = d;
		int m = 0;
		bool ok = true;
		for (int k = 0; k < count && ok; ++k)
		{
			if (!(set >> k & 1)) continue;
			Vec4 v = n[k];
			for (int a = 0; a < m; ++a) v -= e[a] * e[a].Dot(n[k]);
			ok = m < 4 && v.Len() > 1e-5;
			if (ok) { e[m] = v.Unit(); q -= e[m] * e[m].Dot(d); ++m; }
		}
		for (int k = 0; k < count && ok; ++k) ok = q.Dot(n[k]) <= eps;
		if (ok && q.Len2() > most) { most = q.Len2(); best = q; }
	}
	return best;
}

Vec4 Sim::Slide(const Vec4& from, const Vec4& disp, const std::vector<Vec4>& go, bool& blocked, Vec4& normal, bool flat) const
{
	Vec4 p = from, d = disp;
	blocked = false;
	Vec4 walls[5], floors[5];          // floors: rise per metre, in the horizontal directions
	double leans[5];
	int nw = 0, nf = 0;
	for (int it = 0; it < 5 && d.Len2() > 1e-18; ++it)
	{
		SweepHit h;
		col.Sweep(p, d, go, h);
		if (!h.hit) { p += d; break; }
		blocked = true;
		Vec4 n = h.n;
		if (n.Len2() < 0.5) break;
		const bool floorLike = n.v[1] < -kFloorNormal;
		// On a slope the floor is always met first; what stops the body is the face behind it.
		if (it == 0 || (flat && !floorLike && normal.v[1] < -kFloorNormal)) normal = n;
		const double into = h.n.Dot(d);
		double t = h.t;
		if (!floorLike && into > 1e-12) t = MaxT(0.0, t - kSkin / into);
		p += d * t;
		d = d * (1.0 - t);
		Vec4 q;
		if (!flat)
		{
			walls[nw++] = n;
			q = Clip(d, walls, nw);
			for (int k = 0; k < nw; ++k) q -= walls[k] * 1e-12;
		}
		else
		{
			// Steep faces act as walls in gravity chapters; one that leans over the body gives way while the floor rises.
			// A floor lifts the motion: slopes are climbed with the horizontal speed of the level floor.
			Vec4 a = n;
			a.v[1] = 0.0;
			if (floorLike) floors[nf++] = a * (-1.0 / n.v[1]);
			else
			{
				if (a.Len() < 0.05) break;
				leans[nw] = MaxT(0.0, n.v[1] / a.Len());
				walls[nw++] = a.Unit();
			}
			d.v[1] = 0.0;
			Vec4 g;
			for (int k = 0; k < nf; ++k) if (floors[k].Dot(d) > MaxT(0.0, g.Dot(d))) g = floors[k];
			for (int pass = 0; pass < 2; ++pass)
			{
				Vec4 w[5];
				for (int k = 0; k < nw; ++k) w[k] = (walls[k] + g * leans[k]).Unit();
				q = Clip(d, w, nw);
				for (int k = 0; k < nw; ++k) q -= w[k] * 1e-12;
				if (g.Dot(q) >= 0.0) break;
				g = Vec4();
			}
			double rise = 0.0;
			for (int k = 0; k < nf; ++k) rise = MaxT(rise, floors[k].Dot(q) + 1e-12);
			q.v[1] = rise;
		}
		if (q.Len2() < 1e-18 || q.Dot(disp) <= 0.0) break;
		d = q;
	}
	return p;
}

bool Sim::Drop(Vec4& p, double dist, const std::vector<Vec4>& go, int* mat) const
{
	SweepHit h;
	col.Sweep(p, Vec4(0, -dist, 0, 0), go, h);
	if (!h.hit || h.n.v[1] > -kFloorNormal) return false;
	// The sweep allows 1e-7 m of contact tolerance; rest exactly on the surface so that equal storeys join.
	p.v[1] -= dist * h.t - 1e-7 / MaxT(0.5, -h.n.v[1]);
	if (mat)
	{
		int m = -1;
		if (h.cell >= 0 && h.plane < (int)world->m.freeCells[h.cell].planes.size()) m = world->m.freeCells[h.cell].planes[h.plane].mat;
		if (h.solid >= 0 && h.plane < (int)world->m.solids[h.solid].planes.size()) m = world->m.solids[h.solid].planes[h.plane].mat;
		if (m >= 0) *mat = world->m.materials[m].surface;
	}
	return true;
}

static Vec4 Approach(const Vec4& v, const Vec4& target, double maxStep)
{
	const Vec4 d = target - v;
	const double l = d.Len();
	return l <= maxStep ? target : v + d * (maxStep / l);
}

void Sim::MoveGravity(const InputFrame& in)
{
	const std::vector<Vec4> go = GateOffsets();
	const double sp = in.Held(ActSlow) ? kSlow : kWalk;
	double a[3] = {in.Axis(ActMoveRPos), in.Axis(ActMoveFPos), (abilities & AbMoveN) ? in.Axis(ActMoveNPos) : 0.0};
	const double l = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]);
	Vec4 want = (s.b.c[BR] * a[0] + s.b.c[BF] * a[1] + s.b.c[BN] * a[2]) * (sp / MaxT(1.0, l));
	want.v[1] = 0.0;
	s.vel = Approach(s.vel, want, kAccel * kTick * (s.grounded ? 1.0 : 0.35));
	s.vel.v[1] = 0.0;
	const Vec4 d = s.vel * kTick;
	const Vec4 p0 = s.p;
	lastWish = want * kTick;
	bool blocked = false;
	Vec4 n;
	int underfoot = surface;
	const double want2 = d.Len();
	Vec4 p = Stride(s.p, d, go, s.grounded, blocked, n, underfoot);
	if (blocked && s.grounded && l > 0.0 && (p - s.p).Dot(want) <= 0.3 * d.Dot(want))
	{
		const Vec4 e = PassEdge(p, want.Unit(), go);
		SweepHit h;
		if (e.Len2() > 0.0) { col.Sweep(p, e, go, h); p += e * h.t; }
	}
	if (s.grounded)
	{
		int mat = surface;
		Vec4 q = p;
		if (Drop(q, kStep + 0.02, go, &mat)) { p = q; surface = mat; s.vy = 0.0; }
		else { s.grounded = false; s.vy = 0.0; }
		if (s.grounded)
		{
			const double dy = p.v[1] - p0.v[1];
			s.eyeLift = ClampT(s.eyeLift - dy, -0.45, 0.45);
		}
	}
	else
	{
		s.vy = MaxT(-30.0, s.vy - kGravity * kTick);
		SweepHit h;
		const double fall = s.vy * kTick;
		col.Sweep(p, Vec4(0, fall, 0, 0), go, h);
		p.v[1] += fall * h.t;
		if (h.hit)
		{
			if (h.n.v[1] < -kFloorNormal)
			{
				if (s.vy < -1.2) events.push_back(SimEvent(EvLanding, surface, -s.vy, p));
				s.grounded = true;
				s.vy = 0.0;
				int mat = surface;
				Drop(p, 0.02, go, &mat);
				surface = mat;
			}
			else
			{
				// glide off a steep edge
				Vec4 hn = h.n;
				hn.v[1] = 0.0;
				if (hn.Len() > 0.05) { bool b3; Vec4 n3; p = Slide(p, hn.Unit() * (-0.01), go, b3, n3, true); }
			}
		}
	}
	s.eyeLift *= std::exp(-kTick * 11.0);
	if (std::fabs(s.eyeLift) < 1e-6) s.eyeLift = 0.0;
	lastMove = p - p0;
	Vec4 hv = lastMove;
	hv.v[1] = 0.0;
	if (blocked)
	{
		// keep only what really happened, never more than requested
		Vec4 nv = hv * (1.0 / kTick);
		if (nv.Len() > s.vel.Len()) nv = nv * (s.vel.Len() / MaxT(1e-9, nv.Len()));
		s.vel = nv;
		if (contactQuiet <= 0.0 && want2 > 1e-4 && hv.Len() < want2 * 0.4)
		{
			events.push_back(SimEvent(EvContact, 0, std::fabs(n.Dot(s.b.c[BN])), p));
			contactQuiet = 0.6;
		}
	}
	s.p = p;
	if (s.grounded)
	{
		s.stride += hv.Len();
		if (hv.Len() < 0.2 * kTick) s.stride = MinT(s.stride, 0.45);
		const double len = in.Held(ActSlow) ? 0.68 : 0.84;
		if (s.stride >= len) { s.stride -= len; events.push_back(SimEvent(EvFootstep, surface, in.Held(ActSlow) ? 0.6 : 1.0, p)); }
	}
	else s.stride = 0.0;
}

void Sim::MoveFree(const InputFrame& in)
{
	const std::vector<Vec4> go = GateOffsets();
	const double sp = in.Held(ActSlow) ? kSlow : kWalk;
	const double a[4] = {in.Axis(ActMoveRPos), (abilities & AbMoveU) ? in.Axis(ActMoveUPos) : 0.0, in.Axis(ActMoveFPos), (abilities & AbMoveN) ? in.Axis(ActMoveNPos) : 0.0};
	double l = 0;
	Vec4 want;
	for (int i = 0; i < 4; ++i) { l += a[i] * a[i]; want += s.b.c[i] * a[i]; }
	want = want * (sp / MaxT(1.0, std::sqrt(l)));
	s.vel = Approach(s.vel, want, kAccel * kTick);
	lastWish = want * kTick;
	const Vec4 d = s.vel * kTick, p0 = s.p;
	bool blocked = false;
	Vec4 n;
	s.p = Slide(s.p, d, go, blocked, n, false);
	if (blocked && want.Len2() > 1e-6 && (s.p - p0).Dot(want) <= 0.3 * d.Dot(want))
	{
		const Vec4 e = PassEdge(s.p, want.Unit(), go);
		SweepHit h;
		if (e.Len2() > 0.0) { col.Sweep(s.p, e, go, h); s.p += e * h.t; }
	}
	lastMove = s.p - p0;
	if (blocked)
	{
		Vec4 nv = lastMove * (1.0 / kTick);
		if (nv.Len() > s.vel.Len()) nv = nv * (s.vel.Len() / MaxT(1e-9, nv.Len()));
		s.vel = nv;
		if (contactQuiet <= 0.0 && d.Len() > 1e-4 && lastMove.Len() < d.Len() * 0.4)
		{
			events.push_back(SimEvent(EvContact, 0, std::fabs(n.Dot(s.b.c[BN])), s.p));
			contactQuiet = 0.6;
		}
	}
}

// ---------------------------------------------------------------------------
// Stations

bool Sim::Docked(const Vec4& dock, double radius) const
{
	Vec4 d = s.p - dock;
	if (!body.sphere)
	{
		if (std::fabs(d.v[1]) > 0.05 || !s.grounded) return false;
		d.v[1] = 0.0;
	}
	return d.Len() <= radius + 1e-9;
}

double Sim::FrameResidual(int i) const
{
	const FrameDef& f = world->m.frames[i];
	double r = 0.0;
	for (int k = 0; k < 3; ++k)
		for (int q = -1; q <= 1; q += 2)
		{
			const Vec4 e = f.center + f.target.c[k] * (f.halfLen * q);
			r = MaxT(r, std::fabs(s.b.c[BN].Dot(e - s.p)));
		}
	return r / f.tol;
}

bool Sim::FrameAligned(int i) const
{
	const FrameDef& f = world->m.frames[i];
	if (FrameResidual(i) > 1.0) return false;
	if (s.b.c[BF].Dot(f.target.c[BF]) < std::cos(f.fwdTolDeg * kDeg)) return false;
	if (f.upTolDeg > 0 && s.b.c[BU].Dot(f.target.c[BU]) < std::cos(f.upTolDeg * kDeg)) return false;
	return true;
}

double Sim::CompassError(int i) const
{
	const CompassDef& c = world->m.compasses[i];
	const int k = MinT(s.compassProgress[i], (int)c.targets.size() - 1);
	Vec4 d = c.targets[k] - c.center;
	if (!body.sphere) d.v[1] = 0.0;
	if (d.Len() < 1e-9) return kPi;
	return std::acos(ClampT(d.Unit().Dot(s.b.c[BF]), -1.0, 1.0));
}

Vec4 Sim::KeyCenter(int k) const
{
	const KeyDef& d = world->m.keys[k];
	return d.home + (d.socket - d.home) * Smooth01(s.keys[k].slide);
}

Convex4 Sim::KeyBody(int k) const { return MakeBox(KeyCenter(k), s.keys[k].o, world->m.keys[k].half); }

bool Sim::KeyReady(int k) const
{
	const KeyDef& d = world->m.keys[k];
	// the cheap part first
	for (int i = 0; i < 4; ++i)
	{
		double r = 0.0;
		for (int j = 0; j < 4; ++j) r += std::fabs(d.normal[i].Dot(s.keys[k].o.c[j])) * d.half.v[j];
		if (r > d.socketHalf[i] - d.clearance + 1e-10) return false;
	}
	const FitReport f = KeyFit(k);
	return f.fits && f.pathClear;
}

static double BoxSupport(const Mat4& o, const Vec4& h, const Vec4& a)
{
	double r = 0.0;
	for (int i = 0; i < 4; ++i) r += std::fabs(a.Dot(o.c[i])) * h.v[i];
	return r;
}

static double Pow2(double x) { return x * x; }

bool Sim::KeyPoseFree(int k, const Mat4& o, const Vec4& c) const
{
	const Vec4& h = world->m.keys[k].half;
	bool in = false;
	for (size_t i = 0; i < world->m.freeCells.size() && !in; ++i)
	{
		const std::vector<BodyPlane>& pl = world->m.freeCells[i].planes;
		bool ok = true;
		for (size_t q = 0; q < pl.size() && ok; ++q) ok = pl[q].p.Dist(c) + BoxSupport(o, h, pl[q].p.a) <= 1e-9;
		in = ok;
	}
	if (!in) return false;
	const std::vector<Vec4> go = GateOffsets();
	for (size_t i = 0; i < world->m.solids.size(); ++i)
	{
		const BodyDef& b = world->m.solids[i];
		Vec4 c0 = c;
		if (b.gate >= 0) c0 -= go[b.gate];
		bool hit = true;
		for (size_t q = 0; q < b.planes.size() && hit; ++q) hit = b.planes[q].p.Dist(c0) < BoxSupport(o, h, b.planes[q].p.a);
		// axes of the key itself
		for (int q = 0; q < 4 && hit; ++q)
		{
			const double m = o.c[q].Dot(c0);
			double lo = 1e300, hi = -1e300;
			for (size_t v = 0; v < world->solidGeo[i].verts.size(); ++v) { const double e = o.c[q].Dot(world->solidGeo[i].verts[v]); lo = MinT(lo, e); hi = MaxT(hi, e); }
			hit = lo < m + h.v[q] && hi > m - h.v[q];
		}
		if (hit) return false;
	}
	return true;
}

FitReport Sim::KeyFit(int k) const { return KeyFit(k, s.keys[k].o); }

FitReport Sim::KeyFit(int k, const Mat4& o) const
{
	const KeyDef& d = world->m.keys[k];
	FitReport r;
	r.fits = true;
	for (int i = 0; i < 4; ++i)
	{
		// |N.(c_key - c_socket)| is zero in the final pose: the key travels along a straight line to the socket centre.
		r.support[i] = BoxSupport(o, d.half, d.normal[i]);
		r.limit[i] = d.socketHalf[i] - d.clearance;
		r.bad[i] = r.support[i] > r.limit[i] + 1e-10;
		r.fits = r.fits && !r.bad[i];
	}
	if (!r.fits) return r;
	// Constant support along a straight path: interval cover by free cells, no contact with solids.
	const Vec4 p = d.home, dv = d.socket - d.home;
	std::vector<std::pair<double, double>> iv;
	for (size_t i = 0; i < world->m.freeCells.size(); ++i)
	{
		const std::vector<BodyPlane>& pl = world->m.freeCells[i].planes;
		double lo = 0.0, hi = 1.0;
		bool ok = true;
		for (size_t q = 0; q < pl.size() && ok; ++q)
		{
			const double v = pl[q].p.Dist(p) + BoxSupport(o, d.half, pl[q].p.a) - 1e-9, g = pl[q].p.a.Dot(dv);
			if (std::fabs(g) < 1e-14) { ok = v <= 0.0; continue; }
			const double t = -v / g;
			if (g > 0) hi = MinT(hi, t); else lo = MaxT(lo, t);
			ok = lo <= hi;
		}
		if (ok) iv.push_back(std::make_pair(lo, hi));
	}
	std::sort(iv.begin(), iv.end());
	double reach = 0.0;
	for (size_t i = 0; i < iv.size(); ++i) if (iv[i].first <= reach + 1e-9) reach = MaxT(reach, iv[i].second);
	r.pathClear = reach >= 1.0 - 1e-9;
	const std::vector<Vec4> go = GateOffsets();
	for (size_t i = 0; i < world->m.solids.size() && r.pathClear; ++i)
	{
		const BodyDef& b = world->m.solids[i];
		Vec4 c0 = p;
		if (b.gate >= 0) c0 -= go[b.gate];
		double lo = 0.0, hi = 1.0;
		bool hit = true;
		for (size_t q = 0; q < b.planes.size() && hit; ++q)
		{
			const double v = b.planes[q].p.Dist(c0) - BoxSupport(o, d.half, b.planes[q].p.a) + 1e-9, g = b.planes[q].p.a.Dot(dv);
			if (std::fabs(g) < 1e-14) { hit = v < 0.0; continue; }
			const double t = -v / g;
			if (g > 0) hi = MinT(hi, t); else lo = MaxT(lo, t);
			hit = lo < hi;
		}
		if (hit) r.pathClear = false;
	}
	return r;
}

void Sim::CommitGate(int g, bool instant)
{
	if (g < 0 || g >= (int)s.gateBits.size() || s.gateBits[g]) return;
	s.gateBits[g] = 1;
	if (instant) s.gateOpen[g] = 1.0;
	const int b = world->m.gates[g].body;
	events.push_back(SimEvent(EvGateCommit, g, 0, b >= 0 ? world->solidGeo[b].box.Center() : s.p));
}

void Sim::UpdateAim()
{
	aim = AimInfo();
	const Vec4 e = Eye(), d = ViewDir();
	const std::vector<Vec4> go = GateOffsets();
	int so, ce, sp;
	const double reach = 3.4, wall = col.Ray(*world, e, d, reach, go, so, ce, sp);
	if (abilities & AbObject)
		for (size_t i = 0; i < world->m.keys.size(); ++i)
		{
			if (s.keys[i].inserted) continue;
			double t0 = 0.0, t1 = 2.2; // a key is taken by hand
			const Convex4 k = KeyBody((int)i);
			if (k.ClipSegment(e, d, t0, t1) && t0 > 1e-6 && t0 <= wall + 1e-6)
			{
				aim.kind = AimKey;
				aim.index = (int)i;
				aim.dist = t0;
				aim.docked = aim.usable = true;
				return;
			}
		}
	if (so >= 0 && !world->m.solids[so].station.empty())
	{
		const std::string& tag = world->m.solids[so].station;
		for (size_t i = 0; i < world->m.frames.size(); ++i)
			if (world->m.frames[i].id == tag && !s.frameDone[i])
			{
				aim.kind = AimFrame;
				aim.index = (int)i;
				aim.dist = wall;
				aim.docked = Docked(world->m.frames[i].dock, world->m.frames[i].dockRadius);
			}
		for (size_t i = 0; i < world->m.compasses.size(); ++i)
			if (world->m.compasses[i].id == tag && s.compassProgress[i] < (int)world->m.compasses[i].targets.size())
			{
				aim.kind = AimCompass;
				aim.index = (int)i;
				aim.dist = wall;
				aim.docked = Docked(world->m.compasses[i].dock, world->m.compasses[i].dockRadius);
			}
	}
	if (aim.kind == AimNone && s.mode == ModeNavigation)
	{
		// standing at the place of a station is enough, the view may already follow the light
		for (size_t i = 0; i < world->m.frames.size(); ++i)
			if (!s.frameDone[i] && Docked(world->m.frames[i].dock, 0.7)) { aim.kind = AimFrame; aim.index = (int)i; aim.dist = 1.0; aim.docked = Docked(world->m.frames[i].dock, world->m.frames[i].dockRadius); }
		for (size_t i = 0; i < world->m.compasses.size(); ++i)
			if (s.compassProgress[i] < (int)world->m.compasses[i].targets.size() && Docked(world->m.compasses[i].dock, 0.7)) { aim.kind = AimCompass; aim.index = (int)i; aim.dist = 1.0; aim.docked = Docked(world->m.compasses[i].dock, world->m.compasses[i].dockRadius); }
	}
	if (aim.kind == AimFrame || aim.kind == AimCompass)
	{
		aim.usable = aim.docked;
		const int tag = aim.kind * 1000 + aim.index;
		if (!aim.docked && s.mode == ModeNavigation && (body.sphere || s.grounded))
		{
			if (aimPathFor != tag || s.tick >= aimPathTick + 10)
			{
				const bool fr = aim.kind == AimFrame;
				if (!PlanApproach(fr ? world->m.frames[aim.index].dock : world->m.compasses[aim.index].dock, fr ? world->m.frames[aim.index].id : world->m.compasses[aim.index].id, aimPath)) aimPath.clear();
				aimPathFor = tag;
				aimPathTick = s.tick;
			}
			aim.usable = !aimPath.empty();
		}
	}
	else aimPathFor = -1;
}

// Direction of the view in which the console of a station is met by the interaction ray.
bool Sim::AimAt(const std::string& station, int key, Vec4& dir) const
{
	const Vec4 e = Eye();
	const std::vector<Vec4> go = GateOffsets();
	Vec4 c;
	double near = 1e30;
	for (size_t i = 0; i < world->m.solids.size(); ++i)
		if (world->m.solids[i].station == station)
		{
			const Vec4 q = world->solidGeo[i].box.Center();
			if ((q - e).Len() < near) { near = (q - e).Len(); c = q; }
		}
	if (key >= 0) { c = KeyCenter(key); near = (c - e).Len(); }
	if (near > 6.0) return false;
	const Convex4 shape = key >= 0 ? KeyBody(key) : Convex4();
	const Vec4 v = c - e;
	const double vr = v.Dot(s.b.c[BR]), vf = v.Dot(s.b.c[BF]), y0 = std::atan2(vr, vf), p0 = std::atan2(v.Dot(s.b.c[BU]), std::sqrt(vr * vr + vf * vf));
	std::vector<Vec4> hits;
	Vec4 sum;
	for (int i = -10; i <= 10; ++i)
		for (int k = -8; k <= 8; ++k)
		{
			const double y = y0 + i * 5.0 * kDeg, p = ClampT(p0 + k * 5.0 * kDeg, -86.0 * kDeg, 86.0 * kDeg);
			const Vec4 d = (s.b.c[BF] * std::cos(y) + s.b.c[BR] * std::sin(y)) * std::cos(p) + s.b.c[BU] * std::sin(p);
			int so, ce, sp;
			const double wall = col.Ray(*world, e, d, 3.3, go, so, ce, sp);
			double t0 = 0.0, t1 = 2.1;
			if (key >= 0 ? shape.ClipSegment(e, d, t0, t1) && t0 > 1e-6 && t0 <= wall : so >= 0 && world->m.solids[so].station == station) { hits.push_back(d); sum += d; }
		}
	if (hits.empty()) return false;
	sum = sum.Unit();
	double best = -2.0;
	for (size_t i = 0; i < hits.size(); ++i) if (hits[i].Dot(sum) > best) { best = hits[i].Dot(sum); dir = hits[i]; }
	return true;
}

// The body walks by itself the last steps to the place of a station: a continuous motion through the free space with the
// ordinary collisions, also along the hidden axis. Any movement key or the release button gives the control back.
void Sim::StepApproach()
{
	const std::vector<Vec4> go = GateOffsets();
	const Vec4 p0 = s.p;
	s.insertTime += kTick;
	if (!body.sphere) s.pitch *= std::exp(-kTick * 5.0);
	double left = 1.0;
	while (!s.path.empty() && left > 0.0)
	{
		Vec4 d = s.path[0] - s.p;
		if (!body.sphere) d.v[1] = 0.0;
		const double l = d.Len(), rest = l + (s.path.size() > 1 ? (s.path.back() - s.path[0]).Len() : 0.0);
		const double step = MinT(2.2, 0.35 + 3.2 * rest) * kTick * left;
		if (l <= step || l < 1e-5)
		{
			if (body.sphere) s.p = s.path[0];
			else
			{
				Vec4 q = s.p + d;
				int mat = surface;
				if (col.Inside(Vec4(q.v[0], s.p.v[1], q.v[2], q.v[3]), go, 1e-4)) { q.v[1] = s.p.v[1]; if (Drop(q, kStep, go, &mat)) surface = mat; s.p = q; }
				else { bool b; Vec4 n; s.p = Stride(s.p, d, go, true, b, n, mat); Drop(s.p, kStep + 0.02, go, &mat); surface = mat; }
			}
			left -= step > 1e-9 ? l / step : 1.0;
			s.path.erase(s.path.begin());
			continue;
		}
		if (body.sphere) { SweepHit h; col.Sweep(s.p, d * (step / l), go, h); s.p += d * (step / l) * h.t; }
		else
		{
			bool b = false;
			Vec4 n;
			int mat = surface;
			Vec4 q = Stride(s.p, d * (step / l), go, true, b, n, mat);
			Drop(q, kStep + 0.02, go, &mat);
			surface = mat;
			s.eyeLift = ClampT(s.eyeLift - (q.v[1] - s.p.v[1]), -0.45, 0.45);
			s.p = q;
		}
		left = 0.0;
	}
	if (!body.sphere) { s.eyeLift *= std::exp(-kTick * 11.0); s.stride += (s.p - p0).Len(); if (s.stride > 0.68) { s.stride = 0; events.push_back(SimEvent(EvFootstep, surface, 0.6, s.p)); } }
	lastMove = s.p - p0;
	if (s.path.empty())
	{
		const bool fr = s.stationKind == ModeFrame;
		const bool there = Docked(fr ? world->m.frames[s.station].dock : world->m.compasses[s.station].dock, fr ? world->m.frames[s.station].dockRadius : world->m.compasses[s.station].dockRadius);
		s.mode = there ? s.stationKind : (int)ModeNavigation;
		if (!there) s.station = -1;
		s.hold = 0;
		s.insertTime = 0;
		events.push_back(SimEvent(there ? EvGrab : EvRelease, MaxT(0, s.station), 1, s.p));
	}
	else if (s.insertTime > 6.0)
	{
		s.mode = ModeNavigation;
		s.station = -1;
		s.path.clear();
		s.insertTime = 0;
	}
}

void Sim::Interact(const InputFrame& in)
{
	if (s.mode == ModeNavigation)
	{
		if (!in.Pressed(ActInteract)) return;
		if (aim.kind == AimKey)
		{
			s.mode = ModeObject;
			s.station = aim.index;
			s.vel = Vec4();
			events.push_back(SimEvent(EvGrab, aim.index, 0, KeyCenter(aim.index)));
		}
		else if ((aim.kind == AimFrame || aim.kind == AimCompass) && aim.usable)
		{
			const int kind = aim.kind == AimFrame ? ModeFrame : ModeCompass;
			s.station = aim.index;
			s.vel = Vec4();
			s.hold = 0;
			s.insertTime = 0;
			if (aim.docked)
			{
				s.mode = kind;
				events.push_back(SimEvent(EvGrab, aim.index, 1, s.p));
			}
			else
			{
				s.mode = ModeApproach;
				s.stationKind = kind;
				s.path = aimPath;
			}
		}
		return;
	}
	if (s.mode == ModeInsert) return;
	// Walking away is as good as the release button.
	const bool leave = in.Pressed(ActCancel) || in.Pressed(ActMoveFPos) || in.Pressed(ActMoveFNeg) || in.Pressed(ActMoveRPos) || in.Pressed(ActMoveRNeg) || in.Pressed(ActMoveNPos) || in.Pressed(ActMoveNNeg)
		|| (body.sphere && (in.Pressed(ActMoveUPos) || in.Pressed(ActMoveUNeg)));
	if (s.mode == ModeApproach)
	{
		if (leave)
		{
			s.mode = ModeNavigation;
			s.station = -1;
			s.path.clear();
			s.insertTime = 0;
		}
		return;
	}
	if (leave)
	{
		if (s.mode == ModeObject && !KeyPoseFree(s.station, s.keys[s.station].o, KeyCenter(s.station))) s.keys[s.station].o = Mat4();
		events.push_back(SimEvent(EvRelease, s.station, 0, s.p));
		s.mode = ModeNavigation;
		s.station = -1;
		s.insertTime = 0;
		return;
	}
	// A right configuration that rests for a moment is accepted by itself, the button only makes it faster.
	const bool turning = std::fabs(activeObj[0]) + std::fabs(activeObj[1]) + std::fabs(activeObj[2]) + std::fabs(activeObj[3]) + std::fabs(activeObj[4]) + std::fabs(activeObj[5]) > 1e-9;
	const bool good = s.mode == ModeFrame ? FrameAligned(s.station) : (s.mode == ModeCompass ? std::cos(CompassError(s.station)) >= std::cos(world->m.compasses[s.station].tolDeg * kDeg) : (!turning && KeyReady(s.station)));
	s.hold = good ? s.hold + kTick : 0.0;
	const bool rest = good && s.hold >= (s.mode == ModeFrame ? 0.35 : (s.mode == ModeCompass ? 0.6 : 0.7));
	if (!rest && (!in.Pressed(ActInteract) || (s.cooldown > 0.0 && !good))) return;
	s.cooldown = 0.8;
	s.hold = 0;
	if (s.mode == ModeFrame)
	{
		if (FrameAligned(s.station))
		{
			s.frameDone[s.station] = 1;
			events.push_back(SimEvent(EvFrameAligned, s.station, 0, s.p));
			CommitGate(world->m.frames[s.station].gate, false);
			s.mode = ModeNavigation;
			s.station = -1;
		}
		else events.push_back(SimEvent(EvFrameRejected, s.station, FrameResidual(s.station), s.p));
	}
	else if (s.mode == ModeCompass)
	{
		const CompassDef& c = world->m.compasses[s.station];
		const double err = CompassError(s.station);
		if (std::cos(err) >= std::cos(c.tolDeg * kDeg))
		{
			events.push_back(SimEvent(EvCompassAccept, s.station, err, s.p));
			if (++s.compassProgress[s.station] >= (int)c.targets.size())
			{
				CommitGate(c.gate, false);
				s.mode = ModeNavigation;
				s.station = -1;
			}
		}
		else events.push_back(SimEvent(EvCompassReject, s.station, err, s.p));
	}
	else if (s.mode == ModeObject)
	{
		const FitReport r = KeyFit(s.station);
		if (r.fits && r.pathClear)
		{
			s.mode = ModeInsert;
			s.insertTime = 0.0;
		}
		else events.push_back(SimEvent(EvFitRejected, s.station, r.fits ? 1 : 0, KeyCenter(s.station)));
	}
}

void Sim::StepObject(const InputFrame& in)
{
	for (int i = 0; i < 6; ++i) activeObj[i] = 0;
	KeyState& k = s.keys[s.station];
	const double rate = Rate(settings.objectDegS, in);
	const double my = settings.invertY ? -in.mouseY : in.mouseY;
	double a[6];
	a[0] = in.mouseX * settings.objectMouse;
	a[1] = my * settings.objectMouse;
	static const int act[4] = {ActObjZWPos, ActObjXWPos, ActObjYWPos, ActObjXYPos};
	for (int i = 0; i < 4; ++i)
	{
		const double ax = (i == 2 && !(abilities & AbObjectYW)) ? 0.0 : in.Axis(act[i]);
		a[2 + i] = settings.snap && !in.Held(ActFine) ? SnapStep(4 + i, ax, rate) : ax * rate * kTick;
	}
	static const int pi[6] = {AX, AY, AZ, AX, AY, AX}, pj[6] = {AZ, AZ, AW, AW, AW, AY};
	const Vec4 c = KeyCenter(s.station);
	if (in.Held(ActStraighten) || !KeyPoseFree(s.station, k.o, c))
	{
		// Back to the pose in which the key was found, always by the plane that brings it nearest. Where every such turn is
		// blocked the key passes through the obstacle; it never rests inside of it.
		for (int i = 0; i < 6; ++i) a[i] = 0.0;
		double gain[6], turn[6];
		int order[6] = {0, 1, 2, 3, 4, 5};
		for (int i = 0; i < 6; ++i)
		{
			const double p = k.o.c[pi[i]].v[pi[i]] + k.o.c[pj[i]].v[pj[i]], q = k.o.c[pj[i]].v[pi[i]] - k.o.c[pi[i]].v[pj[i]];
			turn[i] = std::atan2(q, p) / kDeg;
			gain[i] = std::sqrt(p * p + q * q) - p;
		}
		std::sort(order, order + 6, [&](int x, int y) { return gain[x] > gain[y]; });
		if (gain[order[0]] < 1e-9) { if (KeyPoseFree(s.station, Mat4(), c)) k.o = Mat4(); return; }
		const double most = Rate(130.0, in) * kTick;
		for (int i = 0; i < 12; ++i)
		{
			if (gain[order[i % 6]] < 1e-9) { if (i < 6) i = 5; continue; }
			const double t = ClampT(turn[order[i % 6]], -most, most);
			Mat4 o = k.o;
			RotateRows(o, pi[order[i % 6]], pj[order[i % 6]], t * kDeg);
			Orthonormalize(o);
			if (i < 6 && !KeyPoseFree(s.station, o, c)) continue;
			k.o = o;
			activeObj[order[i % 6]] = t;
			break;
		}
		return;
	}
	for (int i = 0; i < 6; ++i)
	{
		if (a[i] == 0.0) continue;
		// Subdivide so that a contact stops the angle in front of the obstacle.
		const int n = MaxT(1, (int)std::ceil(std::fabs(a[i]) / 1.0));
		for (int q = 0; q < n; ++q)
		{
			Mat4 o = k.o;
			RotateRows(o, pi[i], pj[i], a[i] / n * kDeg);
			Orthonormalize(o);
			if (!KeyPoseFree(s.station, o, c)) break;
			k.o = o;
			activeObj[i] += a[i] / n;
		}
	}
	for (int i = 0; i < 6; ++i) if (a[i] != 0.0) return;
	// A key that is released within four degrees of a fitting pose settles into it: the clearance of the socket is a few
	// millimetres, no hand meets it with a slider.
	const std::vector<Mat4>& fit = KeyPoses(s.station);
	int best = -1;
	double miss = 1e30;
	for (size_t i = 0; i < fit.size(); ++i)
	{
		double f = 0;
		for (int j = 0; j < 4; ++j) f += (fit[i].c[j] - k.o.c[j]).Len2();
		if (f < miss) { miss = f; best = (int)i; }
	}
	if (best < 0 || miss > 2.0 * Pow2(4.0 * kDeg) || miss < 1e-24) return;
	const double q = miss < 1e-6 ? 1.0 : 1.0 - std::exp(-kTick * 7.0);
	Mat4 o;
	for (int j = 0; j < 4; ++j) o.c[j] = k.o.c[j] + (fit[best].c[j] - k.o.c[j]) * q;
	Orthonormalize(o);
	if (KeyPoseFree(s.station, o, c)) k.o = q >= 1.0 ? fit[best] : o;
}

// Every way to lay the axes of the key along the axes of its socket that goes in.
const std::vector<Mat4>& Sim::KeyPoses(int k) const
{
	if (posesFor == k) return poses;
	posesFor = k;
	poses.clear();
	const KeyDef& d = world->m.keys[k];
	int p[4] = {0, 1, 2, 3};
	do
	{
		bool ok = true;
		for (int i = 0; i < 4 && ok; ++i) ok = d.half.v[p[i]] <= d.socketHalf[i] - d.clearance + 1e-9;
		for (int sg = 0; ok && sg < 16; ++sg)
		{
			Mat4 o;
			for (int i = 0; i < 4; ++i) o.c[p[i]] = d.normal[i] * ((sg >> i & 1) ? -1.0 : 1.0);
			if (o.Det() < 0.0) continue;
			const FitReport f = KeyFit(k, o);
			if (f.fits && f.pathClear) poses.push_back(o);
		}
	} while (std::next_permutation(p, p + 4));
	return poses;
}

void Sim::StepInsert()
{
	KeyState& k = s.keys[s.station];
	s.insertTime += kTick;
	k.slide = MinT(1.0, s.insertTime / 1.7);
	if (k.slide >= 1.0)
	{
		// One transaction: pose, gate bit and mode change together.
		k.inserted = true;
		events.push_back(SimEvent(EvSocketAccept, s.station, 0, world->m.keys[s.station].socket));
		CommitGate(world->m.keys[s.station].gate, false);
		s.mode = ModeNavigation;
		s.station = -1;
	}
}

int Sim::GroupAt(const Vec4& p) const
{
	const Vec4 c = body.sphere ? p : p + Vec4(0, 0.89, 0, 0);
	int edge = -1;
	for (size_t i = 0; i < world->freeGeo.size(); ++i)
	{
		if (!world->freeGeo[i].box.Contains(c) || !world->freeGeo[i].Contains(c)) continue;
		const int g = world->m.freeCells[i].group;
		if (world->m.groups[g].a.empty()) return g;
		edge = g;
	}
	return edge;
}

void Sim::UpdateProgress()
{
	const int g = GroupAt(s.p);
	if (g >= 0 && !s.discovered[g])
	{
		s.discovered[g] = 1;
		events.push_back(SimEvent(EvDiscover, g, 0, s.p));
	}
	if (s.mode == ModeNavigation && (body.sphere || s.grounded))
		for (size_t i = 0; i < world->m.checkpoints.size(); ++i)
		{
			if ((int)i <= s.checkpoint) continue;
			Vec4 d = s.p - world->m.checkpoints[i].p;
			if (!body.sphere) { if (std::fabs(d.v[1]) > 0.6) continue; d.v[1] = 0; }
			if (d.Len() > world->m.checkpoints[i].radius) continue;
			s.checkpoint = (int)i;
			s.checkpointP = s.p;
			s.checkpointB = s.b;
			saved.keys = s.keys;
			saved.gateBits = s.gateBits;
			saved.frameDone = s.frameDone;
			saved.discovered = s.discovered;
			saved.compassProgress = s.compassProgress;
			events.push_back(SimEvent(EvCheckpoint, (int)i, 0, s.p));
		}
	const double side = world->m.exit.plane.Dist(s.p);
	if (!s.finished && exitSide < 0.0 && side >= 0.0 && (s.p - world->m.exit.center).Len() < 4.0)
	{
		s.finished = true;
		events.push_back(SimEvent(EvLevelExit, 0, 0, s.p));
	}
	exitSide = side;
}

bool Sim::CommitHere()
{
	if (s.finished || s.mode != ModeNavigation || (!body.sphere && !s.grounded)) return false;
	const std::vector<Vec4> go = GateOffsets();
	if (!col.Inside(s.p, go, 1e-4)) return false;
	for (size_t i = 0; i < s.gateBits.size(); ++i) if (s.gateBits[i] && s.gateOpen[i] < 1.0) return false;
	s.checkpointP = s.p;
	s.checkpointB = s.b;
	saved.keys = s.keys;
	saved.gateBits = s.gateBits;
	saved.frameDone = s.frameDone;
	saved.discovered = s.discovered;
	saved.compassProgress = s.compassProgress;
	return true;
}

void Sim::RestoreCheckpoint()
{
	s.mode = ModeNavigation;
	s.station = -1;
	s.p = s.checkpointP;
	s.b = s.checkpointB;
	s.pitch = 0;
	s.vel = Vec4();
	s.vy = 0;
	s.grounded = !body.sphere;
	s.eyeLift = 0;
	s.stride = 0;
	s.cooldown = 0;
	s.resetHold = 0;
	s.insertTime = 0;
	s.hold = 0;
	s.path.clear();
	s.keys = saved.keys;
	for (size_t i = 0; i < s.keys.size(); ++i) s.keys[i].slide = s.keys[i].inserted ? 1.0 : 0.0;
	s.gateBits = saved.gateBits;
	for (size_t i = 0; i < s.gateBits.size(); ++i) s.gateOpen[i] = s.gateBits[i] ? 1.0 : 0.0;
	s.frameDone = saved.frameDone;
	s.discovered = saved.discovered;
	s.compassProgress = saved.compassProgress;
	for (int i = 0; i < 12; ++i) snapLeft[i] = 0;
	lastMove = lastWish = Vec4();
	exitSide = world->m.exit.plane.Dist(s.p);
	UpdateAim();
}

void Sim::Step(const InputFrame& in)
{
	events.clear();
	if (!world || s.finished) return;
	++s.tick;
	lastMove = lastWish = Vec4();
	for (int i = 0; i < 6; ++i) activeTurn[i] = activeObj[i] = 0;
	s.cooldown = MaxT(0.0, s.cooldown - kTick);
	contactQuiet = MaxT(0.0, contactQuiet - kTick);
	if (in.Held(ActReset) && s.mode != ModeInsert)
	{
		s.resetHold += kTick;
		if (s.resetHold >= 1.0)
		{
			RestoreCheckpoint();
			events.push_back(SimEvent(EvReset, s.checkpoint, 0, s.p));
			return;
		}
	}
	else s.resetHold = 0.0;

	const Mat4 b0 = s.b;
	switch (s.mode)
	{
	case ModeNavigation:
		Turn(in, true);
		{
			// a gate that moves or a chapter that was changed after the save may press into the body
			const std::vector<Vec4> go = GateOffsets();
			if (!col.Inside(s.p, go, 1.5e-7)) col.Free(s.p, go, 0.25);
		}
		if (body.sphere) MoveFree(in); else MoveGravity(in);
		break;
	case ModeFrame:
	case ModeCompass:
		Turn(in, false);
		// at the beginning the view rises from the console to the horizon, where the light stands
		if (!body.sphere && s.insertTime < 0.9)
		{
			s.insertTime += kTick;
			if (std::fabs(in.mouseY) > 1.0) s.insertTime = 1.0;
			else s.pitch *= std::exp(-kTick * 5.0);
		}
		break;
	case ModeObject: StepObject(in); break;
	case ModeInsert: StepInsert(); break;
	case ModeApproach: Turn(in, false); StepApproach(); break;
	default: break;
	}
	for (size_t i = 0; i < s.gateBits.size(); ++i)
		if (s.gateBits[i] && s.gateOpen[i] < 1.0)
		{
			s.gateOpen[i] = MinT(1.0, s.gateOpen[i] + kTick / MaxT(0.05, world->m.gates[i].seconds));
			if (s.gateOpen[i] >= 1.0) events.push_back(SimEvent(EvGateOpened, (int)i, 0, world->solidGeo[world->m.gates[i].body].box.Center()));
		}
	UpdateAim();
	if (s.mode != ModeInsert) Interact(in);
	UpdateProgress();

	// Start / stop of real hidden motion, never raw key state.
	const double along = std::fabs(lastMove.Dot(b0.c[BN]));
	if (s.mode == ModeNavigation && (in.Held(ActMoveNPos) != in.Held(ActMoveNNeg)) && (abilities & AbMoveN) && along > 0.15 * kTick)
	{
		if (!shifting) { shifting = true; events.push_back(SimEvent(EvShiftStart, 0, 0, s.p)); }
		shiftQuiet = 0.12;
	}
	else if (shifting && (shiftQuiet -= kTick) <= 0.0) { shifting = false; events.push_back(SimEvent(EvShiftStop, 0, 0, s.p)); }
	double turn = 0.0;
	for (int i = 2; i < 6; ++i) turn += std::fabs(activeTurn[i]) + std::fabs(activeObj[i]);
	if (turn > 1e-6)
	{
		if (!rotating) { rotating = true; events.push_back(SimEvent(EvRotateStart, s.mode == ModeObject ? 1 : 0, 0, s.p)); }
		rotateQuiet = 0.15;
	}
	else if (rotating && (rotateQuiet -= kTick) <= 0.0) { rotating = false; events.push_back(SimEvent(EvRotateStop, 0, 0, s.p)); }
}

uint64_t Sim::Hash() const
{
	uint64_t h = HashBytes(&s.tick, sizeof(s.tick));
	h = HashBytes(&s.mode, sizeof(s.mode), h);
	h = HashBytes(s.p.v, sizeof(s.p.v), h);
	for (int i = 0; i < 4; ++i) h = HashBytes(s.b.c[i].v, sizeof(s.b.c[i].v), h);
	h = HashBytes(&s.pitch, sizeof(s.pitch), h);
	h = HashBytes(s.vel.v, sizeof(s.vel.v), h);
	for (size_t i = 0; i < s.keys.size(); ++i)
	{
		for (int k = 0; k < 4; ++k) h = HashBytes(s.keys[i].o.c[k].v, sizeof(double) * 4, h);
		h = HashBytes(&s.keys[i].slide, sizeof(double), h);
	}
	if (!s.gateBits.empty()) h = HashBytes(s.gateBits.data(), s.gateBits.size(), h);
	if (!s.frameDone.empty()) h = HashBytes(s.frameDone.data(), s.frameDone.size(), h);
	if (!s.compassProgress.empty()) h = HashBytes(s.compassProgress.data(), s.compassProgress.size() * sizeof(int), h);
	return h;
}

} // namespace to4
