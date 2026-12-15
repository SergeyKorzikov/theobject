// Sound field of the presented section, music between chapters, and the walk outside.
#include "TO4AppImpl.h"

#include <cstdio>

namespace to4
{

const ReverbPreset& GetReverb(int i)
{
	// decay s, gain, hf ratio, reflections, diffusion, send
	static const ReverbPreset p[8] = {
		{0.75, .30, .70, .22, .80, .16},   // 0 concrete passage
		{1.10, .31, .66, .20, .86, .17},   // 1 room
		{1.65, .32, .60, .16, .92, .20},   // 2 hall
		{0.30, .16, .40, .10, .60, .07},   // 3 padded
		{2.30, .33, .55, .12, .96, .23},   // 4 atrium
		{2.80, .36, .74, .18, .94, .25},   // 5 pool
		{1.20, .28, .80, .05, 1.0, .15},   // 6 without a floor
		{0.25, .06, .40, .02, .40, .03},   // 7 outside
	};
	return p[ClampT(i, 0, 7)];
}

struct TrackInfo { const char* id; int first, last; double length; };
static const TrackInfo kTracks[5] = {
	{"concrete_slow", 0, 2, 569.78}, {"arches_slow", 3, 6, 582.95}, {"poolrooms", 7, 8, 402.76}, {"glass_slow", 9, 10, 583.78}, {"white_halls_slow", 11, 12, 615.94}};

static std::string Variant(const char* bank, int n)
{
	char b[64];
	std::snprintf(b, sizeof(b), "%s_%02d", bank, n + 1);
	return b;
}

void App::UpdateAudio(double dt)
{
	const AudioSettings& q = settings.audio;
	const double master = (!focused && q.muteUnfocused) ? 0.0 : q.master;
	d->uiCool = MaxT(0.0, d->uiCool - dt);
	for (int i = 0; i < 4; ++i) d->cool[i] = MaxT(0.0, d->cool[i] - dt);
	d->duck = MaxT(0.0, d->duck - dt / 1.2);
	const bool playing = (screen == ScrPlay && !d->backdrop) || screen == ScrEpilogue || screen == ScrEnd;
	audio.paused = !(playing || (screen == ScrTitle));
	d->envFade = Toward(d->envFade, playing || d->backdrop ? 1.0 : 0.0, dt / 0.15);
	const bool outside = screen == ScrEpilogue || screen == ScrEnd;

	struct Variation
	{
		static int Pick(Impl& m, int slot, int count)
		{
			int v = 0;
			for (int t = 0; t < 8; ++t) { v = (int)(m.Random() % (uint32_t)count); if (count < 4 || (v != m.lastVar[slot][0] && v != m.lastVar[slot][1])) break; }
			m.lastVar[slot][1] = m.lastVar[slot][0];
			m.lastVar[slot][0] = v;
			return v;
		}
	};
	struct Out
	{
		std::vector<AudioShot>& a; double gain;
		void Head(const char* id, double g) { AudioShot s; s.sound = id; s.gain = g * gain; a.push_back(s); }
	} fb = {d->queue, master * q.feedback};

	// committed events only
	if (screen == ScrPlay && world && !d->backdrop)
		for (size_t i = 0; i < sim.events.size(); ++i)
		{
			const SimEvent& e = sim.events[i];
			switch (e.type)
			{
			case EvFootstep:
			case EvLanding:
			{
				static const char* banks[6] = {"foot_concrete", "foot_tile", "foot_metal", "foot_wet", "foot_rubber", "foot_soil"};
				const int surf = ClampT(e.id, 0, 5);
				AudioShot s;
				if (e.type == EvFootstep) { s.sound = Variant(banks[surf], Variation::Pick(*d, surf, 8)); s.gain = 0.62 * e.value; }
				else { s.sound = Variant("landing", Variation::Pick(*d, 6, 4)); s.gain = ClampT(e.value / 4.0, 0.15, 0.9); }
				s.gain *= master * q.footsteps * std::pow(10.0, (d->Random01() * 3.0 - 1.5) / 20.0);
				s.pitch = 1.0 + (d->Random01() * 2.0 - 1.0) * 0.03;
				d->queue.push_back(s);
				break;
			}
			case EvShiftStart: if (d->cool[0] <= 0) { fb.Head("Shift_Start", 0.8); d->cool[0] = 0.25; } break;
			case EvShiftStop: if (d->cool[1] <= 0) { fb.Head("Shift_Stop", 0.7); d->cool[1] = 0.25; } break;
			case EvRotateStart: if (d->cool[2] <= 0) { fb.Head("Rotate_Start", 0.8); d->cool[2] = 0.25; } break;
			case EvRotateStop: if (d->cool[3] <= 0) { fb.Head("Rotate_Stop", 0.7); d->cool[3] = 0.25; } break;
			case EvGrab: fb.Head("Object_Grab", 1.0); break;
			case EvRelease: fb.Head("Object_Release", 1.0); break;
			case EvFrameAligned: fb.Head("Frame_Aligned", 1.0); d->duck = 1.0; break;
			case EvCompassAccept: fb.Head("Compass_Accept", 1.0); d->duck = 1.0; break;
			case EvSocketAccept: fb.Head("Socket_Accept", 1.0); d->duck = 1.0; break;
			case EvFrameRejected: case EvCompassReject: case EvFitRejected: fb.Head("Fit_Rejected", 1.0); break;
			case EvGateCommit:
			{
				fb.Head("Gate_Commit", 0.9);
				AudioShot s;
				s.sound = Variant("gate_mechanical", Variation::Pick(*d, 7, 3));
				const Vec4 dl = e.pos - sim.Eye();
				const double d4 = dl.Len(), h = std::fabs(dl.Dot(sim.s.b.c[BN])), R = 26.0;
				s.gain = master * q.feedback * 0.9 * std::pow(MaxT(0.0, 1.0 - (d4 / R) * (d4 / R)), 2.0) * std::exp(-2.0 * (h / R) * (h / R));
				const Vec4 l = sim.s.b.MulT(dl);
				s.dir = Vec3(l.v[BR], l.v[BU], l.v[BF]);
				s.spatial = s.dir.Len() > 0.05;
				if (s.gain > 0.004) d->queue.push_back(s);
				break;
			}
			default: break;
			}
		}

	// loops and drops from the presented snapshot
	audio.loops.clear();
	if (world && d->visValid && !outside && !d->backdrop)
	{
		const Vec4 eye = shown.p + (sim.Free4() ? Vec4() : Vec4(0, sim.Shape().eye, 0, 0));
		const double smooth = 1.0 - std::exp(-dt / 0.08);
		for (size_t i = 0; i < world->m.sounds.size(); ++i)
		{
			const SoundDef& s = world->m.sounds[i];
			const Vec4 dl = s.c - eye;
			const double d4 = dl.Len(), h = std::fabs(dl.Dot(shown.b.c[BN])), R = s.radius;
			const double gain = s.gain * std::pow(MaxT(0.0, 1.0 - (d4 / R) * (d4 / R)), 2.0) * std::exp(-2.0 * (h / R) * (h / R));
			const Vec4 l = shown.b.MulT(dl);
			Vec3 dir(l.v[BR], l.v[BU], l.v[BF]);
			if (!sim.Free4())
			{
				// the ear follows the visual pitch
				const double c = std::cos(shown.pitch), sn = std::sin(shown.pitch);
				dir = Vec3(dir.x, dir.y * c - dir.z * sn, dir.y * sn + dir.z * c);
			}
			const double lpf = LerpD(16000.0, 2000.0, ClampT(h / R, 0.0, 1.0));
			if (s.maxGap > 0)
			{
				d->dripNext[i] -= audio.paused ? 0.0 : dt;
				if (d->dripNext[i] <= 0 && screen == ScrPlay)
				{
					d->dripNext[i] = LerpD(s.minGap, s.maxGap, d->Random01());
					AudioShot o;
					o.sound = Variant(s.id.c_str(), Variation::Pick(*d, 7, 4));
					o.gain = gain * master * q.environment;
					o.pitch = 1.0 + (d->Random01() * 2.0 - 1.0) * 0.05;
					o.dir = dir;
					o.spatial = dir.Len() > 0.05;
					o.lowpass = lpf;
					if (o.gain > 0.004) d->queue.push_back(o);
				}
				continue;
			}
			d->loopGain[i] += (gain - d->loopGain[i]) * smooth;
			AudioLoop o;
			o.sound = s.id;
			o.slot = (int)i;
			o.gain = d->loopGain[i] * master * q.environment * d->envFade;
			o.dir = dir;
			o.spatial = dir.Len() > 0.05;
			o.lowpass = lpf;
			audio.loops.push_back(o);
		}
		const int g = sim.GroupAt(shown.p);
		d->reverb = sim.Free4() ? 6 : (g >= 0 ? world->m.groups[g].reverb : d->reverb);
	}
	if (outside)
	{
		const double in = Smooth01(epi.time / 1.5) * (epi.ending ? 1.0 - Smooth01(epi.endTime / 2.5) : 1.0);
		AudioLoop w;
		w.sound = "forest_wind"; w.slot = 60; w.gain = 0.85 * in * master * q.environment;
		audio.loops.push_back(w);
		AudioLoop t;
		t.sound = "traffic"; t.slot = 61; t.spatial = true;
		const double y = epi.yaw * kDeg;
		// the road runs along the south side
		const Vec3 to(0, 0, -1);
		t.dir = Vec3(to.x * std::cos(y) - to.z * std::sin(y), 0, to.x * std::sin(y) + to.z * std::cos(y));
		t.gain = 0.30 * in * master * q.environment * ClampT(1.0 - (epi.p.z + 30.0) / 130.0, 0.15, 1.0);
		audio.loops.push_back(t);
		d->reverb = 7;
	}
	audio.reverb = d->reverb;

	// music: one track per group of chapters, two voices only while they cross
	std::string want;
	double length = 0;
	if (!outside && !d->backdrop && world && chapter >= 0 && d->pending != PendEpilogue && d->pending != PendTitle)
		for (int i = 0; i < 5; ++i) if (chapter >= kTracks[i].first && chapter <= kTracks[i].last) { want = kTracks[i].id; length = kTracks[i].length; }
	if (want != d->wantTrack)
	{
		d->wantTrack = want;
		const bool cross = d->track[0].gain > 0.02 || d->track[1].gain > 0.02;
		d->musicDelay = want.empty() ? 0.0 : (cross ? 0.0 : (chapter == 0 ? 15.0 : 8.0));
	}
	if (!audio.paused || screen == ScrTitle)
	{
		int live = -1;
		for (int v = 0; v < 2; ++v)
		{
			Impl::Track& t = d->track[v];
			if (t.id.empty()) continue;
			t.pos += dt;
			if (t.id != d->wantTrack) { t.target = 0; t.rate = 1.0 / 8.0; }
			else
			{
				live = v;
				if (t.pos > t.length - 6.0) { t.target = 0; t.rate = 1.0 / 5.0; }
			}
			t.gain = Toward(t.gain, t.target, dt * t.rate);
			if (t.gain <= 0.0 && t.target <= 0.0)
			{
				const bool ended = t.id == d->wantTrack;
				t = Impl::Track();
				if (ended) d->musicDelay = 25.0 + 20.0 * d->Random01();
				if (live == v) live = -1;
			}
		}
		if (live < 0 && !d->wantTrack.empty())
		{
			d->musicDelay -= dt;
			int slot = d->track[0].id.empty() ? 0 : (d->track[1].id.empty() ? 1 : -1);
			if (d->musicDelay <= 0 && slot >= 0)
			{
				Impl::Track& t = d->track[slot];
				t.id = d->wantTrack;
				t.serial = ++d->musicSerial;
				t.gain = 0;
				t.target = 1;
				t.rate = 1.0 / (d->track[1 - slot].id.empty() ? 10.0 : 8.0);
				t.pos = 0;
				t.length = length;
			}
		}
	}
	const double duck = std::pow(10.0, -3.0 * Smooth01(d->duck) / 20.0);
	for (int v = 0; v < 2; ++v)
	{
		audio.music[v].track = d->track[v].id;
		audio.music[v].serial = d->track[v].serial;
		audio.music[v].gain = std::sin(d->track[v].gain * kPi * 0.5) * master * q.music * duck;
	}
}

// ---------------------------------------------------------------------------
// Exterior

bool EpilogueSite::Load(const std::string& text)
{
	JsonValue j;
	std::string err;
	if (!JsonValue::Parse(text.data(), text.size(), j, err)) return false;
	walls.clear();
	patches.clear();
	const JsonValue& w = j.Get("walls");
	for (size_t i = 0; i < w.Size(); ++i)
	{
		const JsonValue& s = w.At(i);
		for (size_t k = 0; k + 1 < s.Size(); ++k)
		{
			Wall q;
			q.a = Vec2(s.At(k).At(0).Num(), s.At(k).At(1).Num());
			q.b = Vec2(s.At(k + 1).At(0).Num(), s.At(k + 1).At(1).Num());
			walls.push_back(q);
		}
	}
	const JsonValue& p = j.Get("patches");
	for (size_t i = 0; i < p.Size(); ++i)
	{
		Patch q;
		const JsonValue& v = p.At(i).Get("poly");
		for (size_t k = 0; k < v.Size(); ++k) q.poly.push_back(Vec2(v.At(k).At(0).Num(), v.At(k).At(1).Num()));
		q.y = p.At(i).Get("y").Num();
		q.surface = p.At(i).Get("surface").Int();
		patches.push_back(q);
	}
	start = j.Get("start").V3();
	startYaw = j.Get("yaw").Num();
	tower = j.Get("tower").V3();
	return !walls.empty();
}

double EpilogueSite::Ground(double x, double z, int& surface) const
{
	for (size_t i = 0; i < patches.size(); ++i)
	{
		bool in = false;
		const std::vector<Vec2>& p = patches[i].poly;
		for (size_t a = 0, b = p.size() - 1; a < p.size(); b = a++)
			if ((p[a].y > z) != (p[b].y > z) && x < (p[b].x - p[a].x) * (z - p[a].y) / (p[b].y - p[a].y) + p[a].x) in = !in;
		if (in) { surface = patches[i].surface; return patches[i].y; }
	}
	surface = SurfSoil;
	return 0.0;
}

void App::StepEpilogue(double dt)
{
	epi.time += dt;
	const double sens = settings.sim.mouseSensitivity, my = settings.sim.invertY ? -mouseY : mouseY;
	const bool control = !epi.ending && epi.time > 0.4;
	if (control)
	{
		const double dy = mouseX * sens;
		epi.yaw += dy;
		epi.yawSum += std::fabs(dy);
		epi.pitch = ClampT(epi.pitch + my * sens, -80.0, 80.0);
	}
	mouseX = mouseY = 0;
	pressed.clear();
	const double yr = epi.yaw * kDeg;
	const Vec2 f(std::sin(yr), std::cos(yr)), r(std::cos(yr), -std::sin(yr));
	double ax = 0, az = 0;
	if (control)
	{
		ax = (KeyHeld(ActMoveRPos) ? 1 : 0) - (KeyHeld(ActMoveRNeg) ? 1 : 0);
		az = (KeyHeld(ActMoveFPos) ? 1 : 0) - (KeyHeld(ActMoveFNeg) ? 1 : 0);
	}
	const double l = std::sqrt(ax * ax + az * az), sp = KeyHeld(ActSlow) ? 1.2 : 2.4;
	const Vec2 want = (r * ax + f * az) * (sp / MaxT(1.0, l));
	double left = dt;
	while (left > 1e-6)
	{
		const double h = MinT(left, 1.0 / 60.0);
		left -= h;
		Vec2 dv = want - epi.vel;
		const double m = dv.Len(), cap = 10.0 * h;
		if (m > cap) dv = dv * (cap / m);
		epi.vel = epi.vel + dv;
		Vec2 p(epi.p.x + epi.vel.x * h, epi.p.z + epi.vel.y * h);
		const Vec2 p0(epi.p.x, epi.p.z);
		// the step is far below the body radius, pushing out of the segments cannot tunnel
		for (int it = 0; it < 3; ++it)
			for (size_t i = 0; i < site.walls.size(); ++i)
			{
				const Vec2 a = site.walls[i].a, e = site.walls[i].b - a;
				const double t = ClampT((p - a).Dot(e) / MaxT(1e-9, e.Dot(e)), 0.0, 1.0);
				const Vec2 q = p - (a + e * t);
				const double dist = q.Len();
				if (dist < 0.30 && dist > 1e-9) p = p + q * ((0.30 - dist) / dist);
			}
		const double moved = (p - p0).Len();
		epi.vel = (p - p0) * (1.0 / h);
		epi.p.x = p.x;
		epi.p.z = p.y;
		int surf = SurfSoil;
		const double y = site.Ground(p.x, p.y, surf);
		epi.p.y = Ease(epi.p.y, y, h, 0.06);
		epi.stride += moved;
		if (moved < 0.2 * h) epi.stride = MinT(epi.stride, 0.45);
		if (epi.stride > 0.74)
		{
			epi.stride -= 0.74;
			static const char* banks[6] = {"foot_concrete", "foot_tile", "foot_metal", "foot_wet", "foot_rubber", "foot_soil"};
			AudioShot s;
			s.sound = Variant(banks[ClampT(surf, 0, 5)], (int)(d->Random() % 8u));
			s.gain = 0.55 * settings.audio.master * settings.audio.footsteps;
			s.pitch = 1.0 + (d->Random01() * 2.0 - 1.0) * 0.03;
			d->queue.push_back(s);
		}
	}
	// attention on the tower
	Vec3 to = site.tower - (epi.p + Vec3(0, 1.62, 0));
	const double pr = epi.pitch * kDeg;
	const Vec3 look(std::sin(yr) * std::cos(pr), std::sin(pr), std::cos(yr) * std::cos(pr));
	to = to.Unit();
	if (to.Dot(look) > std::cos(35.0 * kDeg)) epi.lookTime += dt;
	if (!epi.ending && ((epi.time >= 12.0 && epi.yawSum >= 120.0 && epi.lookTime >= 2.0) || epi.time >= 45.0))
	{
		epi.ending = true;
		d->Cover(1, 2.5, Color4(0, 0, 0, 1));
		save.epiloguePending = false;
		save.finale = true;
		if (std::find(save.completed.begin(), save.completed.end(), std::string("EPILOGUE")) == save.completed.end()) save.completed.push_back("EPILOGUE");
		haveSave = true;
		if (!WriteSave()) d->notice = "q_savefail";
	}
	if (epi.ending)
	{
		epi.endTime += dt;
		if (epi.endTime > 4.5 && d->pending == PendNone) { screen = ScrEnd; d->pending = PendEnd; d->cover = 1; d->coverTarget = 1; }
	}
}

} // namespace to4
