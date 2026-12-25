// Independent checks of the core. Every expected value is computed here by another method than the one used in the game:
// brute force membership instead of the section mesh, eigenvectors instead of the Newton iteration, dense marching instead of sweeps.
#include "tool.h"

#include "TO4View.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <random>

using namespace to4;

namespace
{

int g_fail = 0;
void Check(bool ok, const std::string& what, const std::string& note = "")
{
	std::printf("  %-66s %s%s%s\n", what.c_str(), ok ? "ok" : "FAIL", note.empty() ? "" : "  ", note.c_str());
	std::fflush(stdout);
	if (!ok) ++g_fail;
}
std::string F(const char* f, double a, double b = 0, double c = 0) { char t[256]; std::snprintf(t, sizeof(t), f, a, b, c); return t; }

typedef std::mt19937_64 Rng;
double U(Rng& g, double a = 0, double b = 1) { return std::uniform_real_distribution<double>(a, b)(g); }
Vec4 Gauss4(Rng& g) { std::normal_distribution<double> n; return Vec4(n(g), n(g), n(g), n(g)); }

// Gram-Schmidt of random vectors, positive determinant.
Mat4 RandomRotation(Rng& g)
{
	Mat4 m;
	for (int i = 0; i < 4; ++i)
	{
		Vec4 a = Gauss4(g);
		for (int k = 0; k < 2; ++k) for (int j = 0; j < i; ++j) a -= m.c[j] * m.c[j].Dot(a);
		m.c[i] = a.Unit();
	}
	if (m.Det() < 0) m.c[3] = -m.c[3];
	return m;
}
// Gravity chapters keep the second column on e_y.
Mat4 RandomGravity(Rng& g)
{
	Mat4 m;
	m.c[BU] = Vec4::Axis(AY);
	const int o[3] = {BR, BF, BN};
	for (int i = 0; i < 3; ++i)
	{
		Vec4 a = Gauss4(g);
		a.v[AY] = 0;
		for (int k = 0; k < 2; ++k) for (int j = 0; j < i; ++j) a -= m.c[o[j]] * m.c[o[j]].Dot(a);
		m.c[o[i]] = a.Unit();
	}
	if (m.Det() < 0) m.c[BN] = -m.c[BN];
	return m;
}

// Polar factor of b through the eigenvectors of b^T b (cyclic Jacobi).
Mat4 PolarReference(const Mat4& b)
{
	double a[4][4], v[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
	for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j) a[i][j] = b.c[i].Dot(b.c[j]);
	for (int sweep = 0; sweep < 60; ++sweep)
		for (int p = 0; p < 4; ++p)
			for (int q = p + 1; q < 4; ++q)
			{
				if (std::fabs(a[p][q]) < 1e-300) continue;
				const double t = 0.5 * std::atan2(2 * a[p][q], a[q][q] - a[p][p]), c = std::cos(t), s = std::sin(t);
				for (int k = 0; k < 4; ++k) { const double x = a[k][p], y = a[k][q]; a[k][p] = c * x - s * y; a[k][q] = s * x + c * y; }
				for (int k = 0; k < 4; ++k) { const double x = a[p][k], y = a[q][k]; a[p][k] = c * x - s * y; a[q][k] = s * x + c * y; }
				for (int k = 0; k < 4; ++k) { const double x = v[k][p], y = v[k][q]; v[k][p] = c * x - s * y; v[k][q] = s * x + c * y; }
			}
	// (b^T b)^(-1/2)
	Mat4 h;
	for (int i = 0; i < 4; ++i) for (int j = 0; j < 4; ++j)
	{
		double s = 0;
		for (int k = 0; k < 4; ++k) s += v[i][k] * v[j][k] / std::sqrt(a[k][k]);
		h.c[j].v[i] = s;
	}
	return b.Mul(h);
}
double Diff(const Mat4& a, const Mat4& b) { double d = 0; for (int i = 0; i < 4; ++i) d = MaxT(d, (a.c[i] - b.c[i]).Len()); return d; }

void Maths()
{
	std::printf("rotations in four dimensions\n");
	Rng g(11);
	{
		// f cos + n sin, n cos - f sin, the other columns untouched: V05.03
		double worst = 0;
		for (int k = 0; k < 2000; ++k)
		{
			const Mat4 b = RandomRotation(g);
			const double t = U(g, -3, 3);
			static const int pair[6][2] = {{BF, BN}, {BR, BN}, {BU, BN}, {BR, BU}, {BR, BF}, {BU, BF}};
			const int* p = pair[k % 6];
			Mat4 e = b, r = b;
			e.c[p[0]] = b.c[p[0]] * std::cos(t) + b.c[p[1]] * std::sin(t);
			e.c[p[1]] = b.c[p[1]] * std::cos(t) - b.c[p[0]] * std::sin(t);
			RotateColumns(r, p[0], p[1], t);
			worst = MaxT(worst, MaxT(Diff(r, e), Diff(b.Mul(Givens(p[0], p[1], t)), e)));
			Mat4 o = b, q = b;
			RotateRows(o, p[0], p[1], t);
			q = Givens(p[0], p[1], t).Mul(b);
			worst = MaxT(worst, Diff(o, q));
		}
		Check(worst < 1e-12, "a positive angle turns the first axis towards the second", F("error %.1e", worst));
	}
	{
		double worst = 0, det = 0;
		for (int k = 0; k < 2000; ++k)
		{
			Mat4 b = RandomRotation(g);
			for (int i = 0; i < 4; ++i) b.c[i] += Gauss4(g) * 1e-5;
			const Mat4 e = PolarReference(b);
			Orthonormalize(b);
			worst = MaxT(worst, MaxT(Diff(b, e), b.OrthoError()));
			det = MaxT(det, std::fabs(b.Det() - 1));
		}
		Check(worst < 1e-12 && det < 1e-12, "normalisation equals the polar factor", F("error %.1e, determinant %.1e", worst, det));
	}
	{
		Mat4 a = RandomRotation(g), b = RandomGravity(g);
		for (int k = 0; k < 2000000; ++k)
		{
			const double t = U(g, -.02, .02);
			RotateColumns(a, k % 4, (k + 1 + k / 4 % 3) % 4, t);
			Orthonormalize(a);
			RotateColumns(b, k & 1 ? BF : BR, BN, t);
			OrthonormalizeGravity(b);
		}
		Check(a.OrthoError() < 1e-12 && b.OrthoError() < 1e-12 && std::fabs(a.Det() - 1) < 1e-12, "no drift after nine hours of turning at 60 Hz", F("%.1e %.1e", a.OrthoError(), b.OrthoError()));
		Check((b.c[BU] - Vec4::Axis(AY)).Len() < 1e-15, "the vertical stays exact in the chapters with gravity");
	}
	{
		double worst = 0;
		for (int k = 0; k < 4000; ++k)
		{
			const Vec4 a = Gauss4(g).Unit();
			Vec4 b = (k % 4 == 0 ? a + Gauss4(g) * 1e-9 : Gauss4(g)).Unit();
			if (a.Dot(b) < -0.99) continue;
			Mat4 m = RandomRotation(g), m0 = m;
			m.c[0] = a; // any frame that contains a
			for (int i = 1; i < 4; ++i) { for (int r = 0; r < 2; ++r) for (int j = 0; j < i; ++j) m.c[i] -= m.c[j] * m.c[j].Dot(m.c[i]); m.c[i] = m.c[i].Unit(); }
			m0 = m;
			ParallelTransport(m, a, b);
			worst = MaxT(worst, MaxT((m.c[0] - b).Len(), m.OrthoError()));
			// what is orthogonal to both does not move
			for (int i = 1; i < 4; ++i) { Vec4 x = m0.c[i], y = m.c[i]; const double along = std::fabs(m0.c[i].Dot(b)); if (along < 1e-7) worst = MaxT(worst, (x - y).Len() - 1e-6); }
		}
		Check(worst < 1e-8, "the smallest rotation carries one normal into another", F("error %.1e", worst));
	}
	{
		std::vector<std::pair<int, int>> e;
		HypercubeEdges(e);
		bool ok = e.size() == 32;
		std::map<std::pair<int, int>, int> seen;
		for (size_t i = 0; i < e.size(); ++i) { const int x = e[i].first ^ e[i].second; ok = ok && x && !(x & (x - 1)) && e[i].first < 16 && e[i].second < 16 && ++seen[std::make_pair(MinT(e[i].first, e[i].second), MaxT(e[i].first, e[i].second))] == 1; }
		Check(ok, "the tesseract of the interface has 16 corners and 32 edges");
	}
	{
		// volume of the section of a box by a hyperplane against a count of points
		double worst = 0;
		for (int k = 0; k < 12; ++k)
		{
			const Vec4 h(U(g, .3, 1), U(g, .3, 1), U(g, .3, 1), U(g, .3, 1));
			Convex4 c = MakeBox(Vec4(), RandomRotation(g), h);
			const Mat4 m = RandomRotation(g);
			const Vec4 p = Gauss4(g) * 0.1;
			std::vector<SlicePolygon> s;
			SliceConvexReference(c, p, m, s);
			const double v = PolygonSetVolume(s);
			const int n = 60;
			int in = 0;
			for (int x = 0; x < n; ++x) for (int y = 0; y < n; ++y) for (int z = 0; z < n; ++z)
			{
				const double q[3] = {(x + U(g)) / n * 4.4 - 2.2, (y + U(g)) / n * 4.4 - 2.2, (z + U(g)) / n * 4.4 - 2.2};
				if (c.Contains(p + m.c[0] * q[0] + m.c[1] * q[1] + m.c[2] * q[2])) ++in;
			}
			worst = MaxT(worst, std::fabs(in * std::pow(4.4 / n, 3) - v) / v);
		}
		Check(worst < 0.03, "volume of the section of a hyperbox against counting", F("%.1f %%", worst * 100));
	}
}

// ---------------------------------------------------------------------------

bool Free(const World& w, const Vec4& x, const std::vector<Vec4>& go, double& margin, bool body = false)
{
	// signed distance to the nearest half space that matters is only needed to skip ambiguous points
	margin = 1e9;
	bool in = false;
	for (size_t i = 0; i < w.m.freeCells.size(); ++i)
	{
		const std::vector<BodyPlane>& p = w.m.freeCells[i].planes;
		double d = -1e9;
		for (size_t k = 0; k < p.size(); ++k) d = MaxT(d, p[k].p.Dist(x));
		margin = MinT(margin, std::fabs(d));
		if (d <= 0) in = true;
	}
	for (size_t i = 0; i < w.m.solids.size(); ++i)
	{
		if (body && !w.m.solids[i].collide) continue; // light strips and water surfaces do not stop anybody
		const Vec4 y = w.m.solids[i].gate >= 0 ? x - go[w.m.solids[i].gate] : x;
		const std::vector<BodyPlane>& p = w.m.solids[i].planes;
		double d = -1e9;
		for (size_t k = 0; k < p.size(); ++k) d = MaxT(d, p[k].p.Dist(y));
		margin = MinT(margin, std::fabs(d));
		if (d <= 0) in = false;
	}
	return in;
}

// A resting place of the body somewhere on the authored route.
Vec4 OnRoute(const World& w, Rng& g)
{
	std::vector<Vec4> pts;
	for (size_t i = 0; i < w.m.route.size(); ++i) if (w.m.route[i].op == "go") pts.push_back(w.m.route[i].p);
	if (pts.size() < 2) return w.m.start;
	const size_t i = (size_t)U(g, 0, (double)pts.size() - 1.001);
	return pts[i] + (pts[i + 1] - pts[i]) * U(g);
}

void Sections(const World& w, Rng& g)
{
	const std::string id = w.m.id;
	int points = 0, wrong = 0;
	double area = 0, worstArea = 0;
	const int poses = 6, samples = 500;
	for (int k = 0; k < poses; ++k)
	{
		SliceRequest rq;
		rq.anchor = OnRoute(w, g) + Vec4(0, w.m.free4 ? 0 : 1.6, 0, 0);
		rq.m = k == 0 ? Mat4() : (w.m.free4 ? RandomRotation(g) : RandomGravity(g));
		rq.maxDistance = 1e9;
		rq.lod = 1;
		rq.gateOffset.resize(w.m.gates.size());
		for (size_t i = 0; i < w.m.gates.size(); ++i) rq.gateOffset[i] = w.m.gates[i].open * (k % 3 == 0 ? 0.0 : (k % 3 == 1 ? 1.0 : U(g)));
		std::vector<Slicer::RawPolygon> raw;
		Slicer s(w);
		s.BuildRaw(rq, raw);
		// closed surface around the free space: crossings along any ray tell inside from outside
		struct Tri { Vec3 a, e1, e2, n; };
		std::vector<Tri> tri;
		double sum = 0;
		for (size_t i = 0; i < raw.size(); ++i)
			for (size_t j = 2; j < raw[i].pts.size(); ++j)
			{
				Tri t; t.a = raw[i].pts[0]; t.e1 = raw[i].pts[j - 1] - t.a; t.e2 = raw[i].pts[j] - t.a; t.n = t.e1.Cross(t.e2);
				sum += t.n.Len() * 0.5;
				tri.push_back(t);
			}
		for (int i = 0; i < samples; ++i)
		{
			// most points close to the viewer, some anywhere in the chapter
			Vec3 q(U(g, -1, 1), U(g, -1, 1), U(g, -1, 1));
			q = q * (i % 4 == 0 ? 60.0 : 8.0);
			const Vec4 x = rq.anchor + rq.m.c[0] * q.x + rq.m.c[1] * q.y + rq.m.c[2] * q.z;
			double margin;
			const bool in = Free(w, x, rq.gateOffset, margin);
			if (margin < 1e-4) continue;
			bool odd[3];
			for (int r = 0; r < 3; ++r)
			{
				const Vec3 d = Vec3(U(g, -1, 1), U(g, -1, 1), U(g, -1, 1)).Unit();
				int hits = 0;
				for (size_t t = 0; t < tri.size(); ++t)
				{
					const Vec3 p = d.Cross(tri[t].e2);
					const double det = tri[t].e1.Dot(p);
					if (std::fabs(det) < 1e-14) continue;
					const Vec3 o = q - tri[t].a;
					const double u = o.Dot(p) / det;
					if (u < 0 || u > 1) continue;
					const Vec3 z = o.Cross(tri[t].e1);
					const double v = d.Dot(z) / det;
					if (v < 0 || u + v > 1) continue;
					if (tri[t].e2.Dot(z) / det > 0) ++hits;
				}
				odd[r] = (hits & 1) != 0;
			}
			// a ray may graze an edge, two of three rays decide
			const bool mesh = (odd[0] + odd[1] + odd[2]) >= 2;
			++points;
			if (mesh != in) ++wrong;
		}
		// the lit mesh covers exactly the same surface
		std::vector<MeshSection> out;
		s.Build(rq, out);
		double m = 0;
		for (size_t i = 0; i < out.size(); ++i)
			for (size_t t = 0; t + 2 < out[i].i.size(); t += 3)
			{
				Vec3 v[3];
				for (int c = 0; c < 3; ++c) { const MeshVertex& q = out[i].v[out[i].i[t + c]]; v[c] = Vec3(q.p[0], q.p[1], q.p[2]); }
				m += (v[1] - v[0]).Cross(v[2] - v[0]).Len() * 0.5;
			}
		// cells overlap by 0.6 mm on purpose: never less surface, hardly more
		worstArea = MaxT(worstArea, m < sum * (1 - 1e-5) ? 1.0 : (m - sum) / sum);
		area += sum;
	}
	Check(wrong == 0, id + ": mesh of the section against membership in R4", F("%.0f points, %.0f wrong", points, wrong));
	Check(worstArea < 0.01, id + ": the lit mesh covers the same surface", F("%.0f m2, difference %.1e", area, worstArea));
}

void Bodies(const World& w, Rng& g)
{
	const std::string id = w.m.id;
	BodyShape body;
	body.sphere = w.m.free4;
	CollisionWorld col;
	col.Build(w, body);
	std::vector<Vec4> go(w.m.gates.size());
	int moves = 0, through = 0, shortStop = 0, outside = 0;
	double deepest = 0;
	for (int k = 0; k < 1500; ++k)
	{
		for (size_t i = 0; i < go.size(); ++i) go[i] = w.m.gates[i].open * (k & 1 ? 1.0 : 0.0);
		Vec4 p = OnRoute(w, g);
		p.v[AY] += w.m.free4 ? 0.0 : 0.02;
		if (!col.Inside(p, go)) continue;
		Vec4 d = Gauss4(g).Unit() * U(g, .02, 6.0);
		if (!w.m.free4 && k % 3) d.v[AY] = 0;
		SweepHit h;
		col.Sweep(p, d, go, h);
		++moves;
		// marching with one millimetre steps: the whole accepted part is free, the rest is not
		const double len = d.Len();
		const int n = (int)(len / 0.004) + 2;
		bool free = true;
		double first = 1;
		for (int i = 0; i <= n; ++i)
		{
			const double t = (double)i / n;
			const bool in = col.Inside(p + d * t, go, 1e-7);
			if (!in) { if (t <= h.t - 1e-6) free = false; first = t; break; }
		}
		if (!free) ++through;
		if (h.hit && first > h.t + 0.012 / len) ++shortStop;
		// the body itself, as points of its surface, against the original geometry
		const Vec4 e = p + d * MaxT(0.0, h.t - 1e-6);
		for (int i = 0; i < 60; ++i)
		{
			Vec4 x = Gauss4(g).Unit() * (body.radius * 0.999);
			if (!body.sphere) x.v[AY] += U(g) < .5 ? body.radius : (U(g) < .5 ? body.height - body.radius : U(g, body.radius, body.height - body.radius));
			double margin;
			if (!Free(w, e + x, go, margin, true) && margin > 1e-3) { ++outside; deepest = MaxT(deepest, margin); }
		}
	}
	Check(through == 0 && shortStop == 0, id + ": swept motion against marching", F("%.0f moves, %.0f through, %.0f stopped early", moves, through, shortStop));
	Check(outside == 0, id + ": no point of the body leaves the free space", F("%.0f points, deepest %.4f m", outside, deepest));
}

// ---------------------------------------------------------------------------

struct TestHost : Host
{
	std::map<std::string, std::string> user;
	bool ReadUser(const std::string& n, std::string& out) override { if (!user.count(n)) return false; out = user[n]; return true; }
	bool WriteUser(const std::string& n, const std::string& data) override { user[n] = data; return true; }
	void ApplyDisplay(const DisplaySettings&) override {}
	std::vector<Resolution> Resolutions() override { return std::vector<Resolution>(1, Resolution(1280, 720)); }
	void Quit() override {}
	double TextWidth(const std::string& s, double size, int) override { return s.size() * size * .5; }
};

struct Game
{
	TestHost host;
	App app;
	const std::vector<std::shared_ptr<const World>>& worlds;
	explicit Game(const std::vector<std::shared_ptr<const World>>& w, const EpilogueSite& site) : app(host), worlds(w) { app.GiveSite(site); app.Start(); }
	void Frame(double dt)
	{
		const int c = app.WantedChapter();
		if (c >= 0) app.GiveChapter(c, worlds[c]);
		const SliceJob j = app.NextSlice();
		if (j.id) app.SliceDone(j.id);
		app.Advance(dt, 1280, 720);
	}
	void Run(double s, double dt = 1.0 / 60) { for (double t = 0; t < s - 1e-9; t += dt) Frame(dt); }
	bool Enter(int level) { app.JumpTo(level); for (int i = 0; i < 900 && !(app.Chapter() == level && app.Screen() == ScrPlay); ++i) Frame(1.0 / 60); return app.Chapter() == level; }
};

void Timing(const std::vector<std::shared_ptr<const World>>& worlds, const EpilogueSite& site)
{
	std::printf("fixed step\n");
	// the same keys at the same moments with 30, 60 and 144 pictures per second
	static const char* keys[] = {"W", "E", "D", "R", "Q", "A", "Z", "S", "F", "X"};
	for (int level = 3; level <= 12; level += 9)
	{
		std::map<uint64_t, uint64_t> hash[3];
		static const int fps[3] = {30, 60, 144};
		for (int f = 0; f < 3; ++f)
		{
			Game d(worlds, site);
			d.Run(2.0);
			d.Enter(level);
			d.Run(1.0);
			const uint64_t t0 = d.app.Simulation().s.tick;
			Rng g(5);
			std::vector<bool> down(10, false);
			const int steps = 60; // one sixth of a second each
			for (int s = 0; s < steps; ++s)
			{
				const int k = (int)U(g, 0, 10), l = (int)U(g, 0, 10);
				const double mx = U(g, -40, 40), my = U(g, -10, 10);
				down[k] = !down[k]; d.app.OnKey(keys[k], down[k]);
				down[l] = !down[l]; d.app.OnKey(keys[l], down[l]);
				d.app.OnMouse(mx, my);
				while (d.app.Simulation().s.tick < t0 + 10 * (s + 1))
				{
					d.Frame(1.0 / fps[f]);
					hash[f][d.app.Simulation().s.tick - t0] = d.app.Simulation().Hash();
				}
			}
		}
		int common = 0, same = 0;
		for (std::map<uint64_t, uint64_t>::iterator i = hash[0].begin(); i != hash[0].end(); ++i)
			if (hash[1].count(i->first) && hash[2].count(i->first)) { ++common; if (hash[1][i->first] == i->second && hash[2][i->first] == i->second) ++same; }
		Check(common >= 250 && same == common, std::string(ChapterId(level)) + ": equal states at 30, 60 and 144 pictures per second", F("%.0f of %.0f moments", same, common));
	}
}

void Music(const std::vector<std::shared_ptr<const World>>& worlds, const EpilogueSite& site)
{
	std::printf("music\n");
	Game d(worlds, site);
	d.Run(2.0);
	struct Watch
	{
		int voices; double jump; double last[2]; int serial[2];
		Watch() : voices(0), jump(0) { last[0] = last[1] = 0; serial[0] = serial[1] = 0; }
		void See(const AudioFrame& a)
		{
			int n = 0;
			for (int v = 0; v < 2; ++v)
			{
				if (!a.music[v].track.empty() && a.music[v].gain > 0) ++n;
				const double before = a.music[v].serial == serial[v] ? last[v] : 0.0;
				jump = MaxT(jump, std::fabs(a.music[v].gain - before));
				last[v] = a.music[v].gain; serial[v] = a.music[v].serial;
			}
			voices = MaxT(voices, n);
		}
	} watch;
	struct L { static std::string Track(const App& a, int* serial = nullptr) { int b = a.Audio().music[0].gain >= a.Audio().music[1].gain ? 0 : 1; if (serial) *serial = a.Audio().music[b].serial; return a.Audio().music[b].gain > 1e-4 ? a.Audio().music[b].track : std::string(); } };
	struct R { static void Run(Game& g, Watch& w, double s) { for (double t = 0; t < s; t += 1.0 / 60) { g.Frame(1.0 / 60); w.See(g.app.Audio()); } } };
	d.Enter(0);
	R::Run(d, watch, 10);
	Check(L::Track(d.app).empty(), "the game opens in silence");
	R::Run(d, watch, 20);
	int s0 = 0, s1 = 0;
	Check(L::Track(d.app, &s0) == "concrete_slow", "the first track enters after the player has settled");
	d.Enter(1); R::Run(d, watch, 12);
	const bool same1 = L::Track(d.app, &s1) == "concrete_slow" && s1 == s0;
	d.Enter(2); R::Run(d, watch, 12);
	Check(same1 && L::Track(d.app, &s1) == "concrete_slow" && s1 == s0, "the track goes on through L00, L01, L02 without a restart");
	d.Enter(3); R::Run(d, watch, 12);
	Check(L::Track(d.app) == "arches_slow", "L03 brings the next track");
	for (int i = 0; i < 12; ++i) { d.Enter(i & 1 ? 3 : 2); R::Run(d, watch, 1.7); }
	R::Run(d, watch, 12);
	Check(L::Track(d.app) == "arches_slow" && watch.voices <= 2, "quick changes of the section never stack more than two voices");
	Check(watch.jump < 0.02, "the level never jumps between two pictures", F("%.4f", watch.jump));
	// through the natural end
	L::Track(d.app, &s0);
	double quiet = 0, longest = 0;
	int again = s0;
	for (double t = 0; t < 1300; t += 1.0 / 30) { d.Frame(1.0 / 30); watch.See(d.app.Audio()); if (L::Track(d.app, &s1).empty()) { quiet += 1.0 / 30; longest = MaxT(longest, quiet); } else { quiet = 0; again = MaxT(again, s1); } }
	Check(again == s0 + 2 && longest > 24 && longest < 60, "a long stay: the track ends, a pause, the track starts again", F("silence %.0f s", longest));
	{
		d.app.OnKey("Escape", true); d.app.OnKey("Escape", false);
		R::Run(d, watch, 1);
		const double p = d.app.Audio().music[0].gain + d.app.Audio().music[1].gain;
		int sp = 0; L::Track(d.app, &sp);
		R::Run(d, watch, 30);
		int sq = 0; L::Track(d.app, &sq);
		Check(sp == sq && std::fabs(d.app.Audio().music[0].gain + d.app.Audio().music[1].gain - p) < 1e-9, "a pause holds the music where it is");
		d.app.OnKey("Escape", true); d.app.OnKey("Escape", false);
		R::Run(d, watch, 1);
	}
	d.app.JumpOutside();
	for (int i = 0; i < 900 && d.app.Screen() != ScrEpilogue; ++i) { d.Frame(1.0 / 60); watch.See(d.app.Audio()); }
	R::Run(d, watch, 9);
	bool wind = false, traffic = false;
	for (size_t i = 0; i < d.app.Audio().loops.size(); ++i) { if (d.app.Audio().loops[i].sound == "forest_wind") wind = true; if (d.app.Audio().loops[i].sound == "traffic") traffic = true; }
	Check(d.app.Screen() == ScrEpilogue && L::Track(d.app).empty() && wind && traffic, "outside: no music, wind and the distant road");
}

void Outside(const std::vector<std::shared_ptr<const World>>& worlds, const EpilogueSite& site)
{
	std::printf("the place outside\n");
	struct Go
	{
		static double End(const std::vector<std::shared_ptr<const World>>& w, const EpilogueSite& site, int how, double pauseAt = -1)
		{
			Game d(w, site);
			d.Run(1.0);
			d.app.JumpOutside();
			for (int i = 0; i < 900 && d.app.Screen() != ScrEpilogue; ++i) d.Frame(1.0 / 60);
			if (d.app.Screen() != ScrEpilogue) return -1;
			double t = 0;
			for (; t < 70; t += 1.0 / 60)
			{
				if (how == 1) d.app.OnMouse(t < 30 ? 5.0 : 0.0, 0);                 // keeps turning around
				if (how == 2 && t < 1.2) d.app.OnMouse(45.0, 0);                     // one fast turn, then towards the tower again
				if (pauseAt >= 0 && std::fabs(t - pauseAt) < 1.0 / 120) { d.app.OnKey("Escape", true); d.app.OnKey("Escape", false); d.Run(40); d.app.OnKey("Escape", true); d.app.OnKey("Escape", false); }
				d.Frame(1.0 / 60);
				if (d.app.Finale()) break;
			}
			return t;
		}
	};
	const double idle = Go::End(worlds, site, 0), turn = Go::End(worlds, site, 1), paused = Go::End(worlds, site, 1, 5.0);
	Check(std::fabs(idle - 45) < 0.2, "without any movement the place stays for 45 s", F("%.2f s", idle));
	Check(turn > 11.9 && turn < 30, "after looking around it ends, never before 12 s", F("%.2f s", turn));
	Check(std::fabs(paused - turn) < 0.3, "a pause does not count", F("%.2f s", paused));
	// nobody walks out of the place
	Game d(worlds, site);
	double nearest = 1e9, far = 0, lowest = 1e9, highest = -1e9;
	Rng g(77);
	for (int run = 0; run < 14; ++run)
	{
		d.app.JumpOutside();
		for (int i = 0; i < 900 && d.app.Screen() != ScrEpilogue; ++i) d.Frame(1.0 / 60);
		const double dir = U(g, 0, 360);
		d.app.OnMouse(dir / 0.12, 0);
		d.app.OnKey("W", true);
		for (int i = 0; i < 60 * 44 && d.app.Screen() == ScrEpilogue; ++i)
		{
			if (i % 50 == 0) d.app.OnMouse(U(g, -300, 300), 0);
			d.Frame(1.0 / 60);
			const Vec3 e = d.app.Scene().eye;
			if (d.app.Screen() != ScrEpilogue) break;
			far = MaxT(far, std::sqrt(e.x * e.x + e.z * e.z));
			lowest = MinT(lowest, e.y); highest = MaxT(highest, e.y);
			for (size_t k = 0; k < site.walls.size(); ++k)
			{
				const Vec2 a = site.walls[k].a, b = site.walls[k].b - a, p(e.x - a.x, e.z - a.y);
				const double t = ClampT(p.Dot(b) / MaxT(1e-9, b.Dot(b)), 0.0, 1.0);
				nearest = MinT(nearest, (p - b * t).Len());
			}
		}
		d.app.OnKey("W", false);
		d.Run(8);
	}
	Check(nearest > 0.25 && far < 80, "ten minutes of walking never cross a boundary", F("closest %.2f m to a wall, %.0f m from the centre", nearest, far));
	Check(lowest > 1.0 && highest < 3.0, "the eye stays above the ground", F("%.2f .. %.2f m", lowest, highest));
}

void Saves(const World& w)
{
	std::printf("saves\n");
	Sim sim;
	sim.Enter(&w, AbilityMask(w.m.abilities));
	SaveData d;
	SaveCodec::Capture(sim, d);
	const std::string text = SaveCodec::Encode(d);
	std::string why;
	SaveData e;
	Check(SaveCodec::Decode(text, e, why) && SaveCodec::Encode(e) == text, "a save survives reading and writing unchanged");
	Rng g(3);
	int accepted = 0;
	for (int k = 0; k < 20000; ++k)
	{
		std::string t = text;
		const int n = 1 + (int)U(g, 0, 3);
		for (int i = 0; i < n; ++i) t[(size_t)U(g, 0, (double)t.size() - .001)] = (char)U(g, 1, 127);
		if (k % 5 == 0) t.resize((size_t)U(g, 0, (double)t.size()));
		if (t == text) continue;
		SaveData x;
		if (SaveCodec::Decode(t, x, why) && SaveCodec::Encode(x) != text) ++accepted;
	}
	Check(accepted == 0, "twenty thousand damaged files are all refused");
	int wild = 0;
	for (int k = 0; k < 20000; ++k)
	{
		SaveData x = d;
		x.p.v[(int)U(g, 0, 4)] += U(g, -1, 1) * 400;
		if (k % 3 == 0) x.b.c[(int)U(g, 0, 4)] += Gauss4(g) * .3;
		if (k % 7 == 0) x.p.v[0] = std::nan("");
		Sim s;
		s.Enter(&w, AbilityMask(w.m.abilities));
		const uint64_t before = s.Hash();
		if (SaveCodec::Apply(x, s, why)) { if (!s.Collision().Inside(s.s.p, s.GateOffsets(), 1e-3) || s.s.b.OrthoError() > 1e-6) ++wild; }
		else if (s.Hash() != before) ++wild;
	}
	Check(wild == 0, "a save never puts the player inside a wall");
}

// ---------------------------------------------------------------------------
// What a player without any knowledge meets: stands, keys, slopes, the way back to the ordinary directions.

// Section without a tilt whose view points along d.
Mat4 Facing(const Vec4& d, bool free4)
{
	Vec3 f(d.v[0], free4 ? d.v[1] : 0.0, d.v[2]);
	f = f.Unit();
	const Vec3 r = Vec3(0, 1, 0).Cross(f).Unit(), u = f.Cross(r);
	Mat4 b;
	b.c[BR] = Vec4(r.x, r.y, r.z, 0);
	b.c[BU] = Vec4(u.x, u.y, u.z, 0);
	b.c[BF] = Vec4(f.x, f.y, f.z, 0);
	b.c[BN] = Vec4::Axis(AW);
	return b;
}

void Stands(const std::vector<std::shared_ptr<const World>>& worlds)
{
	std::printf("stands\n");
	int places = 0, offered = 0, taken = 0, left = 0, leavers = 0, wall = 0, lonely = 0, stands = 0;
	double longest = 0;
	Rng g(11);
	for (int l = 0; l < kChapters; ++l)
	{
		const World& w = *worlds[l];
		if (w.m.frames.empty() && w.m.compasses.empty()) continue;
		Sim sim;
		sim.Enter(&w, AbilityMask(w.m.abilities));
		const SimState first = sim.s;
		uint64_t tick = 0;
		const int nf = (int)w.m.frames.size(), nc = (int)w.m.compasses.size();
		for (int i = 0; i < nf + nc; ++i)
		{
			const Vec4 dock = i < nf ? w.m.frames[i].dock : w.m.compasses[i - nf].dock;
			const std::string id = i < nf ? w.m.frames[i].id : w.m.compasses[i - nf].id;
			const int kind = i < nf ? ModeFrame : ModeCompass;
			int here = 0, seen = 0;
			++stands;
			std::vector<Vec4> from;
			for (size_t k = 0; k < w.nav.nodes.size(); ++k) if ((w.nav.nodes[k] - dock).Len() < 3.2 && std::fabs(w.nav.nodes[k].v[3] - dock.v[3]) < 0.3) from.push_back(w.nav.nodes[k]);
			std::shuffle(from.begin(), from.end(), g);
			if (from.size() > 60) from.resize(60);
			for (size_t k = 0; k < from.size(); ++k)
			{
				sim.s = first;
				sim.s.tick = tick;
				sim.s.p = from[k];
				Vec4 to = dock - from[k];
				if (!w.m.free4) to.v[1] = 0;
				if (Vec3(to.v[0], to.v[1], to.v[2]).Len() < 0.05) to = Vec4(1, 0, 0, 0);
				sim.s.b = Facing(to, w.m.free4);
				Vec4 d;
				if (!sim.AimAt(id, -1, d)) continue;
				sim.s.b = Facing(d, w.m.free4);
				sim.s.pitch = w.m.free4 ? 0.0 : std::asin(ClampT(d.v[1], -1.0, 1.0));
				InputFrame none, click, walk;
				click.pressed = 1u << ActInteract;
				walk.pressed = walk.held = 1u << ActMoveFNeg;
				sim.Step(none);
				++places; ++here;
				if (!sim.aim.usable) continue;
				++offered; ++seen;
				sim.Step(click);
				const bool leave = k % 5 == 0 && sim.s.mode == ModeApproach;
				double t = 0;
				for (; t < 7 && sim.s.mode == ModeApproach; t += kTick)
				{
					if (!sim.Collision().Inside(sim.s.p, sim.GateOffsets(), 1e-3)) ++wall;
					sim.Step(leave && t > 0.1 ? walk : none);
				}
				if (leave) { ++leavers; if (sim.s.mode == ModeNavigation || t < 0.2) ++left; }
				else if (sim.s.mode == kind) { ++taken; longest = MaxT(longest, t); }
				tick = sim.s.tick + 100;
			}
			if (here < 3 || seen * 10 < here * 8) { ++lonely; std::printf("    %s %s: %d places, the stand can be taken from %d of them\n", w.m.id.c_str(), id.c_str(), here, seen); }
		}
	}
	Check(lonely == 0, "every stand can be taken from where its console is seen", F("%.0f stands, %.0f places, %.0f of them usable", stands, places, offered));
	Check(taken == offered - leavers && wall == 0, "a click brings the body to the place of the stand", F("%.0f of %.0f, longest way %.1f s", taken, offered - leavers, longest));
	Check(left == leavers && leavers > 0, "a step cancels the way to the stand", F("%.0f of %.0f", left, leavers));
}

void Levelling(const std::vector<std::shared_ptr<const World>>& worlds)
{
	std::printf("the way back\n");
	Rng g(12);
	int bad = 0, moved = 0, runs = 0;
	for (int l = 1; l < kChapters; ++l)
	{
		const World& w = *worlds[l];
		const uint32_t ab = AbilityMask(w.m.abilities);
		if (!(ab & (AbRotateFn | AbRotateRn | AbRotateUn))) continue;
		Sim sim;
		sim.Enter(&w, ab);
		for (int k = 0; k < 40; ++k)
		{
			sim.s.b = w.m.free4 ? RandomRotation(g) : RandomGravity(g);
			const Vec4 p = sim.s.p;
			InputFrame in;
			in.held = 1u << ActStraighten;
			for (int i = 0; i < 60 * 6; ++i) sim.Step(in);
			++runs;
			if ((sim.s.b.c[BN] - Vec4::Axis(AW)).Len() > 1e-7 || (sim.s.b.c[BU] - Vec4::Axis(AY)).Len() > 1e-7 || sim.s.b.OrthoError() > 1e-9) ++bad;
			if ((sim.s.p - p).Len() > 1e-6) ++moved;
		}
	}
	Check(bad == 0 && moved == 0, "six seconds of the key bring back the ordinary section from any tilt", F("%.0f tilts", runs));
}

void Keys(const std::vector<std::shared_ptr<const World>>& worlds)
{
	std::printf("keys\n");
	Rng g(13);
	int settled = 0, tries = 0, home = 0, trips = 0, count = 0, lone = 0;
	for (int l = 0; l < kChapters; ++l)
	{
		const World& w = *worlds[l];
		for (size_t q = 0; q < w.m.keys.size(); ++q)
		{
			++count;
			Sim sim;
			sim.Enter(&w, AbilityMask(w.m.abilities));
			const SimState first = sim.s;
			const std::vector<Mat4> fit = sim.KeyPoses((int)q);
			if (fit.empty()) { ++lone; continue; }
			for (int k = 0; k < 60; ++k)
			{
				sim.s = first;
				sim.s.mode = ModeObject;
				sim.s.station = (int)q;
				Mat4 o = fit[(size_t)U(g, 0, (double)fit.size() - .001)];
				// a turn of 0.5 to 3.4 degrees in a random plane
				const int a = (int)U(g, 0, 3.999);
				int b = (int)U(g, 0, 2.999);
				if (b >= a) ++b;
				RotateRows(o, a, b, U(g, .5, 3.4) * (k & 1 ? 1 : -1) * kDeg);
				if (!sim.KeyPoseFree((int)q, o, sim.KeyCenter((int)q))) continue;
				sim.s.keys[q].o = o;
				++tries;
				InputFrame none;
				for (int i = 0; i < 60 * 6 && !sim.s.keys[q].inserted; ++i) sim.Step(none);
				if (sim.s.keys[q].inserted) ++settled;
			}
			for (int k = 0; k < 30; ++k)
			{
				sim.s = first;
				sim.s.mode = ModeObject;
				sim.s.station = (int)q;
				InputFrame in;
				for (int i = 0; i < 60 * 8 && sim.s.mode == ModeObject; ++i)
				{
					if (i % 40 == 0) { in.held = 0; for (int c = 0; c < 4; ++c) if (U(g) < .5) in.held |= 1u << (ActObjZWPos + 2 * c + (U(g) < .5 ? 0 : 1)); in.mouseX = U(g, -9, 9); in.mouseY = U(g, -9, 9); }
					sim.Step(in);
				}
				if (sim.s.mode != ModeObject) continue; // it slipped into the socket
				++trips;
				in = InputFrame();
				in.held = 1u << ActStraighten;
				const Mat4 id;
				double miss = 1;
				for (int i = 0; i < 60 * 12 && miss > 1e-6; ++i) { sim.Step(in); miss = 0; for (int c = 0; c < 4; ++c) miss += (sim.s.keys[q].o.c[c] - id.c[c]).Len(); }
				if (miss <= 1e-6) ++home;
				else if (std::getenv("TO_TRACE")) std::printf("    %s key %d trial %d: %.4f left, free %d\n", w.m.id.c_str(), (int)q, k, miss, sim.KeyPoseFree((int)q, sim.s.keys[q].o, sim.KeyCenter((int)q)));
			}
		}
	}
	Check(lone == 0, "every key has poses that go into its socket", F("%.0f keys", count));
	Check(settled == tries && tries > 0, "a key that is let go near such a pose slides in by itself", F("%.0f of %.0f", settled, tries));
	Check(home == trips && trips > 0, "the key for levelling returns it to the first pose after any turns", F("%.0f of %.0f", home, trips));
}

// Slopes are left at their upper end in any direction that leads up.
void Slopes(const std::vector<std::shared_ptr<const World>>& worlds)
{
	std::printf("slopes\n");
	Rng g(14);
	int tries = 0, up = 0, ramps = 0;
	for (int l = 0; l < kChapters; ++l)
	{
		const World& w = *worlds[l];
		if (w.m.free4) continue;
		Sim sim;
		sim.Enter(&w, AbilityMask(w.m.abilities));
		const SimState first = sim.s;
		for (size_t i = 0; i < w.m.solids.size(); ++i)
		{
			// the walking face of a ramp: neither level nor too steep
			Vec4 n;
			for (size_t k = 0; k < w.m.solids[i].planes.size(); ++k) { const Vec4 q = w.m.solids[i].planes[k].p.a; if (q.v[1] > 0.75 && q.v[1] < 0.995) n = q; }
			if (n.Len2() < 0.5 || w.m.solids[i].gate >= 0) continue;
			Vec4 rise(-n.v[0], 0, -n.v[2], -n.v[3]);
			rise = rise.Unit();
			const Aabb4 box = w.solidGeo[i].box;
			if (box.hi.v[1] - box.lo.v[1] < 0.6) continue;
			Aabb4 wide = box;
			wide.Grow(0.6);
			int here = 0;
			for (int k = 0; k < 400 && here < 40; ++k)
			{
				// somewhere on the upper half of the ramp, away from its sides
				Vec4 p;
				for (int c = 0; c < 4; ++c) p.v[c] = U(g, box.lo.v[c], box.hi.v[c]);
				p.v[1] = box.hi.v[1] + 0.3;
				if (!sim.Collision().Inside(p, sim.GateOffsets(), 1e-6)) continue;
				if (!sim.Ground(p, sim.GateOffsets(), box.hi.v[1] - box.lo.v[1] + 0.3)) continue;
				const double below = box.hi.v[1] - p.v[1];
				if (below < 0.12 || below > 0.6 * (box.hi.v[1] - box.lo.v[1])) continue;
				// the way straight up has to be free: the reference walks it without inertia
				bool arrived, fell;
				const double run = below / std::sqrt(1.0 - n.v[1] * n.v[1]) * n.v[1];
				Vec4 top = p + rise * (run + 0.7);
				top.v[1] = box.hi.v[1];
				const Vec4 end = sim.Walk(p, top, sim.GateOffsets(), arrived, fell);
				if (!arrived || fell || std::fabs(end.v[1] - box.hi.v[1]) > 0.02 || rise.v[3] * rise.v[3] > 0.01) continue;
				++here; ++tries;
				sim.s = first;
				sim.s.p = p;
				const double a = U(g, -30, 30) * kDeg;
				const Vec4 side = Facing(rise, false).c[BR];
				sim.s.b = Facing(rise * std::cos(a) + side * std::sin(a), false);
				InputFrame in;
				in.held = 1u << ActMoveFPos;
				// up, or over an open side of the ramp: only a rest on the way is wrong
				bool ok = false;
				double quiet = 0;
				for (int q = 0; q < 60 * 10 && !ok && quiet < 1; ++q)
				{
					const Vec4 before = sim.s.p;
					sim.Step(in);
					quiet = (sim.s.p - before).Len() < 0.2 * kTick ? quiet + kTick : 0;
					ok = sim.s.p.v[1] > box.hi.v[1] - 0.02 || sim.s.p.v[1] < p.v[1] - 0.4 || !wide.Contains(sim.s.p);
				}
				if (!ok)
				{
					// a wall in front of the face is a reason to stop, then the way straight up is closed too
					Vec4 on = sim.s.p + rise * 0.5;
					on.v[1] = box.hi.v[1];
					ok = (sim.Walk(sim.s.p, on, sim.GateOffsets(), arrived, fell) - sim.s.p).Len() < 0.05;
				}
				if (ok) ++up;
				else if (std::getenv("TO_TRACE")) std::printf("    %s solid_%d: from (%.2f %.2f %.2f %.2f) heading %.0f to (%.2f %.2f %.2f %.2f), top %.2f, slope %.3f\n", w.m.id.c_str(), (int)i, p.v[0], p.v[1], p.v[2], p.v[3], a / kDeg, sim.s.p.v[0], sim.s.p.v[1], sim.s.p.v[2], sim.s.p.v[3], box.hi.v[1], n.v[1]);
			}
			if (here) ++ramps;
		}
	}
	Check(up == tries && ramps > 0, "walking up a ramp ends on the floor above it", F("%.0f ramps, %.0f of %.0f walks", ramps, up, tries));
}

// A body that was pressed into a wall comes free by itself; gates that open never hold anybody.
void Pressed(const std::vector<std::shared_ptr<const World>>& worlds)
{
	std::printf("pressed bodies\n");
	Rng g(16);
	int tries = 0, freed = 0, near = 0, held = 0, gates = 0;
	double farthest = 0;
	for (int l = 0; l < kChapters; ++l)
	{
		const World& w = *worlds[l];
		Sim sim;
		sim.Enter(&w, AbilityMask(w.m.abilities));
		const SimState first = sim.s;
		const std::vector<Vec4> go = sim.GateOffsets();
		for (int k = 0, found = 0; k < 20000 && found < 60; ++k)
		{
			const Vec4 at = w.nav.nodes[(size_t)U(g, 0, (double)w.nav.nodes.size() - .001)];
			if (!sim.Collision().Inside(at, go, 1e-9)) continue;
			// to a wall and up to four centimetres into it
			Vec4 d(U(g, -1, 1), w.m.free4 ? U(g, -1, 1) : 0, U(g, -1, 1), U(g, -1, 1));
			d = d.Unit();
			SweepHit h;
			sim.Collision().Sweep(at, d * 0.6, go, h);
			if (!h.hit || h.n.Dot(d) < 0.5) continue;
			sim.s = first;
			sim.s.p = at + d * (0.6 * h.t + U(g, 0.0005, 0.04));
			if (sim.Collision().Inside(sim.s.p, go, 2e-7)) continue;
			++tries; ++found;
			const Vec4 from = sim.s.p;
			InputFrame none;
			sim.Step(none);
			if (sim.Collision().Inside(sim.s.p, go, 2e-7)) { ++freed; farthest = MaxT(farthest, (sim.s.p - from).Len()); }
		}
		for (size_t q = 0; q < w.m.gates.size(); ++q)
		{
			++gates;
			Aabb4 box = w.solidGeo[w.m.gates[q].body].box;
			box.Grow(1.2);
			int here = 0;
			for (int k = 0; k < 60000 && here < 40; ++k)
			{
				const Vec4 at = w.nav.nodes[(size_t)U(g, 0, (double)w.nav.nodes.size() - .001)];
				if (!box.Contains(at) || !sim.Collision().Inside(at, go, 1e-9)) continue;
				++here; ++near;
				sim.s = first;
				sim.s.p = at;
				sim.s.gateBits[q] = 1;
				InputFrame none;
				const int n = (int)((w.m.gates[q].seconds + 1.0) / kTick);
				for (int i = 0; i < n; ++i) sim.Step(none);
				if (!sim.Collision().Inside(sim.s.p, sim.GateOffsets(), 2e-7)) ++held;
			}
		}
	}
	Check(tries > 300 && freed == tries, "a body inside of a wall comes free at once", F("%.0f of %.0f, farthest %.3f m", freed, tries, farthest));
	Check(held == 0 && near > 0, "an opening gate never holds the body", F("%.0f gates, %.0f places beside them", gates, near));
}

// The compiled graph of places: written and read without a change, refused when damaged.
void Places(const std::vector<std::shared_ptr<const World>>& worlds)
{
	std::printf("graph of places\n");
	int same = 0, refused = 0, tries = 0;
	double nodes = 0;
	Rng g(15);
	for (int l = 0; l < kChapters; ++l)
	{
		std::string a, b;
		worlds[l]->nav.Save(a);
		nodes += (double)worlds[l]->nav.nodes.size();
		NavGraph n;
		if (n.Load(a)) { n.Save(b); if (a == b && !n.Empty()) ++same; }
		for (int k = 0; k < 20; ++k) { NavGraph x; ++tries; if (!x.Load(a.substr(0, (size_t)U(g, 0, (double)a.size() - 1)))) ++refused; }
	}
	Check(same == kChapters && refused == tries, "the graphs survive reading and writing, cut files are refused", F("%.0f places in 13 chapters", nodes));
}

} // namespace

int RunUnitTests(const std::string& root, const std::string& cache)
{
	Maths();
	std::vector<std::shared_ptr<const World>> worlds;
	EpilogueSite site;
	std::string t;
	if (ReadFile(root + "/Data/Production/EPILOGUE.json", t)) site.Load(t);
	for (int i = 0; i < kChapters; ++i)
	{
		std::string j, b, e, n;
		std::shared_ptr<const World> w;
		ReadFile(cache + "/" + ChapterId(i) + ".nav", n);
		if (ReadFile(root + "/Data/Production/" + ChapterId(i) + ".json", j) && ReadFile(cache + "/" + ChapterId(i) + ".o4w", b)) w = LoadChapter(j, b, e, n);
		if (!w) { std::printf("%s: %s\n", ChapterId(i), e.c_str()); return 1; }
		worlds.push_back(w);
	}
	std::printf("sections and collisions of the chapters\n");
	Rng g(2026);
	if (!std::getenv("TO_TRACE")) for (int i = 0; i < kChapters; ++i) { Sections(*worlds[i], g); Bodies(*worlds[i], g); }
	if (std::getenv("TO_TRACE")) { Keys(worlds); Slopes(worlds); Pressed(worlds); return 0; }
	Stands(worlds);
	Levelling(worlds);
	Keys(worlds);
	Slopes(worlds);
	Pressed(worlds);
	Places(worlds);
	Saves(*worlds[3]);
	Timing(worlds, site);
	Music(worlds, site);
	Outside(worlds, site);
	std::printf("core tests: %s\n", g_fail ? "FAILED" : "passed");
	return g_fail ? 1 : 0;
}
