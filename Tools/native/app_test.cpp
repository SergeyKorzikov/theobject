// Headless host of the application core: plays the whole campaign through the same interface as the engine module,
// checks saves, transitions and audio requests, and dumps the vector interface for review.
#include "tool.h"
#include "lost.h"
#include "render.h"

#include "TO4View.h"

#include <cstdio>
#include <map>
#include <set>

using namespace to4;

namespace
{

struct FakeHost : Host
{
	std::map<std::string, std::string> user;
	int displayCalls, quits, writes;
	bool failWrites;
	FakeHost() : displayCalls(0), quits(0), writes(0), failWrites(false) {}
	bool ReadUser(const std::string& n, std::string& out) override { if (!user.count(n)) return false; out = user[n]; return true; }
	bool WriteUser(const std::string& n, const std::string& data) override { if (failWrites) return false; user[n] = data; ++writes; return true; }
	void ApplyDisplay(const DisplaySettings&) override { ++displayCalls; }
	std::vector<Resolution> Resolutions() override { std::vector<Resolution> r; r.push_back(Resolution(1280, 720)); r.push_back(Resolution(1920, 1080)); r.push_back(Resolution(2560, 1440)); return r; }
	void Quit() override { ++quits; }
	double TextWidth(const std::string& s, double size, int) override
	{
		double w = 0;
		for (size_t i = 0; i < s.size(); ++i) if (((unsigned char)s[i] & 0xC0) != 0x80) w += size * 0.52;
		return w;
	}
};

struct Driver
{
	FakeHost host;
	App app;
	std::string root;
	std::map<int, std::shared_ptr<const World>> cache;
	double pw, ph;
	std::map<std::string, int> sounds;
	int frames, slices, badLoops;
	double maxGain;
	std::map<uint64_t, SliceJob> jobs; // the latest requests, so that the presented section can be rebuilt for a picture

	explicit Driver(const std::string& r) : app(host), root(r), pw(1280), ph(720), frames(0), slices(0), badLoops(0), maxGain(0) {}

	bool Load(int i)
	{
		if (cache.count(i)) return true;
		std::string j, b, e;
		if (!ReadFile(root + "/Data/Production/" + ChapterId(i) + ".json", j)) return false;
		if (ReadFile(std::string("/home/claude/work/cache/") + ChapterId(i) + ".o4w", b))
		{
			std::string places;
			ReadFile(std::string("/home/claude/work/cache/") + ChapterId(i) + ".nav", places);
			std::shared_ptr<const World> w = LoadChapter(j, b, e, places);
			if (w) { cache[i] = w; return true; }
		}
		std::shared_ptr<World> w = std::make_shared<World>();
		Manifest m;
		if (!Manifest::Load(j, m, e) || !w->Compile(m, e)) { std::printf("load %s\n", e.c_str()); return false; }
		cache[i] = w;
		return true;
	}
	void Frame(double dt, bool build)
	{
		const int c = app.WantedChapter();
		if (c >= 0) { if (Load(c)) app.GiveChapter(c, cache[c]); else app.ChapterFailed(c, "missing"); }
		SliceJob j = app.NextSlice();
		if (j.id)
		{
			++slices;
			jobs[j.id] = j;
			while (jobs.size() > 4) jobs.erase(jobs.begin());
			if (build) { std::vector<MeshSection> out; Slicer(*j.world).Build(j.rq, out); if (out.empty()) std::printf("empty section\n"); }
			app.SliceDone(j.id);
		}
		app.Advance(dt, pw, ph);
		++frames;
		for (size_t i = 0; i < app.Audio().shots.size(); ++i) { ++sounds[app.Audio().shots[i].sound]; maxGain = MaxT(maxGain, app.Audio().shots[i].gain); }
		std::set<int> slots;
		for (size_t i = 0; i < app.Audio().loops.size(); ++i)
		{
			const AudioLoop& l = app.Audio().loops[i];
			if (!slots.insert(l.slot).second || !(l.gain >= 0.0 && l.gain <= 1.0)) ++badLoops;
		}
	}
	void Run(double seconds, double dt = 1.0 / 60.0) { for (double t = 0; t < seconds; t += dt) Frame(dt, false); }
	void Key(const char* k) { app.OnKey(k, true); Frame(1.0 / 60.0, false); app.OnKey(k, false); Frame(1.0 / 60.0, false); }
};

std::string Esc(const std::string& s) { std::string r; for (size_t i = 0; i < s.size(); ++i) { if (s[i] == '"' || s[i] == '\\') r += '\\'; r += s[i]; } return r; }

void Dump(const App& app, const std::string& path)
{
	std::string o = "[";
	char b[512];
	const DrawList& u = app.Ui();
	std::snprintf(b, sizeof(b), "{\"blur\":%.3f}", u.blur);
	o += b;
	for (size_t i = 0; i < u.cmds.size(); ++i)
	{
		const DrawCmd& c = u.cmds[i];
		std::snprintf(b, sizeof(b), ",{\"k\":%d,\"c\":[%.3f,%.3f,%.3f,%.3f],\"x\":%.2f,\"y\":%.2f,\"w\":%.2f,\"h\":%.2f,\"lw\":%.2f,\"size\":%.2f,\"sp\":%.2f,\"al\":%d,\"wt\":%d,\"t\":\"", c.kind, c.color.r, c.color.g, c.color.b, c.color.a, c.x, c.y, c.w, c.h, c.width, c.size, c.spacing, c.align, c.weight);
		o += b;
		o += Esc(c.text) + "\",\"p\":[";
		for (size_t k = 0; k < c.pts.size(); ++k) { std::snprintf(b, sizeof(b), "%s[%.2f,%.2f]", k ? "," : "", c.pts[k].x, c.pts[k].y); o += b; }
		o += "]}";
	}
	o += "]";
	WriteFile(path, o);
}

// Pictures exactly what the application describes to the engine: presented section, loose parts, camera, lights and mood.
bool Picture(Driver& d, const std::string& path, int w, int h, int spp)
{
	const SceneFrame& f = d.app.Scene();
	if (!f.active || !d.jobs.count(f.slice)) return false;
	const SliceJob& j = d.jobs[f.slice];
	PvScene sc;
	sc.mats = j.world->m.materials;
	Slicer(*j.world).Build(j.rq, sc.sections);
	MaterialDef lm;
	lm.id = "LightMark";
	lm.emissive = Vec3(5.5, 5.6, 5.4);
	sc.mats.push_back(lm);
	for (size_t i = 0; i < f.loose.size(); ++i)
	{
		sc.sections.push_back(f.loose[i]);
		if (sc.sections.back().mat < 0) sc.sections.back().mat = (int)sc.mats.size() - 1;
	}
	sc.m = f.m;
	sc.eye = f.eye; sc.fwd = f.forward; sc.up = f.up;
	sc.right = f.up.Cross(f.forward);
	sc.hfovDeg = f.hfov;
	sc.exposure = f.exposure; sc.fogColor = f.fogColor; sc.fogDensity = f.fogDensity; sc.tint = f.tint; sc.bloom = f.bloom; sc.vignette = f.vignette; sc.time = f.time;
	for (size_t i = 0; i < f.lights.size(); ++i)
	{
		const SceneLight& l = f.lights[i];
		PvLight p;
		p.p = l.p; p.dir = l.dir; p.color = l.color; p.cd = (float)l.candela; p.radius = (float)l.radius;
		p.ci = l.spot ? (float)std::cos(l.inner * kDeg) : -2.f;
		p.co = l.spot ? (float)std::cos(l.outer * kDeg) : -2.f;
		p.src = 0.05f; p.shadow = l.shadow;
		sc.lights.push_back(p);
	}
	for (size_t i = 0; i < f.balls.size(); ++i)
	{
		PvSphere p;
		p.p = f.balls[i].p; p.r = (float)f.balls[i].r; p.mat = f.balls[i].mat; p.m = f.m;
		for (int k = 0; k < 8; ++k) p.probe[k] = j.world->m.spheres[f.balls[i].index].probe[k];
		sc.spheres.push_back(p);
	}
	std::vector<uint8_t> rgb;
	RenderPreview(sc, w, h, spp, rgb);
	return WriteJpg(path, w, h, rgb, 93);
}

int g_fail = 0;
void Check(bool ok, const char* what) { std::printf("  %-58s %s\n", what, ok ? "ok" : "FAIL"); if (!ok) ++g_fail; }

} // namespace

int RunAppTests(const std::string& root, const std::string& dump)
{
	const bool pictures = !dump.empty() && LoadMaterialLibrary(root);
	std::string siteText;
	EpilogueSite site;
	if (ReadFile(root + "/Data/Production/EPILOGUE.json", siteText)) site.Load(siteText);
	if (site.walls.empty())
	{
		EpilogueSite::Wall w;
		const Vec2 c[4] = {Vec2(-40, -40), Vec2(40, -40), Vec2(40, 40), Vec2(-40, 40)};
		for (int i = 0; i < 4; ++i) { w.a = c[i]; w.b = c[(i + 1) % 4]; site.walls.push_back(w); }
		site.start = Vec3(0, 0, -30);
		site.tower = Vec3(0, 14, 0);
	}

	std::printf("campaign through the application interface\n");
	{
		Driver d(root);
		d.app.GiveSite(site);
		d.app.Start();
		d.Run(2.5);
		Check(d.app.Screen() == ScrTitle && d.app.Scene().active, "title shows the early architecture");
		if (!dump.empty()) Dump(d.app, dump + "/title.json");
		d.app.SetAutopilot(true);
		d.Key("Enter"); // new game has the focus on a clean start
		int last = -1;
		double t = 0;
		std::vector<std::string> order;
		const double dt = 1.0 / 60.0;
		bool epilogue = false, finale = false;
		for (; t < 3200; t += dt)
		{
			d.Frame(dt, false);
			if (d.app.Screen() == ScrPlay && d.app.Chapter() != last) { last = d.app.Chapter(); std::printf("  %7.1f s  %s\n", t, ChapterId(last)); order.push_back(ChapterId(last)); }
			if (d.app.Screen() == ScrEpilogue && !epilogue) { epilogue = true; std::printf("  %7.1f s  epilogue\n", t); }
			if (epilogue) { d.app.OnMouse(6.0, 0.0); }
			if (epilogue && d.app.Screen() == ScrTitle) { finale = true; break; }
		}
		Check(order.size() == (size_t)kChapters, "all thirteen chapters entered in order");
		Check(epilogue, "epilogue reached through the light threshold");
		Check(finale && d.app.Finale(), "finale recorded, title returns");
		std::string why;
		SaveData s;
		Check(SaveCodec::Decode(d.host.user["slot0.json"], s, why) && s.completed.size() == (size_t)kChapters + 1, "save lists every finished section");
		Check(d.badLoops == 0, "loop voices are unique and inside 0..1");
		Check(d.maxGain <= 1.0, "no single sound above unity gain");
		std::printf("  frames %d, sections %d, distinct sounds %d\n", d.frames, d.slices, (int)d.sounds.size());
		for (std::map<std::string, int>::iterator it = d.sounds.begin(); it != d.sounds.end(); ++it) if (it->first.find("_0") == std::string::npos) std::printf("    %-18s %d\n", it->first.c_str(), it->second);
	}

	std::printf("saves\n");
	{
		Driver d(root);
		d.app.GiveSite(site);
		d.app.Start();
		d.Run(2.5);
		d.app.SetAutopilot(true);
		d.app.JumpTo(3);
		d.Run(45.0);
		const Vec4 cp = d.app.Simulation().s.checkpointP;
		const std::map<std::string, std::string> disk = d.host.user;
		Check(d.app.Simulation().s.checkpoint >= 1, "checkpoint reached inside L03");
		{
			Driver e(root);
			e.host.user = disk;
			e.app.GiveSite(site);
			e.app.Start();
			e.Run(2.5);
			e.Key("Enter"); // continue
			e.Run(3.0);
			Check(e.app.Screen() == ScrPlay && e.app.Chapter() == 3, "continue opens the saved section");
			Check((e.app.Simulation().s.p - cp).Len() < 1e-6, "position of the checkpoint restored exactly");
		}
		{
			Driver e(root);
			e.host.user = disk;
			std::string& s = e.host.user["slot0.json"];
			s[s.size() / 2] = s[s.size() / 2] == '1' ? '2' : '1';
			e.app.GiveSite(site);
			e.app.Start();
			e.Run(2.5);
			e.Key("Enter");
			e.Run(3.0);
			Check(e.app.Screen() == ScrPlay && e.app.Chapter() == 3, "damaged save falls back to the backup");
		}
		{
			Driver e(root);
			e.host.user = disk;
			SaveData q;
			std::string why;
			SaveCodec::Decode(disk.at("slot0.json"), q, why);
			q.manifestHash = "0000";
			e.host.user["slot0.json"] = SaveCodec::Encode(q);
			e.app.GiveSite(site);
			e.app.Start();
			e.Run(2.5);
			e.Key("Enter");
			e.Run(3.0);
			Check(e.app.Chapter() == 3 && e.app.Screen() == ScrConfirm, "foreign manifest: section restarts with a notice");
			e.Key("Enter");
			e.Run(0.5);
			Check(e.app.Screen() == ScrPlay, "notice closes");
		}
		{
			Driver e(root);
			e.host.user = disk;
			e.app.GiveSite(site);
			e.app.Start();
			e.Run(2.5);
			e.Key("Down"); // continue -> new game
			e.Key("Enter");
			Check(e.app.Screen() == ScrConfirm, "new game over an existing save asks first");
			e.Key("Escape");
			Check(e.app.Screen() == ScrTitle && e.host.user["slot0.json"] == disk.at("slot0.json"), "escape keeps the save");
		}
		{
			Driver e(root);
			e.app.GiveSite(site);
			e.app.Start();
			e.Run(2.5);
			e.host.failWrites = true;
			e.Key("Enter");
			e.Run(4.0);
			Check(e.app.Screen() == ScrConfirm, "a failed write is reported");
		}
	}

	std::printf("interface\n");
	{
		Driver d(root);
		d.app.GiveSite(site);
		d.app.Start();
		d.Run(2.5);
		d.Key("Enter");
		d.Run(3.0);
		if (!dump.empty()) Dump(d.app, dump + "/hud_L00.json");
		d.Key("Escape");
		d.Run(0.5);
		Check(d.app.Screen() == ScrPause && d.app.WantsCursor(), "escape pauses and frees the cursor");
		const uint64_t h = d.app.Simulation().Hash();
		d.Run(1.0);
		Check(h == d.app.Simulation().Hash(), "pause freezes the simulation");
		if (!dump.empty()) Dump(d.app, dump + "/pause.json");
		d.Key("Down");
		d.Key("Enter");
		d.Run(0.4);
		Check(d.app.Screen() == ScrSettings, "settings open from the pause");
		for (int t = 0; t < 5; ++t)
		{
			// focus a tab and open it
			for (int k = 0; k < 40; ++k) d.Key("Up");
			if (!dump.empty()) { char b[64]; std::snprintf(b, sizeof(b), "/settings%d.json", t); Dump(d.app, dump + b); }
			break;
		}
		d.Key("Escape");
		d.Key("Escape");
		d.Run(0.3);
		Check(d.app.Screen() == ScrPlay, "two escapes return to the game");
		d.app.OnFocus(false);
		d.Run(0.2);
		Check(d.app.Screen() == ScrPause, "losing the focus pauses");
		d.app.OnFocus(true);
		d.Key("Escape");
		static const struct { int level; double t; const char* name; } shots[] = {{1, 14, "hud_L01"}, {3, 64, "hud_L03"}, {4, 46, "hud_L04"}, {5, 36, "hud_L05"}, {8, 60, "hud_L08"}, {11, 96, "hud_L11"}, {12, 33, "hud_L12"}};
		d.app.SetAutopilot(true);
		for (size_t i = 0; i < sizeof(shots) / sizeof(shots[0]); ++i)
		{
			d.app.JumpTo(shots[i].level);
			d.Run(shots[i].t);
			if (!dump.empty())
			{
				Dump(d.app, dump + "/" + shots[i].name + ".json");
				if (pictures && !Picture(d, dump + "/" + shots[i].name + "_bg.jpg", 1280, 720, 8)) { std::printf("  no picture for %s\n", shots[i].name); ++g_fail; }
			}
			const Sim& s = d.app.Simulation();
			std::printf("  %s mode %d p=(%.1f %.1f %.1f %.1f) cmds %d\n", shots[i].name, s.s.mode, s.s.p.v[0], s.s.p.v[1], s.s.p.v[2], s.s.p.v[3], (int)d.app.Ui().cmds.size());
			d.Key("Tab");
			d.Run(0.4);
			if (d.app.Screen() != ScrMap) ++g_fail;
			if (!dump.empty()) Dump(d.app, dump + "/" + std::string(shots[i].name).replace(0, 3, "map") + ".json");
			d.Key("Tab");
		}
	}
	std::printf("application tests: %s\n", g_fail ? "FAILED" : "passed");
	return g_fail ? 1 : 0;
}

// Frames of an automatic walk exactly as the application presents them: picture and interface description per frame.
// The lost player at the keyboard of the application: real keys, the real mouse, and only the guidance that is drawn.
struct Hands
{
	LostPlayer who;
	uint32_t down;
	int ask;
	explicit Hands(uint32_t seed) : who(seed), down(0), ask(0) {}
	void Play(App& app, bool confused)
	{
		const Sim& s = app.Simulation();
		if (!s.world || app.Screen() != ScrPlay) return;
		const Guide& g = app.ShownGuide();
		InputFrame in = confused ? who.Wander(s) : who.Follow(s, g);
		// no way on the screen: ask for it
		if (ask > 0) --ask;
		if (!confused && s.s.mode == ModeNavigation && g.kind == Guide::None && ask == 0) { in.pressed |= 1u << ActHint; ask = 60; }
		in.held |= in.pressed;
		const Settings& c = app.Config();
		for (int a = 0; a < ActCount; ++a)
		{
			const bool was = (down >> a & 1u) != 0, now = (in.held >> a & 1u) != 0;
			if (was != now) app.OnKey(c.keys.key[a][0], now);
		}
		down = in.held;
		app.OnMouse(in.mouseX, in.mouseY);
	}
};

int RunFilm(const std::string& root, const std::string& out, int level, double from, double to, double fps, int w, int h, int spp, bool trace, int bot)
{
	if (!LoadMaterialLibrary(root)) return 1;
	Driver d(root);
	d.pw = w; d.ph = h;
	for (int i = 0; i < 400 && !d.app.Simulation().world; ++i) d.Frame(1.0 / 60.0, false);
	d.app.SetAutopilot(bot < 0);
	d.app.JumpTo(level);
	Hands hands((uint32_t)MaxT(0, bot));
	const double dt = 1.0 / fps;
	const int sub = MaxT(1, (int)std::ceil(60.0 / fps - 1e-6)); // the application limits the step of one frame
	int n = 0, mode = -1, station = -2;
	for (double t = 0; t < to; t += dt)
	{
		for (int i = 0; i < sub; ++i) { if (bot >= 0) hands.Play(d.app, false); d.Frame(dt / sub, false); }
		const Sim& s = d.app.Simulation();
		if (trace && (s.s.mode != mode || s.s.station != station))
		{
			mode = s.s.mode; station = s.s.station;
			std::printf("%7.2f mode %d station %d p=(%.1f %.1f %.1f %.1f)\n", t, mode, station, s.s.p.v[0], s.s.p.v[1], s.s.p.v[2], s.s.p.v[3]);
		}
		if (t < from || trace) continue;
		char b[64];
		std::snprintf(b, sizeof(b), "/f%05d", n++);
		Dump(d.app, out + b + ".json");
		if (!Picture(d, out + b + ".jpg", w, h, spp)) std::printf("no section at %.2f\n", t);
	}
	std::printf("%d frames\n", n);
	return 0;
}

// The same sequence as the automatic picture run of the engine: jump, freeze every authored view, draw the presented frame.
int RunReview(const std::string& root, const std::string& out, int level, int count, int w, int h, int spp)
{
	if (!LoadMaterialLibrary(root)) return 1;
	Driver d(root);
	d.pw = w; d.ph = h;
	for (int i = 0; i < 400 && !d.app.Simulation().world; ++i) d.Frame(1.0 / 60.0, false);
	d.app.JumpTo(level);
	for (int i = 0; i < 600 && !(d.app.Chapter() == level && d.app.Screen() == ScrPlay); ++i) d.Frame(1.0 / 60.0, false);
	for (int v = 0; v < count; ++v)
	{
		if (!d.app.Review(v)) break;
		for (int i = 0; i < 24; ++i) d.Frame(1.0 / 60.0, false);
		const std::string f = out + "/L" + std::string(level < 10 ? "0" : "") + std::to_string(level) + "_" + d.app.Simulation().world->m.views[v].id + ".jpg";
		std::printf("%s %s\n", f.c_str(), Picture(d, f, w, h, spp) ? "ok" : "no section");
	}
	return 0;
}

// The whole game through the keyboard, played by somebody who only follows the interface. Between the helped stretches he
// is confused for a while.
int RunHands(const std::string& root, int from, int to, int seed, double minutes)
{
	Driver d(root);
	for (int i = 0; i < 400 && !d.app.Simulation().world; ++i) d.Frame(1.0 / 60.0, false);
	d.app.JumpTo(from);
	Hands h((uint32_t)seed);
	int chapter = -1, phase = 0, bad = 0;
	double t = 0, start = 0, most = 0;
	while (t < minutes * 60.0)
	{
		if (d.app.Chapter() != chapter && d.app.Screen() == ScrPlay)
		{
			if (chapter >= 0) { std::printf("L%02d %.0f s\n", chapter, t - start); most = MaxT(most, t - start); std::fflush(stdout); }
			chapter = d.app.Chapter();
			start = t;
			phase = seed ? 60 * 15 : 0;
			if (chapter > to) break;
		}
		if (d.app.Screen() == ScrEpilogue) { std::printf("L%02d %.0f s, epilogue\n", chapter, t - start); most = MaxT(most, t - start); chapter = 99; break; }
		if (seed) { if (phase > 0 && --phase == 0) phase = -60 * 40; else if (phase < 0 && ++phase == 0) phase = 60 * 8; }
		h.Play(d.app, phase > 0);
		d.Frame(1.0 / 60.0, false);
		t += 1.0 / 60.0;
	}
	if (chapter <= to) { std::printf("L%02d not finished after %.0f s\n", chapter, t - start); ++bad; }
	std::printf("%s, the longest chapter took %.0f s\n", bad ? "FAIL" : "PASS", most);
	return bad;
}
