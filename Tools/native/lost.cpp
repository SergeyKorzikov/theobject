// Proof that nobody can get stuck: a confused player reaches the exit of every chapter with the help of the interface alone.
#include "lost.h"
#include "tool.h"

#include <chrono>
#include <cstdio>
#include <thread>

using namespace to4;

InputFrame LostPlayer::Wander(const Sim& sim)
{
	if (left-- <= 0)
	{
		left = 15 + (int)(Rnd() * 110);
		held = 0;
		turnX = Rnd() < 0.55 ? (Rnd() - 0.5) * 24.0 : 0.0;
		turnY = Rnd() < 0.35 ? (Rnd() - 0.5) * 9.0 : 0.0;
		const bool station = sim.s.mode == ModeFrame || sim.s.mode == ModeCompass || sim.s.mode == ModeObject;
		if (!station || Rnd() < 0.05)
		{
			const double a = Rnd();
			if (a < 0.62) held |= 1u << ActMoveFPos;
			else if (a < 0.70) held |= 1u << ActMoveFNeg;
			if (Rnd() < 0.22) held |= 1u << (Rnd() < 0.5 ? ActMoveRPos : ActMoveRNeg);
			if (Rnd() < 0.40) held |= 1u << (Rnd() < 0.5 ? ActMoveNPos : ActMoveNNeg);
			if (sim.Free4() && Rnd() < 0.3) held |= 1u << (Rnd() < 0.5 ? ActMoveUPos : ActMoveUNeg);
		}
		for (int k = 0; k < 4; ++k) if (Rnd() < (station ? 0.35 : 0.14)) held |= 1u << ((sim.s.mode == ModeObject ? ActObjZWPos : ActRotFnPos) + 2 * k + (Rnd() < 0.5 ? 0 : 1));
		if (Rnd() < 0.03) held |= 1u << ActStraighten;
	}
	InputFrame in;
	in.held = held;
	in.mouseX = turnX;
	in.mouseY = turnY;
	if (Rnd() < 0.012) in.pressed |= 1u << ActInteract;
	if (Rnd() < 0.002) in.pressed |= 1u << ActCancel;
	return in;
}

InputFrame LostPlayer::Follow(const Sim& sim, const Guide& now)
{
	// a hand needs a fifth of a second to answer to a new picture
	if (react-- <= 0) { react = 6 + (int)(Rnd() * 8); seen = now; noise = (Rnd() - 0.5) * 2.0; }
	const Guide& g = seen;
	InputFrame in;
	const Mat4& b = sim.s.b;
	const double px = 1.0 / (sim.settings.mouseSensitivity * kDeg);
	bool faced = true;
	double off = 0;
	if (g.look && sim.s.mode != ModeObject)
	{
		const double r = g.dir.Dot(b.c[BR]), f = g.dir.Dot(b.c[BF]);
		off = std::atan2(r, f);
		faced = std::fabs(off) < 12.0 * kDeg;
		// quick turn, slower near the goal
		in.mouseX = ClampT(off * 0.10, -3.0 * kDeg, 3.0 * kDeg) * px + noise;
		if (sim.Free4())
		{
			const double u = std::asin(ClampT(g.dir.Dot(b.c[BU]), -1.0, 1.0));
			faced = faced && std::fabs(u) < 14.0 * kDeg;
			in.mouseY = ClampT(u * 0.10, -3.0 * kDeg, 3.0 * kDeg) * px;
		}
		else if (g.kind == Guide::Walk && !g.go)
		{
			const double pitch = std::asin(ClampT(g.dir.v[1], -1.0, 1.0));
			in.mouseY = ClampT((pitch - sim.s.pitch) * 0.10, -3.0 * kDeg, 3.0 * kDeg) * px;
		}
	}
	bool level = false;
	for (int i = 0; i < g.cues; ++i)
	{
		if (!g.cue[i].on) continue;
		if (g.cue[i].action == ActStraighten) { in.held |= 1u << ActStraighten; level = true; continue; }
		in.held |= 1u << (g.cue[i].action + (g.cue[i].amount > 0.0 ? 0 : 1));
	}
	if (g.mouse == 1) in.mouseX = ClampT(g.mouseAmount * 0.10, -3.0, 3.0) / sim.settings.objectMouse;
	if (g.mouse == 2) in.mouseY = ClampT(g.mouseAmount * 0.10, -3.0, 3.0) / sim.settings.objectMouse;
	if (g.kind == Guide::Walk && g.walk && faced && !level) in.held |= 1u << ActMoveFPos;
	if (sim.Free4() && sim.s.mode == ModeNavigation) in.held &= ~((1u << ActRotFnPos) | (1u << ActRotFnNeg));
	if (click > 0) --click;
	if (g.click && click == 0 && sim.s.mode == ModeNavigation) { in.pressed |= 1u << ActInteract; click = 40; }
	return in;
}

namespace
{

struct Trial { bool ok; double seconds, guided; Vec4 p; int mode; std::string note; };

Trial Play(const World& w, uint32_t seed, double minutes, bool confused, double trace = 1e9)
{
	Trial r;
	r.ok = false;
	r.guided = 0;
	Sim sim;
	sim.Enter(&w, AbilityMask(w.m.abilities));
	Mentor m;
	m.Reset(&w);
	LostPlayer who(seed);
	const int total = (int)(minutes * 3600);
	int phase = confused ? 60 * 25 : 0;       // positive: ticks of confusion left, negative: ticks with help
	int t = 0;
	Guide g;
	for (; t < total && !sim.s.finished; ++t)
	{
		InputFrame in;
		if (phase > 0) { in = who.Wander(sim); if (--phase == 0) phase = -(60 * 20 + (int)(who.Rnd() * 60 * 50)); }
		else
		{
			m.Update(sim, g);
			in = who.Follow(sim, g);
			r.guided += kTick;
			if (confused && ++phase == 0) phase = 60 * 4 + (int)(who.Rnd() * 60 * 12);
		}
		sim.Step(in);
		if (t * kTick > trace && t % 60 == 0 && t * kTick < trace + 8 && sim.s.mode == ModeObject)
		{
			const FitReport f = sim.KeyFit(sim.s.station);
			const std::vector<Mat4>& q = sim.KeyPoses(sim.s.station);
			double miss = 1e9;
			for (size_t i = 0; i < q.size(); ++i) { double d = 0; for (int j = 0; j < 4; ++j) d += (q[i].c[j] - sim.s.keys[sim.s.station].o.c[j]).Len2(); miss = MinT(miss, d); }
			std::printf("   key fits %d path %d poses %d nearest %.3f ready %d; mouse %.3f %.3f guide mouse %d %.3f closeness %.3f\n", f.fits, f.pathClear, (int)q.size(), std::sqrt(miss / 2) / kDeg, sim.KeyReady(sim.s.station), in.mouseX, in.mouseY, g.mouse, g.mouseAmount, g.closeness);
		}
		if (t * kTick > trace && t % 15 == 0 && t * kTick < trace + 30)
			std::printf("%7.2f mode %d p (%.2f %.2f %.2f %.2f) f (%.2f %.2f %.2f %.2f) guide %d go (%.2f %.2f %.2f %.2f) look %d%d cues %d %d%.2f %d%.2f held %x\n", t * kTick, sim.s.mode, sim.s.p.v[0], sim.s.p.v[1], sim.s.p.v[2], sim.s.p.v[3], sim.s.b.c[BF].v[0], sim.s.b.c[BF].v[1], sim.s.b.c[BF].v[2], sim.s.b.c[BF].v[3], g.kind, g.point.v[0], g.point.v[1], g.point.v[2], g.point.v[3], g.look, g.lookOn, g.cues, g.cue[0].on, g.cue[0].amount, g.cue[1].on, g.cue[1].amount, in.held);
	}
	if (trace < 1e8) std::printf("last place %.9f %.9f %.9f %.9f\n", sim.s.p.v[0], sim.s.p.v[1], sim.s.p.v[2], sim.s.p.v[3]);
	r.ok = sim.s.finished;
	r.seconds = t * kTick;
	r.p = sim.s.p;
	r.mode = sim.s.mode;
	if (!r.ok)
	{
		m.Update(sim, g);
		char b[400];
		std::snprintf(b, sizeof(b), "room %s, guide %d go %d (%.2f %.2f %.2f %.2f) look %d on %d click %d cues %d, distance %.2f, tilt %.1f", sim.GroupAt(sim.s.p) >= 0 ? w.m.groups[sim.GroupAt(sim.s.p)].id.c_str() : "?", g.kind, g.go, g.point.v[0], g.point.v[1], g.point.v[2], g.point.v[3], g.look, g.lookOn, g.click, g.cues, m.Distance(sim), std::acos(ClampT(sim.s.b.c[BN].v[AW], -1.0, 1.0)) / kDeg);
		r.note = b;
	}
	return r;
}

} // namespace

// lost ROOT CACHE [--level N] [--seeds K] [--minutes M]
int RunLost(const std::string& root, const std::string& cache, int only, int seeds, double minutes, double trace)
{
	int bad = 0;
	for (int i = 0; i < 13; ++i)
	{
		if (only >= 0 && i != only) continue;
		char id[8];
		std::snprintf(id, sizeof(id), "L%02d", i);
		std::string json, err, nav;
		if (!ReadFile(root + "/Data/Production/" + id + ".json", json)) continue;
		Manifest m;
		World w;
		if (!Manifest::Load(json, m, err) || !w.Compile(m, err)) { std::printf("%s %s\n", id, err.c_str()); return 1; }
		if (!ReadFile(cache + "/" + id + ".nav", nav) || !w.nav.Load(nav)) { std::printf("%s has no graph of places\n", id); return 1; }
		const std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
		if (trace >= 0) { const Trial q = Play(w, seeds ? 100u * i + seeds : 100u * i, minutes, seeds > 0, trace); std::printf("%d %.1f\n", q.ok, q.seconds); continue; }
		std::vector<Trial> r((size_t)seeds + 1);
		std::thread th([&]() { for (int k = 1; k <= seeds; k += 2) r[k] = Play(w, 100u * i + k, minutes, true); });
		for (int k = 0; k <= seeds; k += 2) r[k] = Play(w, 100u * i + k, minutes, k > 0);
		th.join();
		int ok = 0;
		double worst = 0;
		for (int k = 1; k <= seeds; ++k) { ok += r[k].ok; worst = MaxT(worst, r[k].guided); }
		std::printf("%s with help from the start: %s %.0f s;  confused players: %d of %d reach the exit, longest time with help %.0f s  (%.0f s)\n", id, r[0].ok ? "exit in" : "NOT FINISHED after", r[0].seconds, ok, seeds, worst, std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
		for (int k = 1; k <= seeds; ++k) if (r[k].ok && r[k].guided > 2.0 * r[0].seconds + 30.0) std::printf("   slow: %d, %.0f s of help in %.0f s\n", k, r[k].guided, r[k].seconds);
		for (int k = 0; k <= seeds; ++k)
			if (!r[k].ok) { ++bad; std::printf("   %d: at (%.2f %.2f %.2f %.2f) mode %d %s\n", k, r[k].p.v[0], r[k].p.v[1], r[k].p.v[2], r[k].p.v[3], r[k].mode, r[k].note.c_str()); }
		std::fflush(stdout);
	}
	std::printf("%s\n", bad ? "FAIL" : "PASS");
	return bad ? 1 : 0;
}
