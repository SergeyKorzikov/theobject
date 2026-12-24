#include "TO4View.h"

namespace to4
{

void DrawList::Rect(double x, double y, double w, double h, const Color4& c)
{
	DrawCmd d;
	d.kind = DrawCmd::Rect;
	d.x = (float)x; d.y = (float)y; d.w = (float)w; d.h = (float)h;
	d.color = c;
	cmds.push_back(d);
}
void DrawList::Strip(const std::vector<Vec2>& p, const Color4& c, double width)
{
	if (p.size() < 2 || c.a <= 0.002f) return;
	DrawCmd d;
	d.kind = DrawCmd::Line;
	d.pts = p;
	d.color = c;
	d.width = (float)width;
	cmds.push_back(d);
}
void DrawList::Line(const Vec2& a, const Vec2& b, const Color4& c, double width)
{
	std::vector<Vec2> p(2);
	p[0] = a;
	p[1] = b;
	Strip(p, c, width);
}
void DrawList::Dashed(const Vec2& a, const Vec2& b, const Color4& c, double width, double dash, double gap)
{
	const Vec2 d = b - a;
	const double l = d.Len();
	if (l < 1e-6) return;
	for (double t = 0.0; t < l; t += dash + gap) Line(a + d * (t / l), a + d * (MinT(l, t + dash) / l), c, width);
}
void DrawList::Ring(const Vec2& c, double r, const Color4& col, double width, double from, double to)
{
	if (to <= from) return;
	const int n = MaxT(3, (int)std::ceil((to - from) * MaxT(16.0, r * 1.6)));
	std::vector<Vec2> p;
	for (int i = 0; i <= n; ++i)
	{
		const double a = 2.0 * kPi * (from + (to - from) * i / n) - kPi * 0.5;
		p.push_back(Vec2(c.x + r * std::cos(a), c.y + r * std::sin(a)));
	}
	Strip(p, col, width);
}
void DrawList::Disc(const Vec2& c, double r, const Color4& col)
{
	DrawCmd d;
	d.kind = DrawCmd::Disc;
	d.x = (float)c.x; d.y = (float)c.y; d.w = (float)r;
	d.color = col;
	cmds.push_back(d);
}
void DrawList::Text(double x, double y, const std::string& s, double size, const Color4& c, int align, int weight, double spacing)
{
	if (s.empty() || c.a <= 0.002f) return;
	DrawCmd d;
	d.kind = DrawCmd::Text;
	d.x = (float)x; d.y = (float)y;
	d.size = (float)size;
	d.text = s;
	d.color = c;
	d.align = align;
	d.weight = weight;
	d.spacing = (float)spacing;
	cmds.push_back(d);
}
void DrawList::Clip(double x, double y, double w, double h)
{
	DrawCmd d;
	d.kind = DrawCmd::Clip;
	d.x = (float)x; d.y = (float)y; d.w = (float)w; d.h = (float)h;
	cmds.push_back(d);
}
void DrawList::Unclip()
{
	DrawCmd d;
	d.kind = DrawCmd::Unclip;
	cmds.push_back(d);
}

// ---------------------------------------------------------------------------

Snapshot TakeSnapshot(const Sim& sim)
{
	Snapshot s;
	s.tick = sim.s.tick;
	s.p = sim.s.p;
	s.b = sim.s.b;
	s.pitch = sim.s.pitch;
	s.eyeLift = sim.s.eyeLift;
	s.mode = sim.s.mode;
	s.station = sim.s.station;
	s.gateOpen = sim.s.gateOpen;
	s.gateBits = sim.s.gateBits;
	s.keys = sim.s.keys;
	s.discovered = sim.s.discovered;
	s.frameDone = sim.s.frameDone;
	s.compassProgress = sim.s.compassProgress;
	return s;
}

static Mat4 BlendBasis(const Mat4& a, const Mat4& b, double t, bool free4)
{
	bool same = true;
	for (int i = 0; i < 4 && same; ++i) for (int k = 0; k < 4 && same; ++k) same = a.c[i].v[k] == b.c[i].v[k];
	if (same) return b;
	Mat4 r;
	for (int i = 0; i < 4; ++i) r.c[i] = a.c[i] * (1.0 - t) + b.c[i] * t;
	if (free4) Orthonormalize(r); else OrthonormalizeGravity(r);
	return r;
}

// Valid for two consecutive ticks: the rotation between them is below two degrees.
Snapshot Blend(const Snapshot& a, const Snapshot& b, double t, bool free4)
{
	Snapshot s = b;
	if (t >= 1.0 || a.gateOpen.size() != b.gateOpen.size() || a.keys.size() != b.keys.size()) return s;
	if ((a.p - b.p).Len() > 0.5) return s; // a checkpoint was restored
	s.p = a.p + (b.p - a.p) * t;
	s.b = BlendBasis(a.b, b.b, t, free4);
	s.pitch = LerpD(a.pitch, b.pitch, t);
	s.eyeLift = LerpD(a.eyeLift, b.eyeLift, t);
	for (size_t i = 0; i < s.gateOpen.size(); ++i) s.gateOpen[i] = LerpD(a.gateOpen[i], b.gateOpen[i], t);
	for (size_t i = 0; i < s.keys.size(); ++i)
	{
		s.keys[i].slide = LerpD(a.keys[i].slide, b.keys[i].slide, t);
		s.keys[i].o = BlendBasis(a.keys[i].o, b.keys[i].o, t, true);
	}
	return s;
}

// ---------------------------------------------------------------------------

static void AddRail(const FrameDef& f, const Vec4& c, const Vec4& half, double strength, std::vector<Rail>& out)
{
	// half extents along the target axes (r, u, f, n)
	Rail r;
	r.body = MakeBox(c, f.target, half);
	r.strength = strength;
	out.push_back(r);
}

// A corridor of light in the target section.  Four long edges are wide along the target normal: in a tilted section they
// are cut short and grow while the section turns the right way.  Three squares are narrower and narrower: the last one
// is complete exactly when the rail condition |n.(e - p)| <= tol of the station is fulfilled.
void FrameRails(const FrameDef& f, double residual, std::vector<Rail>& out)
{
	out.clear();
	const Mat4& t = f.target;
	const double slope = f.tol / f.halfLen;
	const double glow = ClampT(1.25 - 0.10 * MinT(residual, 8.0), 0.34, 1.0);
	const double near1 = 2.2, step = 1.35, half = 1.05, w = 0.011;
	static const double wide[3] = {3.2, 1.8, 1.0};
	for (int k = 0; k < 3; ++k)
	{
		const double d = near1 + step * k;
		const Vec4 c = f.center + t.c[BF] * d;
		const double hn = slope * wide[k] * std::sqrt(d * d + half * half);
		const double s = glow * (1.0 - 0.10 * k);
		for (int q = -1; q <= 1; q += 2)
		{
			AddRail(f, c + t.c[BU] * (half * q), Vec4(half + w, w, w, hn), s, out);
			AddRail(f, c + t.c[BR] * (half * q), Vec4(w, half - w, w, hn), s, out);
		}
	}
	const double from = 0.95, to = near1 + step * 2.0;
	for (int a = -1; a <= 1; a += 2)
		for (int b = -1; b <= 1; b += 2)
			AddRail(f, f.center + t.c[BF] * ((from + to) * 0.5) + t.c[BR] * (half * a) + t.c[BU] * (half * b), Vec4(w * .8, w * .8, (to - from) * .5 - w, 1.9), glow * .75, out);
	// contract rails: their outer ends stand beside the player
	for (int q = -1; q <= 1; q += 2)
	{
		AddRail(f, f.center + t.c[BR] * (q * (f.halfLen - .20)), Vec4(.20, w, w, f.tol), glow, out);
		AddRail(f, f.center + t.c[BU] * (q * (f.halfLen - .20)), Vec4(w, .20, w, f.tol), glow, out);
	}
	// aim point at the end of the corridor, one notch under the upper bar of every square
	AddRail(f, f.center + t.c[BF] * to, Vec4(.045, .045, .045, slope * to), glow, out);
	AddRail(f, f.center + t.c[BF] * near1 + t.c[BU] * (half - .12), Vec4(w, .10, w, slope * near1 * wide[0]), glow, out);
}

void HypercubeEdges(std::vector<std::pair<int, int>>& edges)
{
	edges.clear();
	for (int i = 0; i < 16; ++i) for (int k = 0; k < 4; ++k) if (!(i >> k & 1)) edges.push_back(std::make_pair(i, i | (1 << k)));
}

const char* ChapterId(int i)
{
	static const char* n[kChapters] = {"L00", "L01", "L02", "L03", "L04", "L05", "L06", "L07", "L08", "L09", "L10", "L11", "L12"};
	return i >= 0 && i < kChapters ? n[i] : "";
}

std::shared_ptr<const World> LoadChapter(const std::string& manifest, const std::string& binary, std::string& err, const std::string& places)
{
	std::shared_ptr<World> w = std::make_shared<World>();
	if (!w->LoadBinary(binary, manifest, err)) return std::shared_ptr<const World>();
	w->nav.Load(places); // without it only the way to the next place cannot be shown
	return w;
}

} // namespace to4
