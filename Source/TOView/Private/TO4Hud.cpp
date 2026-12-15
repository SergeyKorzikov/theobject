// Compact map, enlarged map, orientation glyphs and first-use key glyphs.
#include "TO4AppImpl.h"

namespace to4
{

static const int kXY = 0, kXZ = 1, kXW = 2, kYZ = 3, kYW = 4, kZW = 5;
static const int kPairI[6] = {BR, BU, BF, BR, BU, BR}, kPairJ[6] = {BF, BF, BN, BN, BN, BU};
static const int kObjI[6] = {AX, AY, AZ, AX, AY, AX}, kObjJ[6] = {AZ, AZ, AW, AW, AW, AY};

static Vec2 Proj(const Vec4& a, int plane)
{
	int i, j;
	PlaneAxes(plane, i, j);
	return Vec2(a.v[i], a.v[j]);
}

void App::UpdateMap(double dt, const Snapshot& s)
{
	for (int i = 0; i < 6; ++i)
	{
		const bool play = screen == ScrPlay;
		d->pairGlow[i] = play ? MaxT(0.0, d->pairGlow[i] - dt / 0.25) : d->pairGlow[i];
		d->objGlow[i] = play ? MaxT(0.0, d->objGlow[i] - dt / 0.25) : d->objGlow[i];
	}
	if (screen == ScrPlay)
	{
		d->shiftGlow = MaxT(0.0, d->shiftGlow - dt / 0.35);
		d->upGlow = MaxT(0.0, d->upGlow - dt / 0.35);
		d->contact = MaxT(0.0, d->contact - dt);
		d->gatePulse = MaxT(0.0, d->gatePulse - dt);
		d->reject = MaxT(0.0, d->reject - dt);
		d->fitFlash = MaxT(0.0, d->fitFlash - dt);
	}
	const bool aimed = screen == ScrPlay && sim.aim.kind != AimNone && sim.s.mode == ModeNavigation;
	if (aimed) { d->aimKind = sim.aim.kind; d->aimDocked = sim.aim.docked; }
	d->aim = Toward(d->aim, aimed ? 1.0 : 0.0, dt / 0.14);
	if (!world || !d->visValid) return;

	const Vec4 n = s.b.c[BN];
	const double h = n.Dot(s.p), y = sim.Free4() ? s.p.v[1] : s.p.v[1] + 0.2;
	d->hit.assign(world->m.groups.size(), 0);
	d->level.assign(world->m.groups.size(), 0);
	Aabb4 box;
	int count = 0;
	for (size_t i = 0; i < world->m.freeCells.size(); ++i)
	{
		const int g = world->m.freeCells[i].group;
		if (!world->m.freeCells[i].map) continue;
		double lo = 1e300, hi = -1e300;
		const std::vector<Vec4>& v = world->freeGeo[i].verts;
		for (size_t k = 0; k < v.size(); ++k) { const double q = n.Dot(v[k]); lo = MinT(lo, q); hi = MaxT(hi, q); }
		if (lo <= h && hi >= h) d->hit[g] = 1;
		if (world->freeGeo[i].box.lo.v[1] <= y + 0.45 && world->freeGeo[i].box.hi.v[1] >= y - 0.45) d->level[g] = 1;
		if ((size_t)g < s.discovered.size() && s.discovered[g]) box.Add(world->freeGeo[i].box);
	}
	for (size_t i = 0; i < s.discovered.size(); ++i) count += s.discovered[i];
	box.Add(s.p);

	const bool three = sim.Free4();
	const double pw = (three ? 300.0 : 230.0) - 24.0, ph = (three ? 220.0 / 3.0 : 95.0) - 14.0;
	const double ex = MaxT(6.0, box.hi.v[0] - box.lo.v[0] + 2.0), ey = MaxT(6.0, box.hi.v[1] - box.lo.v[1] + 2.0);
	const double ez = MaxT(6.0, box.hi.v[2] - box.lo.v[2] + 2.0), ew = MaxT(6.0, box.hi.v[3] - box.lo.v[3] + 2.0);
	double sc = MinT(pw / ex, MinT(ph / ez, ph / ew));
	if (three) sc = MinT(sc, ph / ey);
	sc = ClampT(sc, three ? 1.5 : 2.2, 7.0);
	if (!d->mapValid || count != d->discoveredCount)
	{
		// the scale changes only when a new space is opened
		d->discoveredCount = count;
		d->scaleTarget = sc;
		d->originTarget = box.Center();
	}
	for (int i = 0; i < 4; ++i)
	{
		// never lose the marker when the explored part is larger than the panel
		const double half = 0.5 * (i == 0 ? pw : ph) / d->scaleTarget, keep = MaxT(0.0, half - 9.0 / d->scaleTarget);
		const double e = 0.5 * (box.hi.v[i] - box.lo.v[i]);
		if (e > half) d->originTarget.v[i] = ClampT(d->originTarget.v[i], s.p.v[i] - keep * 0.55, s.p.v[i] + keep * 0.55);
	}
	if (!d->mapValid) { d->scale = d->scaleTarget; d->origin = d->originTarget; d->mapValid = true; }
	const double tau = settings.access.reduceMotion ? 0.001 : 0.30;
	d->scale = Ease(d->scale, d->scaleTarget, dt, tau);
	for (int i = 0; i < 4; ++i) d->origin.v[i] = Ease(d->origin.v[i], d->originTarget.v[i], dt, tau);
	if (screen == ScrPlay && (d->trailClock += dt) > 0.25)
	{
		d->trailClock = 0;
		d->trail.push_back(s.p);
		if (d->trail.size() > 80) d->trail.erase(d->trail.begin());
	}
}

// One world plane: contours of the discovered volumes, the point p, the basis and the active turn.
void App::DrawMapPanel(const Snapshot& s, int plane, double x, double y, double w, double h, double scale, const Vec4& origin, bool big, double alpha)
{
	const bool hc = settings.access.highContrast;
	const double lw = (big ? 1.5 : 1.25) * (hc ? 1.35 : 1.0) / MinT(1.0, MaxT(0.6, pixel));
	int ia, ib;
	PlaneAxes(plane, ia, ib);
	const Vec2 c(x + w * 0.5, y + h * 0.5);
	const Vec2 o(origin.v[ia], origin.v[ib]);
	struct Map { Vec2 c, o; double s; Vec2 operator()(const Vec2& q) const { return Vec2(c.x + s * (q.x - o.x), c.y - s * (q.y - o.y)); } } to;
	to.c = c; to.o = o; to.s = scale;
	ui.Clip(x, y, w, h);
	const bool flat = !sim.Free4() && plane != kXY && plane != kYZ && plane != kYW; // storeys are separated only where height is not drawn
	for (size_t i = 0; i < world->outlines.size(); ++i)
	{
		const MapOutline& q = world->outlines[i];
		if (q.plane != plane || (size_t)q.group >= s.discovered.size() || !s.discovered[q.group]) continue;
		const bool inS = d->hit[q.group] != 0;
		double a = alpha * (q.solid >= 0 ? 0.42 : (inS ? 0.80 : 0.46));
		if (flat && !d->level[q.group]) a *= 0.40;
		const Color4 col = kTextSecond.Fade(a);
		for (size_t k = 0; k < q.seg.size(); ++k)
		{
			const Vec2 p0 = to(Vec2(q.seg[k].a0, q.seg[k].a1)), p1 = to(Vec2(q.seg[k].b0, q.seg[k].b1));
			if (MaxT(p0.x, p1.x) < x || MinT(p0.x, p1.x) > x + w || MaxT(p0.y, p1.y) < y || MinT(p0.y, p1.y) > y + h) continue;
			if (inS) ui.Line(p0, p1, col, lw);
			else ui.Dashed(p0, p1, col, lw, 3.0, 3.0);
		}
	}
	// closed barriers: a short cross stroke at the real partition
	for (size_t i = 0; i < world->m.gates.size(); ++i)
	{
		const GateDef& g = world->m.gates[i];
		if (g.body < 0 || i >= s.gateBits.size()) continue;
		const int gg = world->m.solids[g.body].group;
		if ((size_t)gg >= s.discovered.size() || !s.discovered[gg]) continue;
		const bool pulse = d->gatePulse > 0 && d->pulseGate == (int)i;
		if (s.gateBits[i] && !pulse) continue;
		const Aabb4& b = world->solidGeo[g.body].box;
		const Vec2 q0 = to(Vec2(b.lo.v[ia], b.lo.v[ib])), q1 = to(Vec2(b.hi.v[ia], b.hi.v[ib]));
		const Vec2 m = (q0 + q1) * 0.5;
		const double ex = std::fabs(q1.x - q0.x), ey = std::fabs(q1.y - q0.y);
		const double len = MaxT(7.0, MinT(16.0, MaxT(ex, ey)));
		const Vec2 dir = ex > ey ? Vec2(1, 0) : Vec2(0, 1);
		ui.Line(m - dir * (len * 0.5), m + dir * (len * 0.5), kTextMain.Fade(alpha * (pulse ? 1.0 : 0.85)), pulse ? 4.0 : 2.4);
	}
	for (size_t i = 0; i < world->m.landmarks.size(); ++i)
	{
		const LandmarkDef& l = world->m.landmarks[i];
		if ((size_t)l.group >= s.discovered.size() || !s.discovered[l.group]) continue;
		const Vec2 q = to(Proj(l.pos, plane));
		for (int k = 0; k < l.symbol; ++k)
		{
			const double xx = q.x + (k - (l.symbol - 1) * 0.5) * 4.0;
			ui.Line(Vec2(xx, q.y - 4.0), Vec2(xx, q.y + 4.0), kAccent.Fade(alpha * 0.95), 1.6);
		}
	}
	const Vec2 p = to(Proj(s.p, plane));
	if (big)
	{
		// intersection of the section with the coordinate plane through p
		const double ni = s.b.c[BN].v[ia], nj = s.b.c[BN].v[ib], l = std::sqrt(ni * ni + nj * nj);
		if (l < 1e-6) ui.Rect(x, y, w, h, kAccent.Fade(alpha * 0.06));
		else
		{
			const Vec2 t(-nj / l, -ni / l); // screen space, y points down
			const double r = w + h;
			ui.Dashed(p - t * r, p + t * r, kAccent.Fade(alpha * 0.34), 1.0, 9.0, 7.0);
		}
		if (settings.access.mapTrail && d->trail.size() > 1)
		{
			std::vector<Vec2> tr;
			for (size_t i = 0; i < d->trail.size(); ++i) tr.push_back(to(Proj(d->trail[i], plane)));
			tr.push_back(p);
			ui.Strip(tr, kTextSecond.Fade(alpha * 0.5), 1.0);
		}
	}
	// basis: one common length in metres for every axis
	const double L = (big ? 46.0 : (sim.Free4() ? 19.0 : 22.0));
	struct Axis { int col; double a; double w; };
	const double gf = MaxT(d->pairGlow[PairFn], 0.0), gr = MaxT(d->pairGlow[PairRn], d->pairGlow[PairRu]), gn = MaxT(MaxT(MaxT(d->pairGlow[PairFn], d->pairGlow[PairRn]), d->pairGlow[PairUn]), d->shiftGlow);
	const double gu = MaxT(MaxT(d->pairGlow[PairUn], d->pairGlow[PairRu]), d->upGlow);
	const Axis ax[4] = {{BR, 0.42 + 0.5 * gr, 1.2}, {BU, 0.42 + 0.5 * gu, 1.2}, {BN, 0.55 + 0.45 * gn, 1.5}, {BF, 0.92 + 0.08 * gf, 1.8}};
	for (int i = 0; i < 4; ++i)
	{
		const int col = ax[i].col;
		if (col == BU && !sim.Free4() && !big) continue;
		if (col == BN && !(sim.abilities & AbMoveN)) continue;
		const Vec2 q = Proj(s.b.c[col], plane);
		const Vec2 v(q.x * L, -q.y * L);
		const double len = v.Len();
		const Color4 cc = (col == BF ? kTextMain : kAccent).Fade(alpha * ax[i].a);
		const double ww = ax[i].w * (hc ? 1.3 : 1.0);
		if (len < 1.5)
		{
			if (col == BF || col == BN || big) ui.Ring(p, col == BF ? 5.5 : (col == BN ? 8.0 : 10.5), cc.Fade(0.8), 1.0);
			continue;
		}
		const Vec2 e = p + v, dir = v * (1.0 / len), nor(-dir.y, dir.x);
		if (col == BN)
		{
			ui.Dashed(p, e, cc, ww, 3.5, 2.5);
			for (int k = 0; k < 2; ++k) { const Vec2 m = e - dir * (k * 3.2); ui.Line(m - nor * 3.6, m + nor * 3.6, cc, ww); }
		}
		else
		{
			ui.Line(p, e, cc, ww);
			if (col == BF) { ui.Line(e, e - dir * 6.0 + nor * 3.6, cc, ww); ui.Line(e, e - dir * 6.0 - nor * 3.6, cc, ww); }
			else if (col == BR)
			{
				std::vector<Vec2> sq;
				const double r = 2.3;
				sq.push_back(e + nor * r); sq.push_back(e + nor * r + dir * (2 * r)); sq.push_back(e - nor * r + dir * (2 * r)); sq.push_back(e - nor * r); sq.push_back(e + nor * r);
				ui.Strip(sq, cc, ww);
			}
			else ui.Line(e - nor * 4.0, e + nor * 4.0, cc, ww);
		}
	}
	// path of the last hidden shift and its stop
	if (d->shiftGlow > 0.01)
	{
		const Vec2 q0 = to(Proj(d->shiftFrom, plane));
		if ((p - q0).Len() > 1.0) ui.Line(q0, p, kAccent.Fade(alpha * d->shiftGlow), 2.0);
		const Vec2 q = Proj(s.b.c[BN] * (double)d->shiftSign, plane);
		const Vec2 v(q.x * L, -q.y * L);
		if (d->shiftBlocked && v.Len() > 2.0)
		{
			const Vec2 dir = v * (1.0 / v.Len()), nor(-dir.y, dir.x), e = p + v + dir * 4.0;
			ui.Line(e - nor * 7.0, e + nor * 7.0, kTextMain.Fade(alpha * d->shiftGlow), 2.2);
		}
	}
	// arcs of the active turns, computed from the real columns
	for (int k = 0; k < 6; ++k)
	{
		if (d->pairGlow[k] <= 0.01 || std::fabs(d->pairArc[k]) < 1.0 || settings.access.reduceMotion) continue;
		if (!big && k < 2) continue;
		const int ci = kPairI[k], cj = kPairJ[k];
		const Vec2 bi = Proj(s.b.c[ci], plane), bj = Proj(s.b.c[cj], plane);
		if (std::fabs(bi.Cross(bj)) < 0.12) continue;
		std::vector<Vec2> arc;
		for (int t = 0; t <= 8; ++t)
		{
			const double a = -d->pairArc[k] * kDeg * (1.0 - t / 8.0);
			// column i of B G(i, j, a)
			const Vec2 q = bi * std::cos(a) + bj * std::sin(a);
			arc.push_back(Vec2(p.x + q.x * L * 0.78, p.y - q.y * L * 0.78));
		}
		ui.Strip(arc, kTextMain.Fade(alpha * d->pairGlow[k]), 1.6);
	}
	ui.Disc(p, hc ? 4.4 : 3.2, kTextMain.Fade(alpha));
	if (!big && sim.s.resetHold > 0.02 && plane == kXZ) ui.Ring(p, 13.0, kTextMain.Fade(alpha), 2.0, 0.0, ClampT(sim.s.resetHold, 0.0, 1.0));
	ui.Unclip();
}

// Key mode: 16 vertices of the real body and the aperture of the finite socket in two world planes.
void App::DrawKeyInset(const Snapshot& s, const Vec2& corner, double hgt, double alpha)
{
	if (s.station < 0 || s.station >= (int)world->m.keys.size()) return;
	const KeyDef& k = world->m.keys[s.station];
	const Mat4& o = s.keys[s.station].o;
	int lng = 0;
	for (int i = 1; i < 3; ++i) if (k.half.v[i] > k.half.v[lng]) lng = i;
	const bool oblique = std::fabs(k.normal[0].v[3]) > 0.1;
	const int planes[2] = {lng == 0 ? kXW : (lng == 1 ? kYW : kZW), oblique ? kYZ : (lng == 0 ? kXZ : (lng == 1 ? kXY : kXZ))};
	const double w = hgt * 2.35, sc = hgt / 3.5;
	std::vector<std::pair<int, int>> edges;
	HypercubeEdges(edges);
	for (int q = 0; q < 2; ++q)
	{
		const double y = corner.y + q * (hgt + 1.0);
		const Vec2 c(corner.x + w * 0.5, y + hgt * 0.5);
		ui.Clip(corner.x, y, w, hgt);
		Vec2 a[16], b[16];
		for (int v = 0; v < 16; ++v)
		{
			Vec4 x, z;
			for (int i = 0; i < 4; ++i)
			{
				const double sg = (v >> i & 1) ? 1.0 : -1.0;
				x += o.c[i] * (sg * k.half.v[i]);
				z += k.normal[i] * (sg * k.socketHalf[i]);
			}
			const Vec2 pa = Proj(x, planes[q]), pb = Proj(z, planes[q]);
			a[v] = Vec2(c.x + pa.x * sc, c.y - pa.y * sc);
			b[v] = Vec2(c.x + pb.x * sc, c.y - pb.y * sc);
		}
		for (size_t e = 0; e < edges.size(); ++e)
		{
			const Vec2 &p0 = b[edges[e].first], &p1 = b[edges[e].second];
			if ((p1 - p0).Len() < 0.7) continue;
			ui.Dashed(p0, p1, kAccent.Fade(alpha * 0.60), 1.1, 4.0, 3.0);
		}
		for (size_t e = 0; e < edges.size(); ++e)
		{
			const Vec2 &p0 = a[edges[e].first], &p1 = a[edges[e].second];
			if ((p1 - p0).Len() < 0.7) continue;
			ui.Line(p0, p1, kTextMain.Fade(alpha * 0.62), 1.3);
		}
		for (int i = 0; i < 4 && d->fitFlash > 0; ++i)
		{
			if (!d->fit.bad[i]) continue;
			// faces that the body does not respect
			const Vec2 n = Proj(k.normal[i], planes[q]);
			if (n.Len() < 0.3) continue;
			const Vec2 u(n.x / n.Len(), -n.y / n.Len()), t(-u.y, u.x);
			for (int sg = -1; sg <= 1; sg += 2)
			{
				const Vec2 m = c + u * (sg * (k.socketHalf[i] * n.Len() * sc + 4.0));
				ui.Line(m - t * 11.0, m + t * 11.0, kTextMain.Fade(alpha * MinT(1.0, d->fitFlash * 2.0)), 3.0);
			}
		}
		// active world plane: an arc with the two axes it joins
		for (int i = 0; i < 6; ++i)
		{
			if (d->objGlow[i] <= 0.01) continue;
			const Vec2 u = Proj(Vec4::Axis(kObjI[i]), planes[q]), v = Proj(Vec4::Axis(kObjJ[i]), planes[q]);
			if (std::fabs(u.Cross(v)) < 0.5) continue;
			std::vector<Vec2> arc;
			for (int t = 0; t <= 8; ++t)
			{
				const double an = d->objArc[i] * kDeg * t / 8.0;
				const Vec2 z = u * std::cos(an) + v * std::sin(an);
				arc.push_back(Vec2(c.x + z.x * hgt * 0.43, c.y - z.y * hgt * 0.43));
			}
			ui.Strip(arc, kTextMain.Fade(alpha * d->objGlow[i]), 1.8);
		}
		ui.Unclip();
	}
}

void App::DrawHud(const Snapshot& s, double alpha)
{
	if (alpha <= 0.003 || !d->mapValid) return;
	const bool hc = settings.access.highContrast, free4 = sim.Free4();
	double busy = MaxT(d->shiftGlow, d->upGlow);
	for (int i = 2; i < 6; ++i) busy = MaxT(busy, d->pairGlow[i]);
	if (s.mode != ModeNavigation) busy = 1.0;
	const double line = alpha * (hc ? 1.0 : LerpD(0.70, 0.95, busy));
	// at least 180 x 150 physical pixels
	double W = free4 ? 300.0 : 230.0, H = free4 ? 220.0 : 190.0;
	const double k = MaxT(settings.access.hudScale, MaxT(180.0 / (W * pixel), 150.0 / (H * pixel)));
	W *= k;
	H *= k;
	const double x = canvasW - 24.0 - W, y = 1080.0 - 24.0 - H;
	ui.Rect(x, y, W, H, kPanel.Fade(alpha * (hc ? 0.88 : 0.68)));
	const int n = free4 ? 3 : 2;
	const double ph = H / n;
	static const int order[3] = {kXZ, kXW, kXY};
	if (s.mode == ModeObject || s.mode == ModeInsert)
	{
		DrawKeyInset(s, Vec2(x + (W - (H - 1.0) * 0.5 * 2.35) * 0.5, y), (H - 1.0) * 0.5, line);
		ui.Line(Vec2(x + 12, y + H * 0.5), Vec2(x + W - 12, y + H * 0.5), kTextSecond.Fade(alpha * 0.22), 1.0);
	}
	else
		for (int i = 0; i < n; ++i)
		{
			if (i > 0) ui.Line(Vec2(x + 12, y + ph * i), Vec2(x + W - 12, y + ph * i), kTextSecond.Fade(alpha * 0.22), 1.0);
			if (order[i] == kXW && !(sim.abilities & AbMoveN)) continue; // the place stays reserved in the first section
			DrawMapPanel(s, order[i], x + 2, y + ph * i + 2, W - 4, ph - 4, d->scale * k, d->origin, false, line);
		}
	// temporary inset when the active turn is degenerate in the fixed panels
	if (s.mode == ModeNavigation || s.mode == ModeFrame || s.mode == ModeCompass)
		for (int i = 2; i < 6; ++i)
		{
			if (d->pairGlow[i] <= 0.02) continue;
			const Vec4 &bi = s.b.c[kPairI[i]], &bj = s.b.c[kPairJ[i]];
			int best = 0;
			double area = -1;
			for (int p = 0; p < 6; ++p)
			{
				const double a = std::fabs(Proj(bi, p).Cross(Proj(bj, p)));
				if (a > area + 1e-9) { area = a; best = p; }
			}
			if (best == kXZ || best == kXW || (free4 && best == kXY)) continue;
			const double r = 92.0 * k, ix = x + W - r, iy = y - r - 10.0;
			ui.Rect(ix, iy, r, r, kPanel.Fade(alpha * d->pairGlow[i] * 0.68));
			DrawMapPanel(s, best, ix + 2, iy + 2, r - 4, r - 4, d->scale * k, s.p, false, alpha * d->pairGlow[i]);
			break;
		}

	const Vec2 c(canvasW * 0.5, 540.0);
	// geometric interaction mark
	if (s.mode == ModeNavigation && d->aim > 0.01)
	{
		const Color4 col = kTextMain.Fade(alpha * d->aim * (d->aimDocked ? 0.95 : 0.55));
		if (d->aimDocked) ui.Ring(c, 6.0, col, 1.6);
		else for (int i = 0; i < 4; ++i) ui.Ring(c, 6.0, col, 1.4, i * 0.25 + 0.05, i * 0.25 + 0.17);
	}
	else if (s.mode != ModeNavigation)
	{
		const double grow = d->reject > 0 ? 6.0 * std::sin(d->reject / 0.35 * kPi) : 0.0;
		const double r = 17.0 + grow, q = 6.0;
		const Color4 col = kTextMain.Fade(alpha * (s.mode == ModeInsert ? 0.35 : 0.9));
		for (int sx = -1; sx <= 1; sx += 2)
			for (int sy = -1; sy <= 1; sy += 2)
			{
				const Vec2 e(c.x + sx * r, c.y + sy * r);
				ui.Line(e, Vec2(e.x - sx * q, e.y), col, 1.6);
				ui.Line(e, Vec2(e.x, e.y - sy * q), col, 1.6);
			}
		if (s.mode == ModeCompass && s.station >= 0)
		{
			// which of the known marks is asked for
			const CompassDef& cd = world->m.compasses[s.station];
			const int t = MinT((int)cd.targets.size() - 1, s.compassProgress.empty() ? 0 : s.compassProgress[s.station]);
			const int sym = t < (int)cd.symbols.size() ? cd.symbols[t] : 2;
			for (int i = 0; i < sym; ++i)
			{
				const double xx = c.x + (i - (sym - 1) * 0.5) * 7.0;
				ui.Line(Vec2(xx, c.y + 30.0), Vec2(xx, c.y + 42.0), kAccent.Fade(alpha * 0.95), 2.0);
			}
		}
	}
	if (d->contact > 0 && settings.access.contactFlash)
	{
		const double a = 0.08 * ClampT(d->contact / 0.15, 0.0, 1.0) * alpha, b = 26.0;
		ui.Rect(0, 0, canvasW, b, kTextMain.Fade(a)); ui.Rect(0, 1080 - b, canvasW, b, kTextMain.Fade(a));
		ui.Rect(0, b, b, 1080 - 2 * b, kTextMain.Fade(a)); ui.Rect(canvasW - b, b, b, 1080 - 2 * b, kTextMain.Fade(a));
	}
	DrawHints(alpha);
}

void App::DrawTesseract(const Vec2& c, double r, const Mat4& b, double alpha)
{
	std::vector<std::pair<int, int>> edges;
	HypercubeEdges(edges);
	Vec2 q[16];
	double zn[16];
	const double cy = std::cos(-0.50), sy = std::sin(-0.50), cp = std::cos(0.30), sp = std::sin(0.30);
	for (int v = 0; v < 16; ++v)
	{
		const Vec4 x((v & 1) ? 1 : -1, (v & 2) ? 1 : -1, (v & 4) ? 1 : -1, (v & 8) ? 1 : -1);
		const Vec4 z = b.MulT(x);
		zn[v] = z.v[BN];
		const double per = 3.6 / (3.6 - zn[v]);
		const double X = z.v[BR] * per, Y = z.v[BU] * per, Z = z.v[BF] * per;
		const double x1 = X * cy + Z * sy, z1 = -X * sy + Z * cy;
		const double y1 = Y * cp + z1 * sp;
		q[v] = Vec2(c.x + x1 * r * 0.52, c.y - y1 * r * 0.52);
	}
	for (size_t e = 0; e < edges.size(); ++e)
	{
		const int i = edges[e].first, j = edges[e].second;
		const double m = 0.5 * (zn[i] + zn[j]);
		const double a = alpha * LerpD(0.22, 0.95, ClampT((m + 1.6) / 3.2, 0.0, 1.0));
		if (m < -0.45) ui.Dashed(q[i], q[j], kAccent.Fade(a), 1.2, 6.0, 4.0);
		else ui.Line(q[i], q[j], kTextMain.Fade(a * 0.85), 1.3);
	}
	ui.Disc(c, 3.4, kTextMain.Fade(alpha));
}

void App::DrawMapScreen()
{
	const double a = settings.access.reduceMotion ? 1.0 : Smooth01(transition / 0.16);
	ui.blur = a;
	ui.Rect(0, 0, canvasW, 1080, kInk.Fade(0.62 * a));
	ui.Text(144, 118, Tr(settings.language, "orientation"), 26, kTextMain.Fade(a));
	const bool early = chapter <= 2;
	const int n = early ? ((sim.abilities & AbMoveN) ? 2 : 1) : 6;
	static const int all[6] = {kXY, kXZ, kXW, kYZ, kYW, kZW};
	static const int two[2] = {kXZ, kXW};
	static const char* names[6] = {"XY", "XZ", "XW", "YZ", "YW", "ZW"};
	const double gap = 14.0, right = canvasW * 0.80;
	const double w = early ? MinT(620.0, (right - 144.0 - gap) / 2) : (right - 144.0 - gap * 2) / 3, h = early ? 520.0 : 336.0;
	const double top = early ? 260.0 : 196.0;
	const double s0 = d->scale * (early ? 3.0 : 2.0) * d->zoom;
	if (pointerDown)
	{
		if (d->dragging) { d->pan.x += (pointer.x - d->dragFrom.x) / s0; d->pan.y += (pointer.y - d->dragFrom.y) / s0; }
		d->dragging = true;
		d->dragFrom = pointer;
	}
	for (int i = 0; i < n; ++i)
	{
		const int plane = early ? two[i] : all[i];
		const double x = 144.0 + (early ? i : i % 3) * (w + gap), y = top + (early ? 0 : i / 3) * (h + gap);
		ui.Rect(x, y, w, h, kPanel.Fade(a * (settings.access.highContrast ? 0.92 : 0.80)));
		// the horizontal pan is common for all panels that share an axis
		Vec4 o = d->origin;
		int ia, ib;
		PlaneAxes(plane, ia, ib);
		o.v[ia] -= d->pan.x;
		o.v[ib] += d->pan.y;
		DrawMapPanel(shown, plane, x + 2, y + 2, w - 4, h - 4, s0, o, true, a);
		ui.Text(x + 14, y + 24, names[plane], 17, kTextSecond.Fade(a * 0.9));
	}
	DrawTesseract(Vec2(canvasW * 0.80 + (canvasW * 0.20 - 48.0) * 0.5 + 14.0, 470.0), MinT(150.0, canvasW * 0.075), shown.b, a * 0.9);
	ui.Text(canvasW * 0.5, 980, Tr(settings.language, "mapkeys"), 18, kTextSecond.Fade(a), 1);
}

// ---------------------------------------------------------------------------
// First-use glyphs

void App::DrawKeyGlyph(double x, double y, const std::string& key, double size, double alpha, bool active)
{
	const std::string t = KeyLabel(key, settings.language);
	const double tw = host.TextWidth(t, size * 0.46, 400), w = MaxT(size, tw + size * 0.5);
	if (key == "LeftMouseButton" || key == "RightMouseButton" || key == "Mouse")
	{
		// a mouse outline with the meant button filled
		const double ww = size * 0.62, hh = size * 0.94, xx = x + (size - ww) * 0.5;
		std::vector<Vec2> p;
		for (int i = 0; i <= 10; ++i) { const double a = kPi + kPi * i / 10; p.push_back(Vec2(xx + ww * 0.5 + std::cos(a) * ww * 0.5, y + ww * 0.5 + std::sin(a) * ww * 0.5)); }
		for (int i = 0; i <= 10; ++i) { const double a = kPi * i / 10; p.push_back(Vec2(xx + ww * 0.5 + std::cos(a) * ww * 0.5, y + hh - ww * 0.5 + std::sin(a) * ww * 0.5)); }
		p.push_back(p[0]);
		ui.Strip(p, kTextMain.Fade(alpha * 0.85), 1.4);
		ui.Line(Vec2(xx, y + hh * 0.42), Vec2(xx + ww, y + hh * 0.42), kTextMain.Fade(alpha * 0.6), 1.2);
		ui.Line(Vec2(xx + ww * 0.5, y), Vec2(xx + ww * 0.5, y + hh * 0.42), kTextMain.Fade(alpha * 0.6), 1.2);
		if (key != "Mouse") ui.Disc(Vec2(xx + ww * (key == "LeftMouseButton" ? 0.27 : 0.73), y + hh * 0.24), ww * 0.13, kTextMain.Fade(alpha));
		return;
	}
	if (active) ui.Rect(x, y, w, size, kAccent.Fade(alpha * 0.22));
	std::vector<Vec2> p;
	p.push_back(Vec2(x, y)); p.push_back(Vec2(x + w, y)); p.push_back(Vec2(x + w, y + size)); p.push_back(Vec2(x, y + size)); p.push_back(Vec2(x, y));
	ui.Strip(p, kTextMain.Fade(alpha * (active ? 0.95 : 0.62)), 1.3);
	ui.Text(x + w * 0.5, y + size * 0.5 + size * 0.16, t, size * 0.46, kTextMain.Fade(alpha), 1);
}

void App::DrawHints(double alpha)
{
	const bool free4 = sim.Free4();
	const double k = MaxT(settings.access.hudScale, MaxT(180.0 / ((free4 ? 300.0 : 230.0) * pixel), 150.0 / ((free4 ? 220.0 : 190.0) * pixel)));
	const double right = canvasW - 24.0 - (free4 ? 300.0 : 230.0) * k - 22.0, size = 38.0 * MaxT(1.0, MinT(k, 1.35));
	const double base = 1080.0 - 24.0 - size;
	double a = alpha * d->hintAlpha;
	int kind = d->hintKind;
	if (settings.access.keyGlyphs && a < 0.01)
	{
		if (d->shiftGlow > 0.01) { kind = HintShift; a = alpha * d->shiftGlow; }
		for (int i = 2; i < 6; ++i) if (d->pairGlow[i] > 0.01) { static const int q[4] = {HintFn, HintRn, HintUn, HintRu}; kind = q[i - 2]; a = alpha * d->pairGlow[i]; }
	}
	if (a > 0.01 && kind >= 0)
	{
		const std::string (*K)[2] = settings.keys.key;
		struct Draw
		{
			App& app; double size, a;
			double Width(const std::string& key) const { return MaxT(size, app.host.TextWidth(KeyLabel(key, app.settings.language), size * 0.46, 400) + size * 0.5); }
		} dr = {*this, size, a};
		if (kind == HintWalk)
		{
			const double x = right - size * 3 - 12 - size - 18;
			DrawKeyGlyph(x + size + 6, base - size - 6, K[ActMoveFPos][0], size, a, KeyHeld(ActMoveFPos));
			DrawKeyGlyph(x, base, K[ActMoveRNeg][0], size, a, KeyHeld(ActMoveRNeg));
			DrawKeyGlyph(x + size + 6, base, K[ActMoveFNeg][0], size, a, KeyHeld(ActMoveFNeg));
			DrawKeyGlyph(x + size * 2 + 12, base, K[ActMoveRPos][0], size, a, KeyHeld(ActMoveRPos));
			DrawKeyGlyph(right - size, base, "Mouse", size, a, false);
		}
		else if (kind == HintTab) DrawKeyGlyph(right - dr.Width("Tab"), base, "Tab", size, a, false);
		else
		{
			static const int act[10] = {0, ActMoveNPos, ActRotFnPos, ActRotRnPos, ActObjXWPos, ActMoveUPos, ActRotUnPos, ActRotRuPos, 0, 0};
			const int p = act[kind];
			const std::string k0 = K[p][0], k1 = K[p + 1][0];
			const double w1 = dr.Width(k1), w0 = dr.Width(k0);
			DrawKeyGlyph(right - w1, base, k1, size, a, KeyHeld(p + 1));
			DrawKeyGlyph(right - w1 - 8 - w0, base, k0, size, a, KeyHeld(p));
			// sign of the pair: straight double arrow for a shift, an arc between two axis glyphs for a turn
			const Vec2 c(right - w1 - 8 - w0 - 46.0, base + size * 0.5 + 8.0);
			const Color4 col = kAccent.Fade(a);
			if (kind == HintShift || kind == HintUp)
			{
				ui.Dashed(Vec2(c.x, c.y + 16), Vec2(c.x, c.y - 28), col, 1.6, 4, 3);
				ui.Line(Vec2(c.x, c.y - 30), Vec2(c.x - 5, c.y - 22), col, 1.6); ui.Line(Vec2(c.x, c.y - 30), Vec2(c.x + 5, c.y - 22), col, 1.6);
				ui.Line(Vec2(c.x, c.y + 18), Vec2(c.x - 5, c.y + 10), col, 1.6); ui.Line(Vec2(c.x, c.y + 18), Vec2(c.x + 5, c.y + 10), col, 1.6);
				ui.Disc(Vec2(c.x, c.y - 6), 3.2, kTextMain.Fade(a));
			}
			else
			{
				ui.Line(Vec2(c.x - 14, c.y + 14), Vec2(c.x + 22, c.y + 14), col, 1.6);
				ui.Dashed(Vec2(c.x - 14, c.y + 14), Vec2(c.x - 14, c.y - 24), col, 1.6, 4, 3);
				std::vector<Vec2> arc;
				const double swing = settings.access.reduceMotion ? 1.0 : 0.5 - 0.5 * std::cos(clock * 2.2);
				for (int i = 0; i <= 10; ++i) { const double t = kPi * 0.5 * swing * i / 10; arc.push_back(Vec2(c.x - 14 + 26 * std::cos(t), c.y + 14 - 26 * std::sin(t))); }
				ui.Strip(arc, kTextMain.Fade(a), 1.6);
				ui.Disc(Vec2(c.x - 14, c.y + 14), 3.0, kTextMain.Fade(a));
			}
		}
	}
	// interaction glyphs near the centre while they are new
	if (d->lmb > 0.01)
	{
		const double q = alpha * d->lmb;
		if (shown.mode == ModeNavigation) DrawKeyGlyph(canvasW * 0.5 - 17, 540 + 52, settings.keys.key[ActInteract][0], 34, q, false);
		else
		{
			DrawKeyGlyph(canvasW * 0.5 - 44, 540 + 58, settings.keys.key[ActInteract][0], 34, q, false);
			DrawKeyGlyph(canvasW * 0.5 + 10, 540 + 58, settings.keys.key[ActCancel][0], 34, q, false);
		}
	}
}

void App::UpdateHints(double dt)
{
	if (screen != ScrPlay || !world || d->backdrop || d->pending != PendNone) return;
	struct L { static bool Has(uint32_t m, int b) { return (m >> b & 1u) != 0; } };
	uint32_t& m = d->learned;
	const uint32_t before = m;
	if (d->walkSum > 3.0 && d->lookSum > 30.0) m |= 1u << HintWalk;
	if (d->shiftSum > 1.4) m |= 1u << HintShift;
	if (d->turnSum[0] > 25.0) m |= 1u << HintFn;
	if (d->turnSum[1] > 25.0) m |= 1u << HintRn;
	if (d->turnSum[2] > 25.0) m |= 1u << HintUn;
	if (d->turnSum[3] > 25.0) m |= 1u << HintRu;
	if (d->upSum > 3.0) m |= 1u << HintUp;
	if (d->objGlow[2] + d->objGlow[3] + d->objGlow[4] > 0.9 && std::fabs(d->objArc[2]) + std::fabs(d->objArc[3]) + std::fabs(d->objArc[4]) > 40.0) m |= 1u << HintObject;
	if (m != before) { d->idle = 0; SaveSettings(); }

	int want = -1;
	const int g = sim.GroupAt(sim.s.p);
	if (settings.access.hints)
	{
		if (!L::Has(m, HintWalk) && chapter == 0) want = HintWalk;
		static const char* names[7] = {"move_n", "rotate_fn", "rotate_rn", "object", "move_u", "rotate_un", "rotate_ru"};
		static const int kinds[7] = {HintShift, HintFn, HintRn, HintObject, HintUp, HintUn, HintRu};
		for (size_t i = 0; i < world->m.hints.size() && want < 0; ++i)
			for (int k = 0; k < 7; ++k)
			{
				if (world->m.hints[i].pair != names[k] || L::Has(m, kinds[k])) continue;
				const bool here = world->m.hints[i].group == g || ((size_t)world->m.hints[i].group < sim.s.discovered.size() && sim.s.discovered[world->m.hints[i].group]);
				if (!here) continue;
				if (kinds[k] == HintObject && sim.s.mode != ModeObject) continue;
				if (kinds[k] != HintObject && sim.s.mode == ModeObject) continue;
				want = kinds[k];
			}
		if (want < 0 && chapter == 1 && L::Has(m, HintShift) && !L::Has(m, HintTab) && transition > 4.0) want = HintTab;
		// a station that asks for a turn repeats the pair once
		d->idle += dt;
		d->hintQuiet = MaxT(0.0, d->hintQuiet - dt);
		if (want < 0 && d->idle > 90.0 && d->hintQuiet <= 0.0)
		{
			const uint32_t ab = sim.abilities;
			want = (ab & AbRotateUn) ? HintUn : ((ab & AbRotateRn) ? HintRn : ((ab & AbRotateFn) ? HintFn : ((ab & AbMoveN) ? HintShift : HintWalk)));
			if (sim.s.mode == ModeObject) want = HintObject;
			if (d->idle > 97.0) { d->idle = 45.0; d->hintQuiet = 45.0; }
		}
	}
	if (want != d->hintKind && d->hintAlpha > 0.01) d->hintAlpha = MaxT(0.0, d->hintAlpha - dt / 0.25);
	else
	{
		d->hintKind = want >= 0 ? want : d->hintKind;
		d->hintAlpha = Toward(d->hintAlpha, want >= 0 ? 1.0 : 0.0, dt / 0.4);
	}
	const bool click = settings.access.hints && !L::Has(m, HintInteract) && sim.aim.kind != AimNone && sim.aim.docked && sim.s.mode == ModeNavigation;
	const bool inside = settings.access.hints && sim.s.mode != ModeNavigation && sim.s.mode != ModeInsert && chapter <= 5 && d->idle < 12.0;
	d->lmb = Toward(d->lmb, click || inside ? 1.0 : 0.0, dt / 0.25);
}

} // namespace to4
