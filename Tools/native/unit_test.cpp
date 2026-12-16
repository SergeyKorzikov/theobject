// Independent checks of the core. Every expected value is computed here by another method than the one used in the game:
// brute force membership instead of the section mesh, eigenvectors instead of the Newton iteration, dense marching instead of sweeps.
#include "tool.h"

#include "TO4View.h"

#include <cstdio>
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
		std::string j, b, e;
		std::shared_ptr<const World> w;
		if (ReadFile(root + "/Data/Production/" + ChapterId(i) + ".json", j) && ReadFile(cache + "/" + ChapterId(i) + ".o4w", b)) w = LoadChapter(j, b, e);
		if (!w) { std::printf("%s: %s\n", ChapterId(i), e.c_str()); return 1; }
		worlds.push_back(w);
	}
	std::printf("sections and collisions of the chapters\n");
	Rng g(2026);
	for (int i = 0; i < kChapters; ++i) { Sections(*worlds[i], g); Bodies(*worlds[i], g); }
	Saves(*worlds[3]);
	Timing(worlds, site);
	Music(worlds, site);
	Outside(worlds, site);
	std::printf("core tests: %s\n", g_fail ? "FAILED" : "passed");
	return g_fail ? 1 : 0;
}
