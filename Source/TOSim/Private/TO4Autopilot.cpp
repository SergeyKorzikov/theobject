// Route player for replays: only produces key bits and mouse pixels, never touches the state.
#include "TO4Sim.h"

namespace to4
{

static void Press(InputFrame& in, int pos, double v, double dead)
{
	if (v > dead) in.held |= 1u << pos;
	else if (v < -dead) in.held |= 1u << (pos + 1);
}

// Keys that bring the basis to the target. Returns true inside the tolerance.
bool Autopilot::AlignBasis(const Sim& sim, const Mat4& target, InputFrame& in, bool needUp, double tolDeg) const
{
	const Mat4& b = sim.s.b;
	Mat4 r;
	for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) r.c[j].v[i] = b.c[i].Dot(target.c[j]);
	struct W { double operator()(const Mat4& m, int i, int j) const { return (m.c[i].v[j] - m.c[j].v[i]) * 0.5; } } w;
	const double yaw = w(r, BR, BF), fn = w(r, BF, BN), rn = w(r, BR, BN), un = w(r, BU, BN), ru = w(r, BR, BU), uf = w(r, BU, BF);
	const bool free4 = sim.Free4();
	const double tol = std::sin(tolDeg * kDeg);
	const double e = std::fabs(yaw) + std::fabs(fn) + std::fabs(rn) + (free4 ? std::fabs(un) + std::fabs(ru) + std::fabs(uf) : 0.0);
	const double t0 = r.c[0].v[0] + r.c[1].v[1] + r.c[2].v[2] + r.c[3].v[3];
	(void)needUp;
	if (e < tol && t0 > 3.0) return true;
	const double px = 1.0 / (sim.settings.mouseSensitivity * kDeg);
	if (!free4 && !(sim.abilities & AbRotateRn))
	{
		// Only yaw and one hidden plane are available: yaw, rotate, yaw.
		const double xr = r.c[BN].v[BR], xf = r.c[BN].v[BF], xn = r.c[BN].v[BN], tilt = std::sqrt(xr * xr + xf * xf);
		if (tilt > std::sin(0.35 * kDeg) || xn < 0.0)
		{
			const double sg = xf < 0.0 ? -1.0 : 1.0;
			const double miss = std::atan2(xr * sg, MaxT(1e-9, xf * sg));
			if (std::fabs(miss) > 0.02 && tilt > 1e-3) in.mouseX = ClampT(miss * 0.35 * px, -40.0, 40.0);
			if (std::fabs(miss) < 0.04 || tilt < 1e-3)
			{
				if (tilt < 0.09 && xn > 0.0) in.held |= 1u << ActFine;
				// n' = -f sin + n cos for a positive turn
				Press(in, ActRotFnPos, -xf, 0.0);
			}
			return false;
		}
		in.mouseX = ClampT(-std::atan2(r.c[BR].v[BF], r.c[BR].v[BR]) * 0.35 * px, -40.0, 40.0);
		return std::fabs(in.mouseX) < 0.35 * px * tol;
	}
	const double big = MaxT(MaxT(std::fabs(fn), std::fabs(rn)), free4 ? MaxT(std::fabs(un), std::fabs(ru)) : 0.0);
	if (e < 0.3 && t0 < 1.0)
	{
		// antipodal pose: any turn leaves it
		in.held |= 1u << ActRotFnPos;
		return false;
	}
	if (big < 0.09) in.held |= 1u << ActFine;
	const double dead = 0.0035;
	Press(in, ActRotFnPos, fn, dead);
	Press(in, ActRotRnPos, rn, dead);
	if (free4) { Press(in, ActRotUnPos, un, dead); Press(in, ActRotRuPos, ru, dead); }
	in.mouseX = ClampT(-yaw * 0.35 * px, -40.0, 40.0);
	if (free4) in.mouseY = ClampT(-uf * 0.35 * px, -40.0, 40.0);
	return false;
}

void Autopilot::AimAt(const Sim& sim, const Vec4& point, InputFrame& in, double& err) const
{
	const Vec4 d = point - sim.Eye();
	const double r = d.Dot(sim.s.b.c[BR]), f = d.Dot(sim.s.b.c[BF]), u = d.Dot(sim.s.b.c[BU]);
	const double px = 1.0 / (sim.settings.mouseSensitivity * kDeg);
	const double yaw = std::atan2(r, f);
	if (sim.Free4())
	{
		const double pt = std::atan2(u, std::sqrt(r * r + f * f));
		err = std::fabs(yaw) + std::fabs(pt);
		in.mouseX = ClampT(yaw * 0.3 * px, -40.0, 40.0);
		in.mouseY = ClampT(pt * 0.3 * px, -40.0, 40.0);
		return;
	}
	const double want = std::atan2(u, std::sqrt(r * r + f * f));
	err = std::fabs(yaw) + std::fabs(want - sim.s.pitch);
	in.mouseX = ClampT(yaw * 0.3 * px, -40.0, 40.0);
	in.mouseY = ClampT((want - sim.s.pitch) * 0.3 * px, -40.0, 40.0);
}

InputFrame Autopilot::Next(const Sim& sim)
{
	InputFrame in;
	if (done || failed) return in;
	if (index >= world.m.route.size()) { done = true; return in; }
	const RouteStep& st = world.m.route[index];
	timer += kTick;
	bool next = false;
	if (st.op == "go" || st.op == "exit")
	{
		Vec4 d;
		double tol = 0.12;
		if (st.op == "exit")
		{
			if (sim.s.finished) { done = true; return in; }
			d = world.m.exit.center + world.m.exit.plane.a * 2.0 - sim.s.p;
		}
		else
		{
			d = st.p - sim.s.p;
			if (!st.num.empty()) tol = st.num[0];
		}
		if (!sim.Free4()) d.v[1] = 0.0;
		if (st.op == "go" && d.Len() <= tol && sim.s.vel.Len() < 1.5) next = true;
		else
		{
			const Mat4& b = sim.s.b;
			const int act[4] = {ActMoveRPos, ActMoveUPos, ActMoveFPos, ActMoveNPos};
			const bool slow = d.Len() < 0.45;
			if (slow) in.held |= 1u << ActSlow;
			// All axes at the same speed can press exactly into a face; then the longest one goes alone for a moment.
			int alone = -1;
			if (stuck > 0.3) single = 1.2;
			if (single > 0.0)
			{
				single -= kTick;
				for (int i = 0; i < 4; ++i) if ((i != 1 || sim.Free4()) && (alone < 0 || std::fabs(d.Dot(b.c[i])) > std::fabs(d.Dot(b.c[alone])))) alone = i;
			}
			for (int i = 0; i < 4; ++i)
			{
				if (i == 1 && !sim.Free4()) continue;
				if (alone >= 0 && i != alone) continue;
				const double a = d.Dot(b.c[i]), v = sim.s.vel.Dot(b.c[i]);
				const double brake = v * std::fabs(v) / 20.0;
				if (std::fabs(a) > MinT(0.04, tol * 0.4)) Press(in, act[i], a - brake, 0.012);
			}
		}
		if ((sim.s.p - lastP).Len() < 1e-4) stuck += kTick; else stuck = 0;
		lastP = sim.s.p;
		if (stuck > 2.5) { failed = true; reason = "stuck at step"; }
		if (timer > 240) { failed = true; reason = "timeout"; }
	}
	else if (st.op == "turn")
	{
		// num: pair code (0 yaw 1 fn 2 rn 3 un 4 ru 5 pitch), degrees
		if (phase == 0) { phase = 1; lastP = Vec4(); stuck = 0; }
		const int code = st.num.empty() ? 1 : (int)st.num[0];
		const double deg = st.num.size() > 1 ? st.num[1] : 0.0;
		static const int slot[6] = {0, 2, 3, 4, 5, 1};
		stuck += sim.activeTurn[slot[ClampT(code, 0, 5)]];
		if (phase == 1) { stuck = 0; phase = 2; }
		const double left = deg - stuck;
		if (std::fabs(left) < 0.35) next = true;
		else if (code == 0 || code == 5)
		{
			const double px = ClampT(left * 0.3, -5.0, 5.0) / sim.settings.mouseSensitivity;
			if (code == 0) in.mouseX = -px; else in.mouseY = -px;
		}
		else
		{
			static const int act[6] = {0, ActRotFnPos, ActRotRnPos, ActRotUnPos, ActRotRuPos, 0};
			if (std::fabs(left) < 3.0) in.held |= 1u << ActFine;
			Press(in, act[code], left, 0.0);
		}
		if (timer > 30) { failed = true; reason = "turn timeout"; }
	}
	else if (st.op == "basis")
	{
		// restore the identity basis (yaw free) by ordinary controls
		Mat4 t;
		if (AlignBasis(sim, t, in, true, 0.9)) next = true;
		if (timer > 40) { failed = true; reason = "basis timeout"; }
	}
	else if (st.op == "frame" || st.op == "compass")
	{
		int idx = -1;
		const bool fr = st.op == "frame";
		if (fr) { for (size_t i = 0; i < world.m.frames.size(); ++i) if (world.m.frames[i].id == st.arg) idx = (int)i; }
		else { for (size_t i = 0; i < world.m.compasses.size(); ++i) if (world.m.compasses[i].id == st.arg) idx = (int)i; }
		if (idx < 0) { failed = true; reason = "unknown station"; return in; }
		const bool solved = fr ? sim.s.frameDone[idx] != 0 : sim.s.compassProgress[idx] >= (int)world.m.compasses[idx].targets.size();
		const int gate = fr ? world.m.frames[idx].gate : world.m.compasses[idx].gate;
		if (solved) { if (sim.s.gateOpen[gate] >= 1.0) next = true; }
		else if (sim.s.mode == ModeNavigation)
		{
			// look at the console: centre of the station body closest to the view line
			Vec4 target;
			double best = 1e30;
			for (size_t i = 0; i < world.m.solids.size(); ++i)
			{
				if (world.m.solids[i].station != st.arg) continue;
				Vec4 c = world.solidGeo[i].box.Center();
				if (!sim.Free4()) c.v[1] = world.solidGeo[i].box.hi.v[1] - 0.12;
				const double q = (c - sim.Eye()).Len();
				if (q < best) { best = q; target = c; }
			}
			double err = 1;
			AimAt(sim, target, in, err);
			const int want = fr ? AimFrame : AimCompass;
			if (sim.aim.kind == want && sim.aim.index == idx && sim.aim.docked && sim.s.cooldown <= 0.0 && (phase++ % 8) == 0) in.pressed |= 1u << ActInteract;
			if (timer > 25) { failed = true; reason = "station not reachable, docked=" + std::string(sim.aim.docked ? "1" : "0"); }
		}
		else if (fr)
		{
			const FrameDef& f = world.m.frames[idx];
			if (AlignBasis(sim, f.target, in, f.upTolDeg > 0, 1.2) && sim.s.cooldown <= 0.0) in.pressed |= 1u << ActInteract;
			if (timer > 60) { failed = true; reason = "frame not aligned"; }
		}
		else
		{
			const CompassDef& c = world.m.compasses[idx];
			Vec4 d = c.targets[MinT(sim.s.compassProgress[idx], (int)c.targets.size() - 1)] - c.center;
			if (!sim.Free4()) d.v[1] = 0.0;
			d = d.Unit();
			const Mat4& b = sim.s.b;
			const double r = d.Dot(b.c[BR]), n = d.Dot(b.c[BN]), u = d.Dot(b.c[BU]), fw = d.Dot(b.c[BF]);
			if (sim.CompassError(idx) < 1.5 * kDeg) { if (sim.s.cooldown <= 0.0) in.pressed |= 1u << ActInteract; }
			else
			{
				const double px = 1.0 / (sim.settings.mouseSensitivity * kDeg);
				const double yaw = std::atan2(r, MaxT(0.05, std::fabs(fw)) * (fw < 0 ? -1 : 1));
				in.mouseX = ClampT(yaw * 0.3 * px, -40.0, 40.0);
				if (sim.Free4()) in.mouseY = ClampT(u * 0.3 * px, -40.0, 40.0);
				if (std::fabs(n) < 0.09) in.held |= 1u << ActFine;
				Press(in, ActRotFnPos, n, 0.006);
			}
			if (timer > 80) { failed = true; reason = "compass not aligned"; }
		}
	}
	else if (st.op == "key")
	{
		int idx = -1;
		for (size_t i = 0; i < world.m.keys.size(); ++i) if (world.m.keys[i].id == st.arg) idx = (int)i;
		if (idx < 0) { failed = true; reason = "unknown key"; return in; }
		if (sim.s.keys[idx].inserted) { if (sim.s.gateOpen[world.m.keys[idx].gate] >= 1.0) next = true; }
		else if (sim.s.mode == ModeNavigation)
		{
			double err = 1;
			AimAt(sim, sim.KeyCenter(idx), in, err);
			if (sim.aim.kind == AimKey && sim.aim.index == idx && (phase++ % 8) == 0) in.pressed |= 1u << ActInteract;
			if (timer > 25) { failed = true; reason = "key not reachable"; }
		}
		else if (sim.s.mode == ModeObject)
		{
			// witness: world plane rotations, num = (i, j, deg) triples
			Mat4 t;
			for (size_t i = 0; i + 2 < st.num.size(); i += 3) RotateRows(t, (int)st.num[i], (int)st.num[i + 1], st.num[i + 2] * kDeg);
			const Mat4& o = sim.s.keys[idx].o;
			double r[4][4];
			for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) { r[i][j] = 0; for (int k = 0; k < 4; ++k) r[i][j] += t.c[k].v[i] * o.c[k].v[j]; }
			const double tr = r[0][0] + r[1][1] + r[2][2] + r[3][3];
			double e[6];
			static const int pi[6] = {AX, AY, AZ, AX, AY, AX}, pj[6] = {AZ, AZ, AW, AW, AW, AY};
			double sum = 0;
			for (int i = 0; i < 6; ++i)
			{
				e[i] = (r[pj[i]][pi[i]] - r[pi[i]][pj[i]]) * 0.5;
				sum += std::fabs(e[i]);
			}
			if (sum < 0.012 && tr > 3.5) { if (sim.s.cooldown <= 0.0) in.pressed |= 1u << ActInteract; }
			else
			{
				if (sum < 1e-3) e[2] = 0.5; // leave an antipodal pose
				const double px = 1.0 / (sim.settings.objectMouse * kDeg);
				in.mouseX = ClampT(e[0] * 0.3 * px, -25.0, 25.0);
				in.mouseY = ClampT(e[1] * 0.3 * px, -25.0, 25.0);
				const double big = MaxT(MaxT(std::fabs(e[2]), std::fabs(e[3])), MaxT(std::fabs(e[4]), std::fabs(e[5])));
				if (big < 0.08 && tr > 3.5) in.held |= 1u << ActFine;
				Press(in, ActObjZWPos, e[2], 0.0035);
				Press(in, ActObjXWPos, e[3], 0.0035);
				Press(in, ActObjYWPos, e[4], 0.0035);
				Press(in, ActObjXYPos, e[5], 0.0035);
			}
			if (timer > 80) { failed = true; reason = "key pose"; }
		}
		if (timer > 120) { failed = true; reason = "key timeout"; }
	}
	else if (st.op == "wait")
	{
		if (timer > (st.num.empty() ? 1.0 : st.num[0])) next = true;
	}
	else next = true;
	if (next) { ++index; timer = 0; stuck = single = 0; phase = 0; lastP = Vec4(1e9, 0, 0, 0); in = InputFrame(); }
	return in;
}

} // namespace to4
