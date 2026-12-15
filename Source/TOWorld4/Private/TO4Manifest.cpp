#include "TO4World.h"

namespace to4
{

int Manifest::FindGroup(const std::string& gid) const
{
	for (size_t i = 0; i < groups.size(); ++i) if (groups[i].id == gid) return (int)i;
	return -1;
}
int Manifest::FindMaterial(const std::string& mid) const
{
	for (size_t i = 0; i < materials.size(); ++i) if (materials[i].id == mid) return (int)i;
	return -1;
}
int Manifest::FindGate(const std::string& gid) const
{
	for (size_t i = 0; i < gates.size(); ++i) if (gates[i].id == gid) return (int)i;
	return -1;
}

namespace
{
bool ReadBody(const JsonValue& j, BodyDef& b, const Manifest& m, std::string& err)
{
	b.name = j.Get("n").Str();
	b.station = j.Get("st").Str();
	b.group = j.Get("g").Int(-1);
	b.priority = j.Get("pr").Int(0);
	b.collide = j.Get("c").Flag(true);
	b.light = j.Get("l").Flag(true);
	b.map = j.Get("map").Flag(false);
	b.gate = j.Get("gate").Int(-1);
	b.texel = j.Get("tx").Num(0.5);
	b.texelW = j.Get("tw").Num(1.2);
	const JsonValue& pl = j.Get("p");
	for (size_t i = 0; i < pl.Size(); ++i)
	{
		const JsonValue& q = pl.At(i);
		if (q.Size() != 8) { err = "plane of " + b.name + " must have 8 numbers"; return false; }
		BodyPlane bp;
		Vec4 a(q.At(0).Num(), q.At(1).Num(), q.At(2).Num(), q.At(3).Num());
		const double l = a.Len();
		if (!(l > 1e-9)) { err = "zero plane in " + b.name; return false; }
		bp.p = Plane4(a * (1.0 / l), q.At(4).Num() / l);
		bp.mat = q.At(5).Int();
		bp.frame = q.At(6).Int(-1);
		bp.smooth = q.At(7).Int(-1);
		if (bp.mat < 0 || bp.mat >= (int)m.materials.size()) { err = "material index in " + b.name; return false; }
		if (bp.frame >= (int)m.uvFrames.size() || bp.smooth >= (int)m.smooths.size()) { err = "frame index in " + b.name; return false; }
		b.planes.push_back(bp);
	}
	if (b.group < 0 || b.group >= (int)m.groups.size()) { err = "group of " + b.name; return false; }
	if (b.planes.size() < 5) { err = "unbounded body " + b.name; return false; }
	return true;
}

Mat4 ReadMat(const JsonValue& j)
{
	Mat4 r;
	for (int i = 0; i < 4 && j.Size() == 4; ++i) r.c[i] = j.At(i).V4();
	return r;
}
} // namespace

bool Manifest::Load(const std::string& json, Manifest& out, std::string& err)
{
	JsonValue j;
	out = Manifest();
	if (!JsonValue::Parse(json.data(), json.size(), j, err)) return false;
	if (j.Get("format").Str() != "theobject.production.v1") { err = "unknown manifest format"; return false; }
	out.sourceHash = HashHex(HashBytes(json.data(), json.size()));
	out.id = j.Get("id").Str();
	out.name = j.Get("name").Str();
	out.free4 = j.Get("free4").Flag();
	out.cell = j.Get("cell").Num(8);
	out.start = j.Get("start").V4();
	out.startYawDeg = j.Get("startYaw").Num();
	for (size_t i = 0; i < j.Get("abilities").Size(); ++i) out.abilities.push_back(j.Get("abilities").At(i).Str());

	const JsonValue& mats = j.Get("materials");
	for (size_t i = 0; i < mats.Size(); ++i)
	{
		const JsonValue& q = mats.At(i);
		MaterialDef d;
		d.id = q.Get("id").Str();
		d.albedo = q.Get("albedo").V3(Vec3(0.5, 0.5, 0.5));
		d.emissive = q.Get("emissive").V3();
		d.period = q.Get("period").Num(4.0);
		d.rough = q.Get("rough").Num(0.7);
		d.metal = q.Get("metal").Num(0.0);
		d.surface = q.Get("surface").Int(0);
		d.translucent = q.Get("translucent").Flag();
		d.water = q.Get("water").Flag();
		out.materials.push_back(d);
	}
	const JsonValue& sm = j.Get("smooth");
	for (size_t i = 0; i < sm.Size(); ++i)
	{
		const JsonValue& q = sm.At(i);
		SmoothDef d;
		d.c = q.Get("c").V4();
		d.axes = MinT(3, (int)q.Get("a").Size());
		for (int k = 0; k < d.axes; ++k) { d.a[k] = q.Get("a").At(k).V4(); d.r[k] = q.Get("r").At(k).Num(1.0); }
		d.sign = q.Get("sign").Num(1.0);
		out.smooths.push_back(d);
	}
	const JsonValue& uv = j.Get("uv");
	for (size_t i = 0; i < uv.Size(); ++i)
	{
		UvFrame f;
		f.o = uv.At(i).Get("o").V4();
		for (int k = 0; k < 3; ++k) f.t[k] = uv.At(i).Get("t").At(k).V4();
		out.uvFrames.push_back(f);
	}
	const JsonValue& gr = j.Get("groups");
	for (size_t i = 0; i < gr.Size(); ++i)
	{
		const JsonValue& q = gr.At(i);
		GroupDef d;
		d.id = q.Get("id").Str();
		d.a = q.Get("a").Str();
		d.b = q.Get("b").Str();
		d.kind = q.Get("kind").Str("room");
		d.anchor = q.Get("anchor").V4();
		d.mood = q.Get("mood").Int(0);
		d.reverb = q.Get("reverb").Int(0);
		d.mapFloor = q.Get("floor").Int(0);
		d.landmark = q.Get("landmark").Flag();
		out.groups.push_back(d);
	}
	const JsonValue& md = j.Get("moods");
	for (size_t i = 0; i < md.Size(); ++i)
	{
		const JsonValue& q = md.At(i);
		MoodDef d;
		d.id = q.Get("id").Str();
		d.key = q.Get("key").Num(0.12);
		d.exposure = q.Get("exposure").Num(1.0);
		d.fogColor = q.Get("fogColor").V3();
		d.fogDensity = q.Get("fogDensity").Num(0.0);
		d.tint = q.Get("tint").V3(Vec3(1, 1, 1));
		d.bloom = q.Get("bloom").Num(0.35);
		d.vignette = q.Get("vignette").Num(0.25);
		out.moods.push_back(d);
	}
	if (out.moods.empty()) out.moods.push_back(MoodDef());

	const JsonValue& fr = j.Get("free");
	for (size_t i = 0; i < fr.Size(); ++i) { BodyDef b; if (!ReadBody(fr.At(i), b, out, err)) return false; out.freeCells.push_back(b); }
	const JsonValue& so = j.Get("solids");
	for (size_t i = 0; i < so.Size(); ++i) { BodyDef b; if (!ReadBody(so.At(i), b, out, err)) return false; out.solids.push_back(b); }

	const JsonValue& li = j.Get("lights");
	for (size_t i = 0; i < li.Size(); ++i)
	{
		const JsonValue& q = li.At(i);
		LightDef d;
		d.id = q.Get("id").Str();
		d.group = q.Get("g").Int(0);
		d.c = q.Get("c").V4();
		d.dir = q.Get("dir").V4();
		d.color = q.Get("color").V3(Vec3(1, 1, 1));
		d.candela = q.Get("cd").Num(0);
		d.radius = q.Get("radius").Num(10);
		d.inner = q.Get("inner").Num(20);
		d.outer = q.Get("outer").Num(40);
		d.sourceRadius = q.Get("source").Num(0.05);
		d.shadow = q.Get("shadow").Flag(true);
		d.rank = q.Get("rank").Int(0);
		out.lights.push_back(d);
	}
	const JsonValue& sp = j.Get("spheres");
	for (size_t i = 0; i < sp.Size(); ++i)
	{
		const JsonValue& q = sp.At(i);
		SphereDef d;
		d.id = q.Get("id").Str();
		d.group = q.Get("g").Int(0);
		d.c = q.Get("c").V4();
		d.r = q.Get("r").Num(1.0);
		d.mat = q.Get("mat").Int(0);
		d.collide = q.Get("collide").Flag(true);
		out.spheres.push_back(d);
	}
	const JsonValue& ga = j.Get("gates");
	for (size_t i = 0; i < ga.Size(); ++i)
	{
		const JsonValue& q = ga.At(i);
		GateDef d;
		d.id = q.Get("id").Str();
		d.edgeA = q.Get("a").Str();
		d.edgeB = q.Get("b").Str();
		d.open = q.Get("open").V4(Vec4(0, 4, 0, 0));
		d.seconds = q.Get("seconds").Num(1.8);
		for (size_t k = 0; k < out.solids.size(); ++k) if (out.solids[k].gate == (int)i) d.body = (int)k;
		if (d.body < 0) { err = "gate without body " + d.id; return false; }
		out.gates.push_back(d);
	}
	const JsonValue& fs = j.Get("frames");
	for (size_t i = 0; i < fs.Size(); ++i)
	{
		const JsonValue& q = fs.At(i);
		FrameDef d;
		d.id = q.Get("id").Str();
		d.group = q.Get("g").Int(0);
		d.dock = q.Get("dock").V4();
		d.center = q.Get("center").V4();
		d.target = ReadMat(q.Get("target"));
		d.halfLen = q.Get("L").Num(1.5);
		d.tol = q.Get("tol").Num(0.16);
		d.dockRadius = q.Get("dockRadius").Num(0.05);
		d.fwdTolDeg = q.Get("fwdTol").Num(8);
		d.upTolDeg = q.Get("upTol").Num(-1);
		d.gate = out.FindGate(q.Get("gate").Str());
		if (d.gate < 0) { err = "frame gate " + d.id; return false; }
		out.frames.push_back(d);
	}
	const JsonValue& ks = j.Get("keys");
	for (size_t i = 0; i < ks.Size(); ++i)
	{
		const JsonValue& q = ks.At(i);
		KeyDef d;
		d.id = q.Get("id").Str();
		d.group = q.Get("g").Int(0);
		d.home = q.Get("home").V4();
		d.socket = q.Get("socket").V4();
		d.half = q.Get("half").V4();
		for (int k = 0; k < 4; ++k) { d.normal[k] = q.Get("normals").At(k).V4(); d.socketHalf[k] = q.Get("socketHalf").At(k).Num(); }
		d.clearance = q.Get("clearance").Num(0.02);
		d.axis = q.Get("axis").V4();
		d.mat = q.Get("mat").Int(0);
		d.gate = out.FindGate(q.Get("gate").Str());
		if (d.gate < 0) { err = "key gate " + d.id; return false; }
		out.keys.push_back(d);
	}
	const JsonValue& cs = j.Get("compasses");
	for (size_t i = 0; i < cs.Size(); ++i)
	{
		const JsonValue& q = cs.At(i);
		CompassDef d;
		d.id = q.Get("id").Str();
		d.group = q.Get("g").Int(0);
		d.dock = q.Get("dock").V4();
		d.center = q.Get("center").V4();
		for (size_t k = 0; k < q.Get("targets").Size(); ++k)
		{
			d.targets.push_back(q.Get("targets").At(k).Get("p").V4());
			d.targetIds.push_back(q.Get("targets").At(k).Get("id").Str());
			d.symbols.push_back(q.Get("targets").At(k).Get("symbol").Int(2));
		}
		d.tolDeg = q.Get("tol").Num(15);
		d.dockRadius = q.Get("dockRadius").Num(0.05);
		d.gate = out.FindGate(q.Get("gate").Str());
		if (d.gate < 0 || d.targets.empty()) { err = "compass " + d.id; return false; }
		out.compasses.push_back(d);
	}
	const JsonValue& lm = j.Get("landmarks");
	for (size_t i = 0; i < lm.Size(); ++i)
	{
		LandmarkDef d;
		d.id = lm.At(i).Get("id").Str();
		d.group = lm.At(i).Get("g").Int(0);
		d.pos = lm.At(i).Get("p").V4();
		d.symbol = lm.At(i).Get("symbol").Int(2);
		out.landmarks.push_back(d);
	}
	const JsonValue& cp = j.Get("checkpoints");
	for (size_t i = 0; i < cp.Size(); ++i)
	{
		CheckpointDef d;
		d.group = cp.At(i).Get("g").Int(0);
		d.p = cp.At(i).Get("p").V4();
		d.radius = cp.At(i).Get("r").Num(1.5);
		out.checkpoints.push_back(d);
	}
	const JsonValue& sd = j.Get("sounds");
	for (size_t i = 0; i < sd.Size(); ++i)
	{
		SoundDef d;
		d.id = sd.At(i).Get("id").Str();
		d.c = sd.At(i).Get("c").V4();
		d.radius = sd.At(i).Get("radius").Num(12);
		d.gain = sd.At(i).Get("gain").Num(1);
		d.minGap = sd.At(i).Get("minGap").Num(0);
		d.maxGap = sd.At(i).Get("maxGap").Num(0);
		out.sounds.push_back(d);
	}
	const JsonValue& vw = j.Get("views");
	for (size_t i = 0; i < vw.Size(); ++i)
	{
		ViewDef d;
		d.id = vw.At(i).Get("id").Str();
		d.p = vw.At(i).Get("p").V4();
		d.yawDeg = vw.At(i).Get("yaw").Num();
		d.pitchDeg = vw.At(i).Get("pitch").Num();
		d.eye = vw.At(i).Get("eye").Flag();
		for (size_t k = 0; k < vw.At(i).Get("turns").Size(); ++k)
			d.turns.push_back(std::make_pair(vw.At(i).Get("turns").At(k).At(0).Str(), vw.At(i).Get("turns").At(k).At(1).Num()));
		out.views.push_back(d);
	}
	const JsonValue& rt = j.Get("route");
	for (size_t i = 0; i < rt.Size(); ++i)
	{
		RouteStep s;
		s.op = rt.At(i).Get("op").Str();
		s.p = rt.At(i).Get("p").V4();
		s.arg = rt.At(i).Get("arg").Str();
		for (size_t k = 0; k < rt.At(i).Get("num").Size(); ++k) s.num.push_back(rt.At(i).Get("num").At(k).Num());
		out.route.push_back(s);
	}
	const JsonValue& hi = j.Get("hints");
	for (size_t i = 0; i < hi.Size(); ++i)
	{
		HintDef d;
		d.pair = hi.At(i).Get("pair").Str();
		d.group = hi.At(i).Get("g").Int(0);
		out.hints.push_back(d);
	}
	const JsonValue& ex = j.Get("exit");
	out.exit.plane = Plane4(ex.Get("a").V4(Vec4(0, 0, 1, 0)).Unit(), ex.Get("b").Num());
	out.exit.group = ex.Get("g").Int(-1);
	out.exit.center = ex.Get("center").V4();
	out.exit.light = ex.Get("light").Flag();
	if (out.groups.empty() || out.freeCells.empty()) { err = "empty level"; return false; }
	return true;
}

} // namespace to4
