// to4tool: compile | bake | render | info
#include "render.h"
#include "TO4View.h"
#include "verify.h"

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

using namespace to4;

bool ReadFile(const std::string& path, std::string& out)
{
	std::ifstream f(path.c_str(), std::ios::binary);
	if (!f) return false;
	std::stringstream ss;
	ss << f.rdbuf();
	out = ss.str();
	return true;
}
bool WriteFile(const std::string& path, const std::string& data)
{
	std::ofstream f(path.c_str(), std::ios::binary);
	f.write(data.data(), (std::streamsize)data.size());
	return (bool)f;
}

int RunAppTests(const std::string& root, const std::string& dump);
int RunUnitTests(const std::string& root, const std::string& cache);
int RunRebase(const std::string& newJson, const std::string& oldJson, const std::string& oldBin, const std::string& out, double relight);
int RunNav(const std::string& root, const std::string& outDir, int only, double grid);
int RunLost(const std::string& root, const std::string& cache, int only, int seeds, double minutes, double trace);
int RunFilm(const std::string& root, const std::string& out, int level, double from, double to, double fps, int w, int h, int spp, bool trace, int bot);
int RunHands(const std::string& root, int from, int to, int seed, double minutes);
int RunReview(const std::string& root, const std::string& out, int level, int count, int w, int h, int spp);

static double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

static std::string Opt(int argc, char** argv, const char* key, const std::string& def)
{
	for (int i = 1; i + 1 < argc; ++i) if (std::string(argv[i]) == key) return argv[i + 1];
	return def;
}

int main(int argc, char** argv)
{
	if (argc < 3) { std::fprintf(stderr, "usage: to4tool compile|bake|render|info level.json [level.o4w]\n"); return 2; }
	const std::string cmd = argv[1], jsonPath = argv[2];
	if (cmd == "app") return RunAppTests(jsonPath, argc > 3 ? argv[3] : "");
	if (cmd == "unit") return RunUnitTests(jsonPath, argc > 3 ? argv[3] : jsonPath + "/Content/TheObject/Worlds");
	if (cmd == "nav") return RunNav(jsonPath, argv[3], std::atoi(Opt(argc, argv, "--level", "-1").c_str()), std::atof(Opt(argc, argv, "--grid", "0").c_str()));
	if (cmd == "lost") return RunLost(jsonPath, argv[3], std::atoi(Opt(argc, argv, "--level", "-1").c_str()), std::atoi(Opt(argc, argv, "--seeds", "6").c_str()), std::atof(Opt(argc, argv, "--minutes", "20").c_str()), std::atof(Opt(argc, argv, "--trace", "-1").c_str()));
	if (cmd == "rebase") return RunRebase(argv[2], argv[3], argv[4], argv[5], std::atof(Opt(argc, argv, "--relight", "0").c_str()));
	if (cmd == "review") return RunReview(jsonPath, argv[3], std::atoi(Opt(argc, argv, "--level", "0").c_str()), std::atoi(Opt(argc, argv, "--count", "3").c_str()), 640, 360, 2);
	if (cmd == "film") return RunFilm(jsonPath, argv[3], std::atoi(Opt(argc, argv, "--level", "3").c_str()), std::atof(Opt(argc, argv, "--from", "0").c_str()), std::atof(Opt(argc, argv, "--to", "20").c_str()), std::atof(Opt(argc, argv, "--fps", "24").c_str()), std::atoi(Opt(argc, argv, "--w", "960").c_str()), std::atoi(Opt(argc, argv, "--h", "540").c_str()), std::atoi(Opt(argc, argv, "--spp", "4").c_str()), Opt(argc, argv, "--trace", "0") == "1", std::atoi(Opt(argc, argv, "--bot", "-1").c_str()));
	if (cmd == "hands") return RunHands(jsonPath, std::atoi(Opt(argc, argv, "--from", "0").c_str()), std::atoi(Opt(argc, argv, "--to", "12").c_str()), std::atoi(Opt(argc, argv, "--seed", "0").c_str()), std::atof(Opt(argc, argv, "--minutes", "60").c_str()));
	std::string json, err;
	if (!ReadFile(jsonPath, json)) { std::fprintf(stderr, "cannot read %s\n", jsonPath.c_str()); return 2; }
	if (cmd == "compile" || cmd == "bake")
	{
		const std::string out = argv[3];
		Manifest m;
		if (!Manifest::Load(json, m, err)) { std::fprintf(stderr, "manifest: %s\n", err.c_str()); return 1; }
		World w;
		std::string log;
		double t = Now();
		if (!w.Compile(m, err, &log)) { std::fprintf(stderr, "compile: %s\n", err.c_str()); return 1; }
		size_t tex = 0;
		for (size_t i = 0; i < w.facets.size(); ++i) tex += (size_t)w.facets[i].dim[0] * w.facets[i].dim[1] * w.facets[i].dim[2];
		std::printf("%s grid=%d  %.2fs\n", log.c_str(), (int)tex, Now() - t);
		if (cmd == "bake")
		{
			BakeParams bp;
			bp.nee = std::atoi(Opt(argc, argv, "--nee", "64").c_str());
			bp.rays = std::atoi(Opt(argc, argv, "--rays", "160").c_str());
			bp.bounces = std::atoi(Opt(argc, argv, "--bounces", "3").c_str());
			t = Now();
			BakeWorld(w, bp, log);
			std::printf("%s  %.1fs\n", log.c_str(), Now() - t);
		}
		std::string bin;
		w.Save(bin);
		if (!WriteFile(out, bin)) { std::fprintf(stderr, "cannot write %s\n", out.c_str()); return 1; }
		std::printf("wrote %s %.2f MB\n", out.c_str(), bin.size() / 1048576.0);
		return 0;
	}
	if (cmd == "render")
	{
		std::string bin;
		World w;
		if (!ReadFile(argv[3], bin) || !w.LoadBinary(bin, json, err)) { std::fprintf(stderr, "world: %s\n", err.c_str()); return 1; }
		const std::string outDir = Opt(argc, argv, "--out", "."), only = Opt(argc, argv, "--view", ""), root = Opt(argc, argv, "--root", ".");
		const int W = std::atoi(Opt(argc, argv, "--w", "960").c_str()), H = std::atoi(Opt(argc, argv, "--h", "540").c_str()), spp = std::atoi(Opt(argc, argv, "--spp", "6").c_str());
		if (!LoadMaterialLibrary(root)) { std::fprintf(stderr, "materials\n"); return 1; }
		for (size_t vi = 0; vi < w.m.views.size(); ++vi)
		{
			const ViewDef& v = w.m.views[vi];
			if (!only.empty() && ("," + only + ",").find("," + v.id + ",") == std::string::npos) continue;
			const Mat4 b = ViewFrame(v);
			PvScene sc;
			sc.mats = w.m.materials;
			sc.m = b;
			SliceRequest rq;
			rq.anchor = v.p;
			rq.m = b;
			rq.eye = Vec3(0, v.eye ? 0.0 : 1.62, 0);
			Slicer sl(w);
			SliceStats st;
			double t = Now();
			sl.Build(rq, sc.sections, &st);
			const double ts = Now() - t;
			for (size_t i = 0; i < w.m.keys.size(); ++i)
			{
				const KeyDef& k = w.m.keys[i];
				MeshSection ks;
				ks.mat = k.mat;
				ks.group = 0;
				AppendConvexSection(MakeBox(k.home, Mat4(), k.half), v.p, b, k.home, Mat4(), k.probe, ks);
				if (!ks.i.empty()) sc.sections.push_back(ks);
			}
			sc.eye = rq.eye;
			{
				MaterialDef lm;
				lm.id = "LightMark";
				lm.emissive = Vec3(5.5, 5.6, 5.4);
				sc.mats.push_back(lm);
				std::vector<Rail> rails;
				for (size_t i = 0; i < w.m.frames.size(); ++i)
				{
					const FrameDef& f = w.m.frames[i];
					if ((f.dock - v.p).Len() > 22.0) continue;
					double r = 0;
					for (int k = 0; k < 3; ++k) for (int q = -1; q <= 1; q += 2) r = MaxT(r, std::fabs(b.c[BN].Dot(f.center + f.target.c[k] * (f.halfLen * q) - v.p)));
					FrameRails(f, r / f.tol, rails);
					MeshSection ms;
					ms.mat = (int)sc.mats.size() - 1;
					ms.group = 0;
					Vec3 probe[8];
					for (int k = 0; k < 8; ++k) probe[k] = Vec3(1, 1, 1);
					for (size_t q = 0; q < rails.size(); ++q) AppendConvexSection(rails[q].body, v.p, b, f.center, f.target, probe, ms);
					if (!ms.i.empty()) sc.sections.push_back(ms);
					std::printf("   rails of %s: residual %.2f, %d triangles\n", f.id.c_str(), r / f.tol, (int)ms.i.size() / 3);
				}
			}
			const double pt = v.pitchDeg * kDeg;
			sc.fwd = Vec3(0, std::sin(pt), std::cos(pt));
			sc.up = Vec3(0, std::cos(pt), -std::sin(pt));
			sc.right = Vec3(1, 0, 0);
			// mood of the group whose cells contain the eye
			int g = 0;
			const Vec4 eye4 = v.p + Vec4(0, rq.eye.y, 0, 0);
			for (size_t i = 0; i < w.m.freeCells.size(); ++i) if (w.freeGeo[i].Contains(eye4)) { g = w.m.freeCells[i].group; break; }
			const MoodDef& md = w.m.moods[ClampT(w.m.groups[g].mood, 0, (int)w.m.moods.size() - 1)];
			sc.exposure = md.exposure * w.m.groups[g].exposure; sc.fogColor = md.fogColor; sc.fogDensity = md.fogDensity; sc.tint = md.tint; sc.bloom = md.bloom; sc.vignette = md.vignette;
			for (size_t i = 0; i < w.m.lights.size(); ++i)
			{
				const LightDef& l = w.m.lights[i];
				const Vec4 d = l.c - rq.anchor;
				const double hd = d.Dot(b.c[3]);
				if (std::fabs(hd) >= l.radius) continue;
				PvLight p;
				p.p = Vec3(d.Dot(b.c[0]), d.Dot(b.c[1]), d.Dot(b.c[2]));
				p.dir = Vec3(l.dir.Dot(b.c[0]), l.dir.Dot(b.c[1]), l.dir.Dot(b.c[2]));
				const double dl = p.dir.Len();
				p.color = l.color;
				p.cd = (float)(l.candela * Smooth01(1 - std::fabs(hd) / l.radius));
				p.radius = (float)std::sqrt(l.radius * l.radius - hd * hd);
				p.ci = -2; p.co = -2;
				if (dl > 0.3) { p.dir = p.dir * (1 / dl); p.ci = (float)std::cos(l.inner * kDeg); p.co = (float)std::cos(l.outer * kDeg); }
				else if (l.dir.Len2() > .5) continue;
				p.src = (float)l.sourceRadius;
				p.shadow = l.shadow;
				sc.lights.push_back(p);
			}
			for (size_t i = 0; i < w.m.spheres.size(); ++i)
			{
				const SphereDef& s = w.m.spheres[i];
				const Vec4 d = s.c - rq.anchor;
				const double hd = d.Dot(b.c[3]);
				if (std::fabs(hd) >= s.r) continue;
				PvSphere p;
				p.p = Vec3(d.Dot(b.c[0]), d.Dot(b.c[1]), d.Dot(b.c[2]));
				p.r = (float)std::sqrt(s.r * s.r - hd * hd);
				p.mat = s.mat;
				p.m = b;
				for (int k = 0; k < 8; ++k) p.probe[k] = s.probe[k];
				sc.spheres.push_back(p);
			}
			std::vector<uint8_t> rgb;
			t = Now();
			RenderPreview(sc, W, H, spp, rgb);
			const std::string path = outDir + "/" + w.m.id + "_" + v.id + ".jpg";
			WriteJpg(path, W, H, rgb, 92);
			std::printf("%s pieces=%d polys=%d tris=%d verts=%d slice=%.1fms render=%.1fs\n", path.c_str(), st.pieces, st.polygons, st.tris, st.verts, ts * 1000, Now() - t);
		}
		return 0;
	}
	if (cmd == "play" || cmd == "verify")
	{
		Manifest m;
		World w;
		if (!Manifest::Load(json, m, err) || !w.Compile(m, err)) { std::fprintf(stderr, "world: %s\n", err.c_str()); return 1; }
		const ReplayResult r = RunReplay(w, cmd == "play");
		std::printf("%s replay %s t=%.1fs len=%.1fm steps=%d outside=%d visited=%d/%d hash=%s%s%s\n", m.id.c_str(), r.ok ? "PASS" : "FAIL", r.seconds, r.length, r.steps, r.outside, r.visited, (int)m.groups.size(), HashHex(r.hash).c_str(), r.ok ? "" : " reason=", r.reason.c_str());
		if (!r.ok) std::printf("   at step %d p=(%.3f %.3f %.3f %.3f)\n", r.step, r.p.v[0], r.p.v[1], r.p.v[2], r.p.v[3]);
		if (cmd == "verify")
		{
			const CutResult c = ProveCuts(w);
			std::printf("%s open route to exit: %s; unreachable cells: %d; exit reachable at fixed W: %s\n", m.id.c_str(), c.openReaches ? "yes" : "NO", c.unreached, c.fixedWReaches ? "yes" : "no");
			for (size_t i = 0; i < c.sealed.size() && i < 12; ++i) std::printf("   sealed %s\n", c.sealed[i].c_str());
			for (size_t i = 0; i < c.gateCuts.size(); ++i) std::printf("   gate %s closed separates start from exit: %s\n", c.gateCuts[i].first.c_str(), c.gateCuts[i].second ? "PROVED" : "BYPASS");
			for (size_t i = 0; i < c.overlaps.size(); ++i) std::printf("   unexpected contact %s\n", c.overlaps[i].c_str());
			const WanderResult f = Wander(w, std::atof(Opt(argc, argv, "--wander", "40").c_str()), 7);
			std::printf("%s wandering %.0f min: outside=%d falls=%d\n", m.id.c_str(), f.minutes, f.outside, (int)f.falls.size());
			for (size_t i = 0; i < f.falls.size() && i < 12; ++i)
				std::printf("   fall %.2f m from (%.2f %.2f %.2f %.2f) to (%.2f %.2f %.2f %.2f)\n", f.falls[i].height, f.falls[i].from.v[0], f.falls[i].from.v[1], f.falls[i].from.v[2], f.falls[i].from.v[3], f.falls[i].to.v[0], f.falls[i].to.v[1], f.falls[i].to.v[2], f.falls[i].to.v[3]);
		}
		return r.ok ? 0 : 1;
	}
	return 2;
}
