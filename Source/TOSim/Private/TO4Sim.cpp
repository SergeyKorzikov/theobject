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
		"slow", "fine", "interact", "cancel", "reset"};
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

Sim::Sim() : world(nullptr), abilities(0), surface(0), shifting(false), rotating(false), shiftQuiet(0), rotateQuiet(0), contactQuiet(0), exitSide(-1)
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
	for (int k = 0; k < 4; ++k)
	{
		if (!(abilities & need[k])) continue;
		if (k >= 2 && !body.sphere) continue;
		const double ax = in.Axis(pos[k]);
		const double a = settings.snap && !in.Held(ActFine) ? SnapStep(k, ax, rate) : ax * rate * kTick;
		if (a == 0.0) continue;
		RotateColumns(s.b, ci[k], cj[k], a * kDeg);
		activeTurn[2 + k] = a;
	}
	if (body.sphere) Orthonormalize(s.b); else OrthonormalizeGravity(s.b);
}

Vec4 Sim::Slide(const Vec4& from, const Vec4& disp, const std::vector<Vec4>& go, bool& blocked, Vec4& normal, bool flat) const
{
	Vec4 p = from, d = disp;
	blocked = false;
	Vec4 planes[4];
	int np = 0;
	for (int it = 0; it < 5 && d.Len2() > 1e-18; ++it)
	{
		SweepHit h;
		col.Sweep(p, d, go, h);
		if (!h.hit) { p += d; break; }
		blocked = true;
		Vec4 n = h.n;
		if (n.Len2() < 0.5) break;
		if (it == 0) normal = n;
		const bool floorLike = n.v[1] < -kFloorNormal;
		if (flat && !floorLike)
		{
			// steep faces act as walls in gravity chapters
			n.v[1] = 0.0;
			if (n.Len() < 0.05) break;
			n = n.Unit();
		}
		const double into = h.n.Dot(d);
		double t = h.t;
		if (!floorLike && into > 1e-12) t = MaxT(0.0, t - kSkin / into);
		p += d * t;
		d = d * (1.0 - t);
		if (np < 4) planes[np++] = n;
		// Remove every active plane component (Gram-Schmidt over the planes that are still violated).
		Vec4 q = d;
		for (int pass = 0; pass < 3; ++pass)
			for (int k = 0; k < np; ++k)
			{
				const double c = q.Dot(planes[k]);
				if (c > 0.0) q -= planes[k] * (c + 1e-12);
			}
		bool bad = false;
		for (int k = 0; k < np; ++k) bad |= q.Dot(planes[k]) > 1e-9;
		if (bad || q.Dot(disp) <= 0.0) break;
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
	Vec4 p = Slide(s.p, d, go, blocked, n, true);
	const double want2 = d.Len();
	if (s.grounded && blocked && want2 > 1e-9 && n.v[1] > -kFloorNormal)
	{
		// Try the same motion 0.20 m higher, every segment is swept.
		SweepHit up;
		const Vec4 lift(0, kStep + 1e-4, 0, 0);
		col.Sweep(s.p, lift, go, up);
		Vec4 q = s.p + lift * up.t;
		bool b2 = false;
		Vec4 n2;
		q = Slide(q, d, go, b2, n2, true);
		int mat = surface;
		const double flatGain = (q - s.p).Dot(d) - (p - s.p).Dot(d);
		if (Drop(q, kStep + 0.03, go, &mat) && q.v[1] - s.p.v[1] <= kStep + 1e-3 && flatGain > 1e-7 * want2)
		{
			p = q;
			blocked = b2;
			n = n2;
		}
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
		const double len = in.Held(ActSlow) ? 0.62 : 0.74;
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

static double BoxSupport(const Mat4& o, const Vec4& h, const Vec4& a)
{
	double r = 0.0;
	for (int i = 0; i < 4; ++i) r += std::fabs(a.Dot(o.c[i])) * h.v[i];
	return r;
}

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

FitReport Sim::KeyFit(int k) const
{
	const KeyDef& d = world->m.keys[k];
	const Mat4& o = s.keys[k].o;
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
	const double wall = col.Ray(*world, e, d, 2.2, go, so, ce, sp);
	if (abilities & AbObject)
		for (size_t i = 0; i < world->m.keys.size(); ++i)
		{
			if (s.keys[i].inserted) continue;
			double t0 = 0.0, t1 = 2.2;
			const Convex4 k = KeyBody((int)i);
			if (k.ClipSegment(e, d, t0, t1) && t0 > 1e-6 && t0 <= wall + 1e-6)
			{
				aim.kind = AimKey;
				aim.index = (int)i;
				aim.dist = t0;
				aim.docked = true;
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
		else if ((aim.kind == AimFrame || aim.kind == AimCompass) && aim.docked)
		{
			s.mode = aim.kind == AimFrame ? ModeFrame : ModeCompass;
			s.station = aim.index;
			s.vel = Vec4();
			events.push_back(SimEvent(EvGrab, aim.index, 1, s.p));
		}
		return;
	}
	if (s.mode == ModeInsert) return;
	if (in.Pressed(ActCancel))
	{
		events.push_back(SimEvent(EvRelease, s.station, 0, s.p));
		s.mode = ModeNavigation;
		s.station = -1;
		return;
	}
	if (!in.Pressed(ActInteract) || s.cooldown > 0.0) return;
	s.cooldown = 0.8;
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
		if (body.sphere) MoveFree(in); else MoveGravity(in);
		break;
	case ModeFrame:
	case ModeCompass: Turn(in, false); break;
	case ModeObject: StepObject(in); break;
	case ModeInsert: StepInsert(); break;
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
